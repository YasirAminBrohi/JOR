#include "DuoSound/AudioRenderer.h"
#include "DuoSound/Logger.h"
#include "DuoSound/WaveFormat.h"
#include <mmdeviceapi.h>
#include <ksmedia.h>
#include <avrt.h>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace duosound {
namespace {
AudioFormat describeOutput(const WAVEFORMATEX* f) { AudioFormat a; a.sampleRate=f->nSamplesPerSec; a.channels=f->nChannels; a.bitsPerSample=f->wBitsPerSample; a.floatingPoint=f->wFormatTag==WAVE_FORMAT_IEEE_FLOAT || (f->wFormatTag==WAVE_FORMAT_EXTENSIBLE && reinterpret_cast<const WAVEFORMATEXTENSIBLE*>(f)->SubFormat==KSDATAFORMAT_SUBTYPE_IEEE_FLOAT); return a; }
void writeSample(BYTE* p,float value,uint16_t bits,bool floating,uint16_t validBits) { value=std::isfinite(value)?std::clamp(value,-1.0f,1.0f):0.0f; if(floating && bits==32){ std::memcpy(p,&value,4); } else if(bits==16){ const auto v=static_cast<int16_t>(std::lrint(value*32767.0f)); std::memcpy(p,&v,2); } else if(bits==24){ const int32_t v=static_cast<int32_t>(std::lrint(value*8388607.0f)); p[0]=static_cast<BYTE>(v);p[1]=static_cast<BYTE>(v>>8);p[2]=static_cast<BYTE>(v>>16); } else if(bits==32){ const auto v=static_cast<int32_t>(std::llround(static_cast<double>(value)*2147483647.0)); uint32_t encoded;std::memcpy(&encoded,&v,4);if(validBits<32)encoded &= 0xffffffffu << (32-validBits);std::memcpy(p,&encoded,4); } else if(bits==8) *p=static_cast<BYTE>(std::clamp(128+static_cast<int>(std::lrint(value*127)),0,255)); }
}
AudioRenderer::AudioRenderer(QString deviceId) : deviceId_(std::move(deviceId)) {}
AudioRenderer::~AudioRenderer(){ stop(); }
bool AudioRenderer::start(const AudioFormat& source, QString& error) { if(running_){error="Renderer is already running.";return false;} sourceFormat_=source; if(!initialize(error)) return false; running_=true; thread_=std::thread(&AudioRenderer::run,this); return true; }
bool AudioRenderer::initialize(QString& error) {
    ComPtr<IMMDeviceEnumerator> e; HRESULT hr=CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,__uuidof(IMMDeviceEnumerator),reinterpret_cast<void**>(e.put()));
    const std::wstring id=deviceId_.toStdWString(); if(FAILED(hr)||FAILED(e->GetDevice(id.c_str(),device_.put()))){error="The selected output device is no longer available.";return false;}
    hr=device_->Activate(__uuidof(IAudioClient),CLSCTX_ALL,nullptr,reinterpret_cast<void**>(client_.put())); if(FAILED(hr)){error="Could not open selected output device.";return false;}
    hr=client_->GetMixFormat(&nativeFormat_); if(FAILED(hr)){error="Could not query selected output format.";return false;} if(!validateWaveFormat(nativeFormat_,error))return false; outputFormat_=describeOutput(nativeFormat_);
    hr=client_->Initialize(AUDCLNT_SHAREMODE_SHARED,AUDCLNT_STREAMFLAGS_EVENTCALLBACK,0,0,nativeFormat_,nullptr); if(FAILED(hr)){error=QString("Shared-mode output initialization failed (0x%1). Close apps that use the device exclusively or switch it back to stereo.").arg(static_cast<quint32>(hr),8,16,QChar('0'));return false;}
    event_=CreateEventW(nullptr,FALSE,FALSE,nullptr); if(!event_ || FAILED(client_->SetEventHandle(event_))){error="Could not create output event.";return false;}
    if(FAILED(client_->GetBufferSize(&bufferFrames_)) || FAILED(client_->GetService(__uuidof(IAudioRenderClient),reinterpret_cast<void**>(render_.put())))){error="Could not obtain output buffer service.";return false;}
    client_->GetService(__uuidof(IAudioClock),reinterpret_cast<void**>(clock_.put()));
    const uint32_t maxInput=static_cast<uint32_t>(std::ceil(bufferFrames_*static_cast<double>(sourceFormat_.sampleRate)/outputFormat_.sampleRate*1.01))+4;
    input_->configure(std::max(sourceFormat_.sampleRate*2u, maxInput*4u),sourceFormat_.channels); inputScratch_.assign(static_cast<size_t>(maxInput)*sourceFormat_.channels,0.0f); outputScratch_.assign(static_cast<size_t>(bufferFrames_)*outputFormat_.channels,0.0f); resampler_.configure(sourceFormat_.sampleRate,sourceFormat_.channels,outputFormat_.sampleRate,outputFormat_.channels,bufferFrames_); sync_.begin(outputFormat_.sampleRate); return true;
}
void AudioRenderer::run(){ CoInitializeEx(nullptr,COINIT_MULTITHREADED); HRESULT start=client_->Start(); if(FAILED(start)){std::scoped_lock lock(errorMutex_);lastError_="Could not start output stream.";running_=false;CoUninitialize();return;} DWORD task=0; HANDLE mmcss=AvSetMmThreadCharacteristicsW(L"Pro Audio",&task); while(running_){DWORD wait=WaitForSingleObject(event_,200);if(wait!=WAIT_OBJECT_0)continue;UINT32 padding=0;if(FAILED(client_->GetCurrentPadding(&padding))) {std::scoped_lock lock(errorMutex_);lastError_="Device disconnected or failed while rendering.";break;}const uint32_t available=bufferFrames_-padding;if(!available)continue;BYTE* target=nullptr;if(FAILED(render_->GetBuffer(available,&target))){std::scoped_lock lock(errorMutex_);lastError_="Could not acquire output buffer.";break;}fill(target,available);render_->ReleaseBuffer(available,0);if(clock_){UINT64 position=0,qpc=0;clock_->GetPosition(&position,&qpc);} } if(mmcss)AvRevertMmThreadCharacteristics(mmcss);client_->Stop();running_=false;CoUninitialize(); }
void AudioRenderer::fill(BYTE* target,uint32_t frames) noexcept {
    const uint32_t requestedDelay=delay_.load(std::memory_order_relaxed);
    if(appliedDelay_.load(std::memory_order_relaxed)!=requestedDelay){sync_.setDelayMilliseconds(requestedDelay);sync_.begin(outputFormat_.sampleRate);appliedDelay_.store(requestedDelay,std::memory_order_relaxed);}
    std::fill(outputScratch_.begin(),outputScratch_.begin()+static_cast<size_t>(frames)*outputFormat_.channels,0.0f); const uint32_t silence=sync_.consumeInitialSilence(frames); const uint32_t useful=frames-silence;
    if(useful){ const uint32_t wanted=std::min<uint32_t>(static_cast<uint32_t>(std::ceil(useful*static_cast<double>(sourceFormat_.sampleRate)/outputFormat_.sampleRate*1.01))+3,inputScratch_.size()/sourceFormat_.channels); const uint32_t needed=wanted>bufferedInputFrames_ ? wanted-bufferedInputFrames_ : 0; const uint32_t got=input_->read(inputScratch_.data()+static_cast<size_t>(bufferedInputFrames_)*sourceFormat_.channels,needed); bufferedInputFrames_+=got; if(got<needed){std::fill(inputScratch_.begin()+static_cast<size_t>(bufferedInputFrames_)*sourceFormat_.channels,inputScratch_.begin()+static_cast<size_t>(wanted)*sourceFormat_.channels,0.0f);bufferedInputFrames_=wanted;} uint32_t consumed=0;const auto made=resampler_.process(inputScratch_.data(),bufferedInputFrames_,outputScratch_.data()+static_cast<size_t>(silence)*outputFormat_.channels,useful,sync_.update(input_->availableFrames(),sourceFormat_.sampleRate/5),consumed);bufferedInputFrames_-=consumed;std::memmove(inputScratch_.data(),inputScratch_.data()+static_cast<size_t>(consumed)*sourceFormat_.channels,static_cast<size_t>(bufferedInputFrames_)*sourceFormat_.channels*sizeof(float));if(made<useful) std::fill(outputScratch_.begin()+static_cast<size_t>(silence+made)*outputFormat_.channels,outputScratch_.begin()+static_cast<size_t>(frames)*outputFormat_.channels,0.0f); }
    float peak=0; const float gain=volume_.load(std::memory_order_relaxed)*master_.load(std::memory_order_relaxed); const uint32_t sampleBytes=std::max<uint16_t>(1,nativeFormat_->wBitsPerSample/8); for(uint32_t f=0;f<frames;++f)for(uint16_t c=0;c<outputFormat_.channels;++c){float v=outputScratch_[static_cast<size_t>(f)*outputFormat_.channels+c]*gain;peak=std::max(peak,std::abs(v));writeSample(target+static_cast<size_t>(f)*nativeFormat_->nBlockAlign+c*sampleBytes,v,outputFormat_.bitsPerSample,outputFormat_.floatingPoint,nativeFormat_->wFormatTag==WAVE_FORMAT_EXTENSIBLE?reinterpret_cast<WAVEFORMATEXTENSIBLE*>(nativeFormat_)->Samples.wValidBitsPerSample:outputFormat_.bitsPerSample);} level_.store(peak);
}
void AudioRenderer::stop(){running_=false;if(event_)SetEvent(event_);if(thread_.joinable())thread_.join();clock_.reset();render_.reset();client_.reset();device_.reset();if(nativeFormat_){CoTaskMemFree(nativeFormat_);nativeFormat_=nullptr;}if(event_){CloseHandle(event_);event_=nullptr;}}
QString AudioRenderer::lastError() const {std::scoped_lock lock(errorMutex_);return lastError_;}
}

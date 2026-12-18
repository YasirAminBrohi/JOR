#include "DuoSound/AudioCapture.h"
#include "DuoSound/ComPtr.h"
#include "DuoSound/Logger.h"
#include "DuoSound/WaveFormat.h"
#include <mmdeviceapi.h>
#include <ksmedia.h>
#include <algorithm>
#include <cstring>
#include <cmath>

namespace duosound {
namespace {
AudioFormat describe(const WAVEFORMATEX* f) { AudioFormat a; a.sampleRate=f->nSamplesPerSec; a.channels=f->nChannels; a.bitsPerSample=f->wBitsPerSample; a.floatingPoint=f->wFormatTag==WAVE_FORMAT_IEEE_FLOAT || (f->wFormatTag==WAVE_FORMAT_EXTENSIBLE && reinterpret_cast<const WAVEFORMATEXTENSIBLE*>(f)->SubFormat==KSDATAFORMAT_SUBTYPE_IEEE_FLOAT); return a; }
float pcmSample(const BYTE* p, uint16_t bits, bool floating) {
    if (floating && bits==32) { float v; std::memcpy(&v,p,4); return std::isfinite(v) ? v : 0.0f; }
    if (bits==16) { int16_t v; std::memcpy(&v,p,2); return v / 32768.0f; }
    if (bits==24) { int32_t v=(static_cast<int32_t>(p[0]) | (static_cast<int32_t>(p[1])<<8) | (static_cast<int32_t>(p[2])<<16)); if(v&0x800000) v|=~0xffffff; return v / 8388608.0f; }
    if (bits==32) { int32_t v; std::memcpy(&v,p,4); return v / 2147483648.0f; }
    if (bits==8) return (static_cast<int>(*p)-128)/128.0f;
    return 0.0f;
}
}
AudioCapture::~AudioCapture() { stop(); }
bool AudioCapture::startLoopback(const QString& endpointId, std::function<void(const float*, uint32_t)> sink, QString& error) { if (running_) { error="Capture is already running."; return false; } endpointId_=endpointId; sink_=std::move(sink); if (!initialize(error)) { stop(); return false; } HRESULT hr=client_->Start();if(FAILED(hr)){error=QString("Could not start capture (0x%1).").arg(static_cast<quint32>(hr),8,16,QChar('0'));stop();return false;} running_=true; thread_=std::thread(&AudioCapture::run,this); return true; }
bool AudioCapture::initialize(QString& error) {
    ComPtr<IMMDeviceEnumerator> e;
    HRESULT hr=CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,__uuidof(IMMDeviceEnumerator),reinterpret_cast<void**>(e.put()));
    if (FAILED(hr) || FAILED(e->GetDevice(endpointId_.toStdWString().c_str(),device_.put()))) { error="The selected capture endpoint is unavailable."; return false; }
    hr=device_->Activate(__uuidof(IAudioClient),CLSCTX_ALL,nullptr,reinterpret_cast<void**>(client_.put())); if(FAILED(hr)){ error="Could not open the default playback endpoint for loopback capture."; return false; }
    hr=client_->GetMixFormat(&nativeFormat_); if(FAILED(hr)){ error="Could not query the system audio format."; return false; } if(!validateWaveFormat(nativeFormat_,error)) return false; format_=describe(nativeFormat_);
    constexpr DWORD flags=AUDCLNT_STREAMFLAGS_LOOPBACK|AUDCLNT_STREAMFLAGS_EVENTCALLBACK;
    hr=client_->Initialize(AUDCLNT_SHAREMODE_SHARED,flags,0,0,nativeFormat_,nullptr); if(FAILED(hr)){ error=QString("WASAPI loopback initialization failed (0x%1). Protected or exclusive audio cannot be captured.").arg(static_cast<quint32>(hr),8,16,QChar('0')); return false; }
    UINT32 captureBufferFrames=0; client_->GetBufferSize(&captureBufferFrames); converted_.assign(static_cast<size_t>(captureBufferFrames) * format_.channels, 0.0f);
    event_=CreateEventW(nullptr,FALSE,FALSE,nullptr); if(!event_ || FAILED(client_->SetEventHandle(event_))){ error="Could not create a WASAPI capture event."; return false; }
    hr=client_->GetService(__uuidof(IAudioCaptureClient),reinterpret_cast<void**>(capture_.put())); if(FAILED(hr)){ error="Could not obtain the WASAPI capture service."; return false; }
    return true;
}
void AudioCapture::run() {
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    const uint32_t bytesPerSample=std::max<uint16_t>(1,nativeFormat_->wBitsPerSample/8); const uint32_t block=nativeFormat_->nBlockAlign;
    while(running_) { const DWORD wait=WaitForSingleObject(event_,200); if(wait!=WAIT_OBJECT_0) continue; UINT32 packets=0; while(running_ && SUCCEEDED(capture_->GetNextPacketSize(&packets)) && packets) { BYTE* raw=nullptr; UINT32 frames=0; DWORD flags=0; if(FAILED(capture_->GetBuffer(&raw,&frames,&flags,nullptr,nullptr))) break; if(static_cast<size_t>(frames)*format_.channels>converted_.size()){capture_->ReleaseBuffer(frames);Logger::warning("Capture packet exceeded the preallocated buffer and was dropped.");continue;} if(flags&AUDCLNT_BUFFERFLAGS_SILENT) std::fill_n(converted_.begin(),static_cast<size_t>(frames)*format_.channels,0.0f); else for(UINT32 f=0;f<frames;++f) for(uint16_t c=0;c<format_.channels;++c) converted_[static_cast<size_t>(f)*format_.channels+c]=pcmSample(raw+static_cast<size_t>(f)*block+c*bytesPerSample,format_.bitsPerSample,format_.floatingPoint); if(sink_) sink_(converted_.data(),frames); capture_->ReleaseBuffer(frames); }
    }
    client_->Stop(); CoUninitialize();
}
void AudioCapture::stop() { running_=false; if(event_) SetEvent(event_); if(thread_.joinable()) thread_.join(); capture_.reset(); client_.reset(); device_.reset(); if(nativeFormat_){ CoTaskMemFree(nativeFormat_); nativeFormat_=nullptr; } if(event_){ CloseHandle(event_); event_=nullptr; } sink_={}; }
}

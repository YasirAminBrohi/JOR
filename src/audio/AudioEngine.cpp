#include "DuoSound/AudioEngine.h"
#include "DuoSound/Routing.h"
#include <algorithm>
namespace duosound {
AudioEngine::~AudioEngine(){stop();}
bool AudioEngine::start(const std::vector<DeviceInfo>& outputs,const QString& captureId,QString& error){
    if(running_){error="Sharing is already active.";return false;} if(!validateRouting(outputs,captureId,error))return false;
    if(!capture_.startLoopback(captureId,[this](const float* samples,uint32_t frames){distribute(samples,frames);},error))return false;
    captureId_=captureId; directSelected_=false;
    running_=true; for(const auto& d:outputs){QString addError;if(!addOutput(d,addError)){stop();error=addError;return false;}} return true;
}
void AudioEngine::stop(){running_=false;capture_.stop();std::scoped_lock lock(mutex_);for(auto& r:renderers_){distributor_.remove(r->inputBuffer());r->stop();}renderers_.clear();captureId_.clear();directSelected_=false;}
bool AudioEngine::addOutput(const DeviceInfo& output,QString& error){if(!running_){error="Start capture before adding an output.";return false;}std::scoped_lock lock(mutex_);if(isDirectPlayback(output.id,captureId_)){if(directSelected_){error="This output is already selected.";return false;}directSelected_=true;return true;}for(const auto& r:renderers_)if(r->deviceId()==output.id){error="This output is already selected.";return false;}auto r=std::make_unique<AudioRenderer>(output.id);if(!r->start(capture_.format(),error))return false;r->setMasterVolume(master_.load());distributor_.add(r->inputBuffer());renderers_.push_back(std::move(r));return true;}
void AudioEngine::removeOutput(const QString& id){std::scoped_lock lock(mutex_);if(id==captureId_){directSelected_=false;return;}auto it=std::find_if(renderers_.begin(),renderers_.end(),[&](const auto& r){return r->deviceId()==id;});if(it!=renderers_.end()){distributor_.remove((*it)->inputBuffer());(*it)->stop();renderers_.erase(it);}}
void AudioEngine::distribute(const float* samples,uint32_t frames) noexcept { distributor_.distribute(samples,frames); }
void AudioEngine::setMasterVolume(float volume) noexcept {master_.store(std::clamp(volume,0.0f,1.0f));std::scoped_lock lock(mutex_);for(auto& r:renderers_)r->setMasterVolume(master_.load());}
void AudioEngine::setOutputVolume(const QString& id,float volume){std::scoped_lock lock(mutex_);for(auto& r:renderers_)if(r->deviceId()==id)r->setVolume(std::clamp(volume,0.0f,1.0f));}
void AudioEngine::setOutputDelay(const QString& id,uint32_t ms){std::scoped_lock lock(mutex_);for(auto& r:renderers_)if(r->deviceId()==id)r->setDelayMilliseconds(std::min(ms,1000u));}
std::vector<OutputStatus> AudioEngine::statuses() const {std::scoped_lock lock(mutex_);std::vector<OutputStatus> result;for(const auto& r:renderers_)result.push_back({r->deviceId(),r->format(),r->statistics(),r->level(),r->lastError()});return result;}
}

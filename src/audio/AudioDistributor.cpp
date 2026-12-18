#include "DuoSound/AudioDistributor.h"
#include <algorithm>
namespace duosound {
void AudioDistributor::add(const std::shared_ptr<AudioBuffer>& buffer) { std::scoped_lock lock(mutex_); buffers_.push_back(buffer); }
void AudioDistributor::remove(const std::shared_ptr<AudioBuffer>& buffer) { std::scoped_lock lock(mutex_); buffers_.erase(std::remove(buffers_.begin(), buffers_.end(), buffer), buffers_.end()); }
void AudioDistributor::distribute(const float* samples, uint32_t frames) noexcept { std::scoped_lock lock(mutex_); for (const auto& b : buffers_) b->write(samples, frames); }
}

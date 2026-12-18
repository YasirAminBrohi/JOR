#include "DuoSound/AudioSynchronizer.h"
#include <algorithm>
namespace duosound {
void AudioSynchronizer::begin(uint32_t sampleRate) noexcept { pendingDelayFrames_ = static_cast<uint32_t>((static_cast<uint64_t>(delayMs_) * sampleRate) / 1000); adjustment_ = 1.0; }
uint32_t AudioSynchronizer::consumeInitialSilence(uint32_t outputFrames) noexcept { const auto amount = std::min(outputFrames, pendingDelayFrames_); pendingDelayFrames_ -= amount; return amount; }
double AudioSynchronizer::update(uint32_t queued, uint32_t target) noexcept {
    if (!target) return adjustment_;
    const double error = (static_cast<double>(queued) - target) / target;
    adjustment_ = std::clamp(1.0 + error * 0.0007, 0.995, 1.005); return adjustment_;
}
}

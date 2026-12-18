#include "DuoSound/AudioResampler.h"
#include <algorithm>
#include <cmath>
namespace duosound {
void AudioResampler::configure(uint32_t inputRate, uint16_t inputChannels, uint32_t outputRate, uint16_t outputChannels, uint32_t) {
    inRate_ = inputRate; outRate_ = outputRate; inChannels_ = inputChannels; outChannels_ = outputChannels; phase_ = 0.0;
}
uint32_t AudioResampler::process(const float* source, uint32_t sourceFrames, float* destination, uint32_t capacity, double adjustment) noexcept {
    if (!source || !destination || sourceFrames < 2) return 0;
    const double step = (static_cast<double>(inRate_) / outRate_) * adjustment;
    uint32_t made = 0;
    while (made < capacity && phase_ + 1.0 < sourceFrames) {
        const uint32_t a = static_cast<uint32_t>(phase_); const double fraction = phase_ - a;
        for (uint16_t c=0; c<outChannels_; ++c) {
            const uint16_t inputChannel = std::min<uint16_t>(c, inChannels_ - 1);
            const float x = source[static_cast<size_t>(a) * inChannels_ + inputChannel];
            const float y = source[static_cast<size_t>(a + 1) * inChannels_ + inputChannel];
            destination[static_cast<size_t>(made) * outChannels_ + c] = static_cast<float>(x + (y-x)*fraction);
        }
        phase_ += step; ++made;
    }
    phase_ -= std::floor(phase_); // caller deliberately provides a fresh source window each callback
    return made;
}
}

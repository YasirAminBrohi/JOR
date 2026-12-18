#pragma once
#include <cstdint>
#include <vector>
namespace duosound {
class AudioResampler {
public:
    void configure(uint32_t inputRate, uint16_t inputChannels, uint32_t outputRate, uint16_t outputChannels, uint32_t maximumOutputFrames);
    uint32_t requiredInputFrames(uint32_t outputFrames, double ratioAdjustment) const noexcept;
    // Returns output frames generated; source is interleaved float.
    uint32_t process(const float* source, uint32_t sourceFrames, float* destination, uint32_t outputCapacity, double ratioAdjustment, uint32_t& consumedFrames) noexcept;
private:
    uint32_t inRate_ = 48000, outRate_ = 48000;
    uint16_t inChannels_ = 2, outChannels_ = 2;
    double phase_ = 0.0;
};
}

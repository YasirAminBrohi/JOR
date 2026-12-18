#pragma once
#include <cstdint>
namespace duosound {
class AudioSynchronizer {
public:
    void setDelayMilliseconds(uint32_t ms) noexcept { delayMs_ = ms; pendingDelayFrames_ = 0; }
    void begin(uint32_t sampleRate) noexcept;
    uint32_t consumeInitialSilence(uint32_t outputFrames) noexcept;
    double update(uint32_t queuedInputFrames, uint32_t targetInputFrames) noexcept;
    double ratioAdjustment() const noexcept { return adjustment_; }
private:
    uint32_t delayMs_ = 0, pendingDelayFrames_ = 0;
    double adjustment_ = 1.0;
};
}

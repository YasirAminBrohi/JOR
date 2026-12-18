#pragma once
#include "DuoSound/AudioTypes.h"
#include <atomic>
#include <cstdint>
#include <vector>

namespace duosound {
// Single-producer / single-consumer interleaved float ring. Producer must not block.
class AudioBuffer {
public:
    void configure(uint32_t capacityFrames, uint16_t channels);
    uint32_t write(const float* interleaved, uint32_t frames) noexcept;
    uint32_t read(float* interleaved, uint32_t frames) noexcept;
    uint32_t availableFrames() const noexcept;
    uint32_t capacityFrames() const noexcept { return capacityFrames_; }
    uint16_t channels() const noexcept { return channels_; }
    BufferStatistics statistics() const noexcept;
    void clear() noexcept;
private:
    std::vector<float> data_;
    uint32_t capacityFrames_ = 0;
    uint16_t channels_ = 0;
    std::atomic<uint64_t> readIndex_{0}, writeIndex_{0};
    std::atomic<uint64_t> written_{0}, read_{0}, dropped_{0}, underrun_{0};
};
}

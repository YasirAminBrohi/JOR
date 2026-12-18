#include "DuoSound/AudioBuffer.h"
#include <algorithm>
#include <cstring>

namespace duosound {
void AudioBuffer::configure(uint32_t capacityFrames, uint16_t channels) {
    capacityFrames_ = std::max(2u, capacityFrames); channels_ = std::max<uint16_t>(1, channels);
    data_.assign(static_cast<size_t>(capacityFrames_) * channels_, 0.0f); clear();
}
uint32_t AudioBuffer::write(const float* source, uint32_t frames) noexcept {
    if (!source || !capacityFrames_) return 0;
    const uint64_t write = writeIndex_.load(std::memory_order_relaxed);
    const uint64_t read = readIndex_.load(std::memory_order_acquire);
    const uint32_t free = capacityFrames_ - static_cast<uint32_t>(std::min<uint64_t>(capacityFrames_, write - read));
    const uint32_t count = std::min(frames, free);
    const uint32_t first = std::min(count, capacityFrames_ - static_cast<uint32_t>(write % capacityFrames_));
    std::memcpy(data_.data() + static_cast<size_t>(write % capacityFrames_) * channels_, source, static_cast<size_t>(first) * channels_ * sizeof(float));
    if (count > first) std::memcpy(data_.data(), source + static_cast<size_t>(first) * channels_, static_cast<size_t>(count - first) * channels_ * sizeof(float));
    writeIndex_.store(write + count, std::memory_order_release); written_.fetch_add(count, std::memory_order_relaxed);
    if (count < frames) dropped_.fetch_add(frames - count, std::memory_order_relaxed);
    return count;
}
uint32_t AudioBuffer::read(float* destination, uint32_t frames) noexcept {
    if (!destination || !capacityFrames_) return 0;
    const uint64_t read = readIndex_.load(std::memory_order_relaxed);
    const uint64_t write = writeIndex_.load(std::memory_order_acquire);
    const uint32_t count = std::min(frames, static_cast<uint32_t>(std::min<uint64_t>(capacityFrames_, write - read)));
    const uint32_t first = std::min(count, capacityFrames_ - static_cast<uint32_t>(read % capacityFrames_));
    std::memcpy(destination, data_.data() + static_cast<size_t>(read % capacityFrames_) * channels_, static_cast<size_t>(first) * channels_ * sizeof(float));
    if (count > first) std::memcpy(destination + static_cast<size_t>(first) * channels_, data_.data(), static_cast<size_t>(count - first) * channels_ * sizeof(float));
    readIndex_.store(read + count, std::memory_order_release); read_.fetch_add(count, std::memory_order_relaxed);
    if (count < frames) underrun_.fetch_add(frames - count, std::memory_order_relaxed);
    return count;
}
uint32_t AudioBuffer::availableFrames() const noexcept { const auto w = writeIndex_.load(std::memory_order_acquire), r = readIndex_.load(std::memory_order_acquire); return static_cast<uint32_t>(std::min<uint64_t>(capacityFrames_, w-r)); }
BufferStatistics AudioBuffer::statistics() const noexcept { return {written_.load(), read_.load(), dropped_.load(), underrun_.load(), availableFrames()}; }
void AudioBuffer::clear() noexcept { readIndex_.store(0); writeIndex_.store(0); written_.store(0); read_.store(0); dropped_.store(0); underrun_.store(0); }
}

#pragma once
#include "DuoSound/AudioBuffer.h"
#include <memory>
#include <mutex>
#include <vector>
namespace duosound {
class AudioDistributor {
public:
    void add(const std::shared_ptr<AudioBuffer>& buffer);
    void remove(const std::shared_ptr<AudioBuffer>& buffer);
    void distribute(const float* samples, uint32_t frames) noexcept;
private:
    std::mutex mutex_;
    std::vector<std::shared_ptr<AudioBuffer>> buffers_;
};
}

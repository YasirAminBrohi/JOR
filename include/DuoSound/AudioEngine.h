#pragma once
#include "DuoSound/AudioCapture.h"
#include "DuoSound/AudioDistributor.h"
#include "DuoSound/AudioRenderer.h"
#include "DuoSound/DeviceInfo.h"
#include <memory>
#include <mutex>
#include <vector>
#include <atomic>

namespace duosound {
struct OutputStatus { QString id; AudioFormat format; BufferStatistics buffer; float level; QString error; };
class AudioEngine {
public:
    ~AudioEngine();
    bool start(const std::vector<DeviceInfo>& outputs, const QString& captureId, QString& error);
    void stop();
    bool addOutput(const DeviceInfo& output, QString& error);
    void removeOutput(const QString& id);
    bool isRunning() const noexcept { return running_.load(); }
    void setMasterVolume(float volume) noexcept;
    void setOutputVolume(const QString& id, float volume);
    void setOutputDelay(const QString& id, uint32_t milliseconds);
    std::vector<OutputStatus> statuses() const;
    AudioFormat captureFormat() const noexcept { return capture_.format(); }
private:
    void distribute(const float* samples, uint32_t frames) noexcept;
    AudioCapture capture_;
    AudioDistributor distributor_;
    std::vector<std::unique_ptr<AudioRenderer>> renderers_;
    mutable std::mutex mutex_;
    std::atomic<bool> running_{false};
    std::atomic<float> master_{1.0f};
    QString captureId_;
    bool directSelected_ = false;
};
}

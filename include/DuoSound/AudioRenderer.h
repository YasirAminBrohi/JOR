#pragma once
#include "DuoSound/AudioBuffer.h"
#include "DuoSound/AudioResampler.h"
#include "DuoSound/AudioSynchronizer.h"
#include "DuoSound/AudioTypes.h"
#include "DuoSound/ComPtr.h"
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <atomic>
#include <memory>
#include <thread>
#include <mutex>
#include <vector>

namespace duosound {
class AudioRenderer {
public:
    explicit AudioRenderer(QString deviceId);
    ~AudioRenderer();
    bool start(const AudioFormat& sourceFormat, QString& error);
    void stop();
    const QString& deviceId() const noexcept { return deviceId_; }
    AudioFormat format() const noexcept { return outputFormat_; }
    std::shared_ptr<AudioBuffer> inputBuffer() const noexcept { return input_; }
    void setVolume(float gain) noexcept { volume_.store(gain); }
    void setMasterVolume(float gain) noexcept { master_.store(gain); }
    float volume() const noexcept { return volume_.load(); }
    void setDelayMilliseconds(uint32_t delay) noexcept { delay_.store(delay); }
    uint32_t delayMilliseconds() const noexcept { return delay_.load(); }
    BufferStatistics statistics() const noexcept { return input_->statistics(); }
    float level() const noexcept { return level_.load(); }
    QString lastError() const;
private:
    bool initialize(QString& error);
    void run();
    void fill(BYTE* data, uint32_t frames) noexcept;
    QString deviceId_;
    AudioFormat sourceFormat_, outputFormat_;
    std::shared_ptr<AudioBuffer> input_ = std::make_shared<AudioBuffer>();
    AudioResampler resampler_;
    AudioSynchronizer sync_;
    std::atomic<bool> running_{false};
    std::atomic<float> volume_{1.0f}, master_{1.0f}, level_{0.0f};
    std::atomic<uint32_t> delay_{0}, appliedDelay_{UINT32_MAX};
    std::thread thread_;
    ComPtr<IMMDevice> device_;
    ComPtr<IAudioClient> client_;
    ComPtr<IAudioRenderClient> render_;
    ComPtr<IAudioClock> clock_;
    HANDLE event_ = nullptr;
    WAVEFORMATEX* nativeFormat_ = nullptr;
    uint32_t bufferFrames_ = 0;
    std::vector<float> inputScratch_, outputScratch_;
    uint32_t bufferedInputFrames_ = 0;
    mutable std::mutex errorMutex_;
    QString lastError_;
};
}

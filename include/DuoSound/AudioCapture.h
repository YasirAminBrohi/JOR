#pragma once
#include "DuoSound/AudioTypes.h"
#include "DuoSound/ComPtr.h"
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <functional>
#include <atomic>
#include <thread>
#include <vector>

namespace duosound {
class AudioCapture {
public:
    ~AudioCapture();
    bool startLoopback(const QString& endpointId, std::function<void(const float*, uint32_t)> sink, QString& error);
    void stop();
    AudioFormat format() const noexcept { return format_; }
private:
    void run();
    bool initialize(QString& error);
    std::atomic<bool> running_{false};
    std::thread thread_;
    std::function<void(const float*, uint32_t)> sink_;
    AudioFormat format_;
    QString endpointId_;
    ComPtr<IMMDevice> device_;
    ComPtr<IAudioClient> client_;
    ComPtr<IAudioCaptureClient> capture_;
    HANDLE event_ = nullptr;
    WAVEFORMATEX* nativeFormat_ = nullptr;
    std::vector<float> converted_;
};
}

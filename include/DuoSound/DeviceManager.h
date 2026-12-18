#pragma once
#include "DuoSound/DeviceInfo.h"
#include "DuoSound/ComPtr.h"
#include <atomic>
#include <functional>
#include <mutex>
#include <mmdeviceapi.h>
#include <vector>

namespace duosound {
class DeviceManager {
public:
    DeviceManager();
    ~DeviceManager();
    DeviceManager(const DeviceManager&) = delete;
    std::vector<DeviceInfo> outputDevices() const;
    DeviceInfo defaultOutputDevice() const;
    void setChangedCallback(std::function<void()> callback);
private:
    class NotificationClient;
    ComPtr<IMMDeviceEnumerator> enumerator_;
    NotificationClient* notification_ = nullptr;
};
}

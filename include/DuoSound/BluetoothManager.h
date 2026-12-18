#pragma once
#include "DuoSound/DeviceInfo.h"
namespace duosound {
class BluetoothManager {
public:
    static bool isLikelyBluetooth(const QString& endpointId, const QString& friendlyName, const QString& enumeratorName);
    static QString deviceType(const DeviceInfo& device);
};
}

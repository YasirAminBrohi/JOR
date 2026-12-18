#pragma once
#include "DuoSound/AudioTypes.h"
#include <QString>

namespace duosound {
enum class DeviceConnection { Active, Disabled, Unplugged, NotPresent, Unknown };
struct DeviceInfo {
    QString id;
    QString name;
    QString type;
    DeviceConnection connection = DeviceConnection::Unknown;
    AudioFormat mixFormat;
    bool likelyBluetooth = false;
    bool isDefault = false;
    QString stateText() const;
};
}

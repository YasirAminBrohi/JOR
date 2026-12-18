#include "DuoSound/BluetoothManager.h"
namespace duosound {
bool BluetoothManager::isLikelyBluetooth(const QString& id, const QString& name, const QString& enumerator) {
    const QString joined = (id + " " + name + " " + enumerator).toLower();
    return joined.contains("bthenum") || joined.contains("bluetooth") || joined.contains("airpods") || joined.contains("buds");
}
QString BluetoothManager::deviceType(const DeviceInfo& device) { return device.likelyBluetooth ? QStringLiteral("Bluetooth audio") : QStringLiteral("Windows render endpoint"); }
}

#pragma once
#include "DuoSound/DeviceInfo.h"
#include <set>
#include <vector>
namespace duosound {
inline bool validateRouting(const std::vector<DeviceInfo>& outputs, const QString& captureId, QString& error) {
    if (captureId.isEmpty()) { error="Select a capture source."; return false; }
    std::set<QString> ids;
    for (const auto& output : outputs) {
        if (output.id.isEmpty() || !ids.insert(output.id).second) { error="Each selected output must be a distinct available endpoint."; return false; }
    }
    if (ids.size() < 2) { error="Select at least two participating output devices."; return false; }
    return true;
}
inline bool isDirectPlayback(const QString& endpointId, const QString& captureId) { return endpointId == captureId; }
}

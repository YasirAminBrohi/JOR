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
    if (ids.empty()) { error="Select at least one output device."; return false; }
    return true;
}
inline bool isDirectPlayback(const QString& endpointId, const QString& captureId) { return endpointId == captureId; }
inline QString selectPrimary(const std::vector<DeviceInfo>& outputs, const QString& currentDefault, const QString& requested, bool explicitChoice) {
    if(outputs.empty())return {};
    if(explicitChoice){for(const auto& output:outputs)if(output.id==requested)return output.id;return {};}
    for(const auto& output:outputs)if(output.id==currentDefault)return output.id;
    return outputs.front().id;
}
}

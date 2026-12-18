#pragma once
#include "DuoSound/RoutingSession.h"
namespace duosound {
// Uses the undocumented Windows IPolicyConfig interface for setting defaults.
class WindowsAudioRouting final : public DefaultEndpointBackend {
public:
    bool current(PlaybackRole role, QString& endpoint, QString& error) override;
    bool set(PlaybackRole role, const QString& endpoint, QString& error) override;
    bool endpointVolume(const QString& endpoint, float& value, QString& error);
    bool setEndpointVolume(const QString& endpoint, float value, QString& error);
};
}

#pragma once
#include <QSettings>
#include <QString>
namespace duosound {
class ConfigManager {
public:
    explicit ConfigManager();
    float masterVolume() const;
    void setMasterVolume(float value);
    float volume(const QString& id) const;
    int delay(const QString& id) const;
    void saveOutput(const QString& id, float volume, int delayMs);
private: QSettings settings_; };
}

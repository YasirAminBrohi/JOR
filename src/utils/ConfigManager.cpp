#include "DuoSound/ConfigManager.h"
namespace duosound {
ConfigManager::ConfigManager() : settings_("DuoSound", "DuoSound") {}
float ConfigManager::masterVolume() const { return settings_.value("audio/masterVolume", 1.0).toFloat(); }
void ConfigManager::setMasterVolume(float value) { settings_.setValue("audio/masterVolume", value); }
float ConfigManager::volume(const QString& id) const { return settings_.value("outputs/" + id.toUtf8().toHex() + "/volume", 1.0).toFloat(); }
int ConfigManager::delay(const QString& id) const { return settings_.value("outputs/" + id.toUtf8().toHex() + "/delay", 0).toInt(); }
void ConfigManager::saveOutput(const QString& id, float volume, int delayMs) { const QString key = "outputs/" + id.toUtf8().toHex() + "/"; settings_.setValue(key+"volume", volume); settings_.setValue(key+"delay", delayMs); }
}

#pragma once
#include "DuoSound/RoutingSession.h"
#include <QSettings>
namespace duosound {
class SettingsRoutingJournal final : public RoutingJournal {
public:
    explicit SettingsRoutingJournal(QSettings& settings) : settings_(settings) {}
    bool save(const RoutingSnapshot& snapshot, QString& error) override;
    bool load(RoutingSnapshot& snapshot, bool& present, QString& error) override;
    bool clear(QString& error) override;
private:
    QSettings& settings_;
};
}

#include "DuoSound/SettingsRoutingJournal.h"
#include <QStringList>
namespace duosound {
bool SettingsRoutingJournal::save(const RoutingSnapshot& snapshot, QString& error) {
    QStringList values{snapshot.target,snapshot.original[0],snapshot.original[1],snapshot.original[2]};
    settings_.setValue("routing/recovery",values); settings_.sync();
    if(settings_.status()!=QSettings::NoError) { error="Could not persist the Windows audio recovery record."; return false; } return true;
}
bool SettingsRoutingJournal::load(RoutingSnapshot& snapshot, bool& present, QString& error) {
    settings_.sync(); if(settings_.status()!=QSettings::NoError){error="Could not read the Windows audio recovery record.";return false;}
    present=settings_.contains("routing/recovery");if(!present)return true;
    const auto values=settings_.value("routing/recovery").toStringList();
    if(values.size()!=4 || values[0].isEmpty() || values[1].isEmpty() || values[2].isEmpty() || values[3].isEmpty()){error="The Windows audio recovery record is invalid; no defaults were changed.";return false;}
    snapshot.target=values[0];for(int i=0;i<3;++i)snapshot.original[i]=values[i+1];return true;
}
bool SettingsRoutingJournal::clear(QString& error) {
    settings_.remove("routing/recovery");settings_.sync();if(settings_.status()!=QSettings::NoError){error="Could not clear the Windows audio recovery record.";return false;}return true;
}
}

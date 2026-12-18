#include "DuoSound/RoutingSession.h"
#include "DuoSound/SettingsRoutingJournal.h"
#include <QSettings>
#include <QTemporaryDir>
#include <array>
#include <iostream>
using namespace duosound;
class FakeDefaults final : public DefaultEndpointBackend {
public:
    std::array<QString,3> ids{"speakers","headphones","communications"};
    int failRole=-1; int writes=0;
    bool current(PlaybackRole role,QString& endpoint,QString&) override {endpoint=ids[static_cast<int>(role)];return true;}
    bool set(PlaybackRole role,const QString& endpoint,QString& error) override {const int i=static_cast<int>(role);if(i==failRole){error="simulated set failure";failRole=-1;return false;}ids[i]=endpoint;++writes;return true;}
};
int main(){
    QTemporaryDir tmp;if(!tmp.isValid())return 1;
    QSettings settings(tmp.filePath("routing.ini"),QSettings::IniFormat);
    SettingsRoutingJournal journal(settings);FakeDefaults backend;QString error;
    RoutingSession first(backend,journal);
    if(first.begin("",error)||backend.writes)return 2;
    if(!first.begin("virtual",error))return 3;
    for(const auto& id:backend.ids)if(id!="virtual")return 4;
    if(first.begin("other",error))return 5;
    // A user change after activation must be preserved, including after a crash/restart.
    backend.ids[0]="user-choice";
    QSettings restartedSettings(tmp.filePath("routing.ini"),QSettings::IniFormat);
    SettingsRoutingJournal restartedJournal(restartedSettings);RoutingSession restarted(backend,restartedJournal);
    if(!restarted.restore(error))return 6;
    if(backend.ids[0]!="user-choice" || backend.ids[1]!="headphones" || backend.ids[2]!="communications")return 7;
    backend.failRole=1;
    if(restarted.begin("virtual",error))return 8;
    if(backend.ids[0]!="user-choice" || backend.ids[1]!="headphones" || backend.ids[2]!="communications")return 9;
    RoutingSnapshot snapshot;bool present=true;if(!restartedJournal.load(snapshot,present,error)||present)return 10;
    std::cout<<"Routing transaction and recovery tests passed\n";return 0;
}

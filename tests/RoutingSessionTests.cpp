#include "DuoSound/RoutingSession.h"
#include "DuoSound/SettingsRoutingJournal.h"
#include "DuoSound/Routing.h"
#include "DuoSound/WindowsAudioRouting.h"
#include "DuoSound/DeviceManager.h"
#include "DuoSound/AudioEngine.h"
#include <windows.h>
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
int main(int argc,char** argv){
    if(argc>1 && QString::fromLocal8Bit(argv[1])=="--stream-probe"){
        if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)))return 30;
        int result=0;{
            WindowsAudioRouting backend;QSettings persistent("DuoSound","RoutingProbe");SettingsRoutingJournal journal(persistent);RoutingSession session(backend,journal);QString error;
            if(!session.restore(error)){std::cerr<<"Recovery failed: "<<error.toStdString()<<"\n";result=31;}
            else {DeviceManager manager;std::vector<DeviceInfo> targets;for(const auto& d:manager.outputDevices())if(d.likelyBluetooth)targets.push_back(d);
                if(targets.size()<2){std::cerr<<"Two active Bluetooth endpoints are required\n";result=32;}
                else {targets.resize(2);for(const auto& primary:targets){
                    if(!session.begin(primary.id,error)){std::cerr<<"Switch failed: "<<error.toStdString()<<"\n";result=33;break;}
                    AudioEngine engine;if(!engine.start(targets,primary.id,error)){std::cerr<<"Audio start failed: "<<error.toStdString()<<"\n";result=34;}
                    else {MessageBeep(MB_OK);Sleep(1500);const auto status=engine.statuses();if(status.size()!=1 || status[0].buffer.writtenFrames==0 || status[0].buffer.readFrames==0 || !status[0].error.isEmpty()){std::cerr<<"No verified stream activity\n";result=35;}else std::cout<<"Primary "<<primary.name.toStdString()<<": capture and secondary render frames verified\n";engine.stop();}
                    if(!session.restore(error)){std::cerr<<"Restore failed: "<<error.toStdString()<<"\n";result=36;break;}if(result)break;
                }}
            }
        }CoUninitialize();return result;
    }
    if(argc>1 && QString::fromLocal8Bit(argv[1])=="--switch-probe"){
        if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)))return 20;
        int result=0;{
            WindowsAudioRouting backend;QSettings persistent("DuoSound","RoutingProbe");SettingsRoutingJournal journal(persistent);RoutingSession session(backend,journal);QString error;
            if(!session.restore(error)){std::cerr<<"Could not recover a previous probe: "<<error.toStdString()<<"\n";result=21;}
            else {DeviceManager manager;const auto devices=manager.outputDevices();QString before,target;backend.current(PlaybackRole::Multimedia,before,error);for(const auto& d:devices)if(d.id!=before){target=d.id;break;}
                if(target.isEmpty()){std::cerr<<"No alternate output available\n";result=22;}
                else if(!session.begin(target,error)){std::cerr<<"Switch failed: "<<error.toStdString()<<"\n";result=23;}
                else{QString after;if(!backend.current(PlaybackRole::Multimedia,after,error)||after!=target){std::cerr<<"Switch not verified\n";result=24;}if(!session.restore(error)){std::cerr<<"Restoration failed: "<<error.toStdString()<<"\n";result=25;}else if(!backend.current(PlaybackRole::Multimedia,after,error)||after!=before){std::cerr<<"Original output not restored\n";result=26;}else std::cout<<"Windows default switch and restore verified\n";}
            }
        }CoUninitialize();return result;
    }
    const HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);if(FAILED(com))return 13;
    {WindowsAudioRouting actual;QString endpoint,error;if(!actual.current(PlaybackRole::Multimedia,endpoint,error)||endpoint.isEmpty()){std::cerr<<error.toStdString()<<"\n";CoUninitialize();return 14;}}
    CoUninitialize();
    DeviceInfo wave,ronin,speakers;wave.id="wave";ronin.id="ronin";speakers.id="speakers";
    const std::vector<DeviceInfo> both{wave,ronin};
    if(selectPrimary(both,"wave",{},false)!="wave" || selectPrimary(both,"ronin",{},false)!="ronin" || selectPrimary(both,"speakers",{},false)!="wave")return 11;
    if(selectPrimary({ronin},"speakers",{},false)!="ronin" || selectPrimary(both,"wave","ronin",true)!="ronin" || !selectPrimary(both,"wave","speakers",true).isEmpty())return 12;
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

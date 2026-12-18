#include "DuoSound/WindowsAudioRouting.h"
#include "DuoSound/ComPtr.h"
#include <windows.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <QElapsedTimer>
#include <QThread>
#include <algorithm>

namespace duosound {
namespace {
// Private COM interface, not a supported Windows SDK contract. Its observed ABI
// has SetDefaultEndpoint at vtable slot 13, including the three IUnknown slots.
// Use the COM vtable explicitly: an internal-linkage C++ interface can be wrongly
// devirtualized by optimizing compilers because its implementation is external.
const GUID policyClass={0x870af99c,0x171d,0x4f9e,{0xaf,0x0d,0xe6,0x3d,0xf4,0x0c,0x2b,0xc9}};
const GUID policyInterface={0xf8679f50,0x850a,0x41cf,{0x9c,0x72,0x43,0x0f,0x29,0x02,0x90,0xc8}};
ERole nativeRole(PlaybackRole role) { switch(role){case PlaybackRole::Console:return eConsole;case PlaybackRole::Multimedia:return eMultimedia;case PlaybackRole::Communications:return eCommunications;}return eMultimedia; }
QString hresultMessage(const char* action,HRESULT hr){return QString("%1 (Windows error 0x%2)").arg(QString::fromLatin1(action)).arg(static_cast<quint32>(hr),8,16,QChar('0'));}
bool enumerator(ComPtr<IMMDeviceEnumerator>& result,QString& error){const HRESULT hr=CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,__uuidof(IMMDeviceEnumerator),reinterpret_cast<void**>(result.put()));if(FAILED(hr)){error=hresultMessage("Could not access Windows audio devices",hr);return false;}return true;}
bool volumeInterface(const QString& id,ComPtr<IAudioEndpointVolume>& volume,QString& error){ComPtr<IMMDeviceEnumerator> e;ComPtr<IMMDevice> d;if(!enumerator(e,error))return false;HRESULT hr=e->GetDevice(id.toStdWString().c_str(),d.put());if(SUCCEEDED(hr))hr=d->Activate(__uuidof(IAudioEndpointVolume),CLSCTX_ALL,nullptr,reinterpret_cast<void**>(volume.put()));if(FAILED(hr)){error=hresultMessage("Could not access primary endpoint volume",hr);return false;}return true;}
}
bool WindowsAudioRouting::current(PlaybackRole role,QString& endpoint,QString& error){ComPtr<IMMDeviceEnumerator> e;ComPtr<IMMDevice> device;if(!enumerator(e,error))return false;HRESULT hr=e->GetDefaultAudioEndpoint(eRender,nativeRole(role),device.put());LPWSTR id=nullptr;if(SUCCEEDED(hr))hr=device->GetId(&id);if(FAILED(hr)||!id){error=hresultMessage("Could not read Windows default output",hr);return false;}endpoint=QString::fromWCharArray(id);CoTaskMemFree(id);return true;}
bool WindowsAudioRouting::set(PlaybackRole role,const QString& endpoint,QString& error){QString actual;if(!current(role,actual,error))return false;if(actual==endpoint)return true;ComPtr<IMMDeviceEnumerator> e;ComPtr<IMMDevice> d;if(!enumerator(e,error))return false;HRESULT hr=e->GetDevice(endpoint.toStdWString().c_str(),d.put());DWORD state=0;if(SUCCEEDED(hr))hr=d->GetState(&state);if(FAILED(hr)||state!=DEVICE_STATE_ACTIVE){error="The selected primary output is unavailable.";return false;}ComPtr<IUnknown> policy;hr=CoCreateInstance(policyClass,nullptr,CLSCTX_ALL,policyInterface,reinterpret_cast<void**>(policy.put()));if(SUCCEEDED(hr)){using SetDefault=HRESULT (STDMETHODCALLTYPE*)(IUnknown*,LPCWSTR,ERole);void** table=*reinterpret_cast<void***>(policy.get());auto setDefault=reinterpret_cast<SetDefault>(table[13]);hr=setDefault(policy.get(),endpoint.toStdWString().c_str(),nativeRole(role));}if(FAILED(hr)){error=hresultMessage("Windows could not switch the default output; choose it in Windows Sound settings and retry",hr);return false;}QElapsedTimer timer;timer.start();do{if(current(role,actual,error)&&actual==endpoint)return true;QThread::msleep(25);}while(timer.elapsed()<2000);error="Windows did not confirm the selected default output. Choose it in Windows Sound settings and retry.";return false;}
bool WindowsAudioRouting::endpointVolume(const QString& id,float& value,QString& error){ComPtr<IAudioEndpointVolume> v;if(!volumeInterface(id,v,error))return false;HRESULT hr=v->GetMasterVolumeLevelScalar(&value);if(FAILED(hr)){error=hresultMessage("Could not read primary volume",hr);return false;}return true;}
bool WindowsAudioRouting::setEndpointVolume(const QString& id,float value,QString& error){ComPtr<IAudioEndpointVolume> v;if(!volumeInterface(id,v,error))return false;HRESULT hr=v->SetMasterVolumeLevelScalar(std::clamp(value,0.0f,1.0f),nullptr);if(FAILED(hr)){error=hresultMessage("Could not set primary volume",hr);return false;}return true;}
}

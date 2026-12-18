#include "DuoSound/DeviceManager.h"
#include "DuoSound/BluetoothManager.h"
#include <audioclient.h>
#include <functiondiscoverykeys_devpkey.h>
#include <propvarutil.h>

namespace duosound {
QString DeviceInfo::stateText() const { switch (connection) { case DeviceConnection::Active: return "Connected"; case DeviceConnection::Disabled: return "Disabled"; case DeviceConnection::Unplugged: return "Unplugged"; case DeviceConnection::NotPresent: return "Unavailable"; default: return "Unknown"; } }
namespace {
AudioFormat readFormat(IMMDevice* device) {
    AudioFormat result; ComPtr<IAudioClient> client;
    if (SUCCEEDED(device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(client.put())))) {
        WAVEFORMATEX* f = nullptr;
        if (SUCCEEDED(client->GetMixFormat(&f)) && f) { result.sampleRate=f->nSamplesPerSec; result.channels=f->nChannels; result.bitsPerSample=f->wBitsPerSample; result.floatingPoint = f->wFormatTag == WAVE_FORMAT_IEEE_FLOAT || (f->wFormatTag == WAVE_FORMAT_EXTENSIBLE && reinterpret_cast<WAVEFORMATEXTENSIBLE*>(f)->SubFormat == KSDATAFORMAT_SUBTYPE_IEEE_FLOAT); CoTaskMemFree(f); }
    } return result;
}
DeviceConnection stateOf(DWORD state) { if (state & DEVICE_STATE_ACTIVE) return DeviceConnection::Active; if (state & DEVICE_STATE_DISABLED) return DeviceConnection::Disabled; if (state & DEVICE_STATE_UNPLUGGED) return DeviceConnection::Unplugged; if (state & DEVICE_STATE_NOTPRESENT) return DeviceConnection::NotPresent; return DeviceConnection::Unknown; }
QString propertyString(IPropertyStore* store, const PROPERTYKEY& key) { PROPVARIANT value; PropVariantInit(&value); QString output; if (SUCCEEDED(store->GetValue(key, &value)) && value.vt == VT_LPWSTR && value.pwszVal) output = QString::fromWCharArray(value.pwszVal); PropVariantClear(&value); return output; }
DeviceInfo infoOf(IMMDevice* device, const QString& defaultId) {
    DeviceInfo result; LPWSTR id=nullptr; device->GetId(&id); if (id) { result.id=QString::fromWCharArray(id); CoTaskMemFree(id); }
    DWORD state=0; device->GetState(&state); result.connection=stateOf(state); result.isDefault=result.id==defaultId;
    ComPtr<IPropertyStore> store; QString enumerator;
    if (SUCCEEDED(device->OpenPropertyStore(STGM_READ, store.put()))) { result.name=propertyString(store.get(), PKEY_Device_FriendlyName); enumerator=propertyString(store.get(), PKEY_Device_EnumeratorName); }
    if (result.name.isEmpty()) result.name = "Unnamed audio device";
    result.likelyBluetooth=BluetoothManager::isLikelyBluetooth(result.id, result.name, enumerator); result.type=BluetoothManager::deviceType(result); result.mixFormat=readFormat(device); return result;
}
}
class DeviceManager::NotificationClient final : public IMMNotificationClient {
public:
    explicit NotificationClient(DeviceManager& owner) : owner_(owner) {}
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs_; }
    ULONG STDMETHODCALLTYPE Release() override { const auto n=--refs_; if (!n) delete this; return n; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** out) override { if (!out) return E_POINTER; *out=nullptr; if (riid==__uuidof(IUnknown) || riid==__uuidof(IMMNotificationClient)) { *out=static_cast<IMMNotificationClient*>(this); AddRef(); return S_OK; } return E_NOINTERFACE; }
    HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(LPCWSTR, DWORD) override { notify(); return S_OK; }
    HRESULT STDMETHODCALLTYPE OnDeviceAdded(LPCWSTR) override { notify(); return S_OK; }
    HRESULT STDMETHODCALLTYPE OnDeviceRemoved(LPCWSTR) override { notify(); return S_OK; }
    HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(EDataFlow, ERole, LPCWSTR) override { notify(); return S_OK; }
    HRESULT STDMETHODCALLTYPE OnPropertyValueChanged(LPCWSTR, const PROPERTYKEY) override { notify(); return S_OK; }
private:
    void notify() { std::function<void()> callback; { std::scoped_lock lock(mutex_); callback=callback_; } if (callback) callback(); }
    DeviceManager& owner_; std::atomic<ULONG> refs_{1}; std::mutex mutex_; std::function<void()> callback_;
public: void set(std::function<void()> cb) { std::scoped_lock lock(mutex_); callback_=std::move(cb); }
};
DeviceManager::DeviceManager() { CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(enumerator_.put())); if (enumerator_) { notification_=new NotificationClient(*this); enumerator_->RegisterEndpointNotificationCallback(notification_); } }
DeviceManager::~DeviceManager() { if (enumerator_ && notification_) enumerator_->UnregisterEndpointNotificationCallback(notification_); if (notification_) notification_->Release(); }
std::vector<DeviceInfo> DeviceManager::outputDevices() const { std::vector<DeviceInfo> result; if (!enumerator_) return result; const auto def=defaultOutputDevice(); ComPtr<IMMDeviceCollection> collection; if (FAILED(enumerator_->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, collection.put()))) return result; UINT count=0; collection->GetCount(&count); for (UINT i=0;i<count;++i) { ComPtr<IMMDevice> d; if (SUCCEEDED(collection->Item(i,d.put()))) result.push_back(infoOf(d.get(), def.id)); } return result; }
DeviceInfo DeviceManager::defaultOutputDevice() const { DeviceInfo result; if (!enumerator_) return result; ComPtr<IMMDevice> d; if (SUCCEEDED(enumerator_->GetDefaultAudioEndpoint(eRender,eMultimedia,d.put()))) result=infoOf(d.get(), {}); return result; }
void DeviceManager::setChangedCallback(std::function<void()> callback) { if (notification_) notification_->set(std::move(callback)); }
}

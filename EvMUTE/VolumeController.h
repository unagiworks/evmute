#pragma once
#include <Windows.h>
#include <MMDeviceAPI.h>
#include <endpointvolume.h>
#include <atomic>
#include <mutex>

class VolumeController : public IMMNotificationClient
{
    IMMDeviceEnumerator* deviceEnum = nullptr;
    std::atomic<ULONG> refCount{ 1 };
    std::atomic<bool> callbackRegistered{ false };
    std::mutex callbackMutex;

public:
    VolumeController();
    virtual ~VolumeController();

    bool IsMuted();
    void SetMute(bool tomute);

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject) override;
    ULONG STDMETHODCALLTYPE AddRef(void) override;
    ULONG STDMETHODCALLTYPE Release(void) override;
    HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(_In_ LPCWSTR pwstrDeviceId, _In_ DWORD dwNewState) override;
    HRESULT STDMETHODCALLTYPE OnDeviceAdded(_In_ LPCWSTR pwstrDeviceId) override;
    HRESULT STDMETHODCALLTYPE OnDeviceRemoved(_In_ LPCWSTR pwstrDeviceId) override;
    HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(_In_ EDataFlow flow, _In_ ERole role, _In_ LPCWSTR pwstrDefaultDeviceId) override;
    HRESULT STDMETHODCALLTYPE OnPropertyValueChanged(_In_  LPCWSTR pwstrDeviceId, _In_ const PROPERTYKEY key) override;
private:
    void GetDefaultDevice();
};

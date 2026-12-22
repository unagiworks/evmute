#include "VolumeController.h"
#include <MMDeviceAPI.h>
#include <endpointvolume.h>
#include <Functiondiscoverykeys_devpkey.h>
#include <rpc.h>        // UuidToString
#pragma comment( lib, "Rpcrt4.lib" )

VolumeController::VolumeController()
{
    HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), NULL, CLSCTX_INPROC_SERVER, __uuidof(IMMDeviceEnumerator), reinterpret_cast<LPVOID*>(&deviceEnum));
    if (SUCCEEDED(hr) && deviceEnum != nullptr)
    {
        if (SUCCEEDED(deviceEnum->RegisterEndpointNotificationCallback(this)))
        {
            callbackRegistered.store(true);
        }
        else
        {
            SPDLOG_ERROR("RegisterEndpointNotificationCallback");
        }
    }
    else
    {
        deviceEnum = nullptr;
        SPDLOG_ERROR("CoCreateInstance(MMDeviceEnumerator) failed: 0x{:08X}", static_cast<unsigned long>(hr));
    }
}

VolumeController::~VolumeController()
{
    if (deviceEnum != nullptr)
    {
        bool wasRegistered = callbackRegistered.exchange(false);
        if (wasRegistered)
        {
            deviceEnum->UnregisterEndpointNotificationCallback(this);
        }
        std::lock_guard<std::mutex> lock(callbackMutex);
        deviceEnum->Release();
        deviceEnum = nullptr;
    }
}

bool VolumeController::IsMuted()
{
    BOOL muted = FALSE;
    if (deviceEnum == nullptr)
    {
        return false;
    }

    IMMDevice* defaultDevice = nullptr;
    IAudioEndpointVolume* endpointVolume = nullptr;
    HRESULT hr = deviceEnum->GetDefaultAudioEndpoint(eRender, eConsole, &defaultDevice);
    if (SUCCEEDED(hr) && defaultDevice != nullptr)
    {
        hr = defaultDevice->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_INPROC_SERVER, NULL, reinterpret_cast<LPVOID*>(&endpointVolume));
        if (SUCCEEDED(hr) && endpointVolume != nullptr)
        {
            HRESULT muteHr = endpointVolume->GetMute(&muted);
            if (SUCCEEDED(muteHr))
            {
                SPDLOG_DEBUG("Mute state:{}", muted);
            }
            endpointVolume->Release();
        }
#ifdef ENABLE_LOGWINDOW
        {
            LPWSTR wstrDefaultID = nullptr;
            if (SUCCEEDED(defaultDevice->GetId(&wstrDefaultID)) && wstrDefaultID != nullptr)
            {
                SPDLOG_DEBUG(L"GetDefaultDeviceID:{}", wstrDefaultID);
                CoTaskMemFree(wstrDefaultID);
            }
            IPropertyStore* pProperties = nullptr;
            if (SUCCEEDED(defaultDevice->OpenPropertyStore(STGM_READ, &pProperties)) && pProperties != nullptr)
            {
                PROPVARIANT vName;
                PropVariantInit(&vName);
                if (SUCCEEDED(pProperties->GetValue(PKEY_Device_FriendlyName, &vName)) && vName.vt == VT_LPWSTR && vName.pwszVal != nullptr)
                {
                    SPDLOG_DEBUG(L"FriendlyName:{}", vName.pwszVal);
                }
                PropVariantClear(&vName);
                pProperties->Release();
            }
        }
#endif
        defaultDevice->Release();
    }
    return muted != FALSE;
}

void VolumeController::SetMute(bool tomute)
{
    if (deviceEnum == nullptr)
    {
        return;
    }

    IMMDevice* defaultDevice = nullptr;
    IAudioEndpointVolume* endpointVolume = nullptr;
    HRESULT hr = deviceEnum->GetDefaultAudioEndpoint(eRender, eConsole, &defaultDevice);
    if (SUCCEEDED(hr) && defaultDevice != nullptr)
    {
        hr = defaultDevice->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_INPROC_SERVER, NULL, reinterpret_cast<LPVOID*>(&endpointVolume));
        if (SUCCEEDED(hr) && endpointVolume != nullptr)
        {
            endpointVolume->SetMute(tomute ? TRUE : FALSE, NULL);
            endpointVolume->Release();
        }
        defaultDevice->Release();
    }
}

HRESULT __stdcall VolumeController::QueryInterface(REFIID riid, void** ppvObject)
{
    if (ppvObject == nullptr)
    {
        return E_POINTER;
    }
    if (riid == IID_IUnknown || riid == __uuidof(IMMNotificationClient))
    {
        *ppvObject = static_cast<IMMNotificationClient*>(this);
        AddRef();
        return S_OK;
    }
    *ppvObject = NULL;
    return E_NOINTERFACE;
}

ULONG __stdcall VolumeController::AddRef(void)
{
    return ++refCount;
}

ULONG __stdcall VolumeController::Release(void)
{
    return --refCount;
}

HRESULT __stdcall VolumeController::OnDeviceStateChanged(LPCWSTR pwstrDeviceId, DWORD dwNewState)
{
    if (!callbackRegistered.load())
    {
        return S_OK;
    }
    std::lock_guard<std::mutex> lock(callbackMutex);
    if (!callbackRegistered.load() || deviceEnum == nullptr)
    {
        return S_OK;
    }

    LPCWSTR safeDeviceId = pwstrDeviceId ? pwstrDeviceId : L"(null)";
    switch (dwNewState)
    {
    case DEVICE_STATE_UNPLUGGED:
        SPDLOG_DEBUG(L"OnDeviceStateChanged pwstrDeviceId:{} / DEVICE_STATE_UNPLUGGED:{}", safeDeviceId, (int)dwNewState);
#ifdef ENABLE_LOGWINDOW
        if (pwstrDeviceId != nullptr)
        {
            IMMDevice* immDevice = nullptr;
            if (SUCCEEDED(deviceEnum->GetDevice(pwstrDeviceId, &immDevice)) && immDevice != nullptr)
            {
                LPWSTR wstrDefaultID = nullptr;
                if (SUCCEEDED(immDevice->GetId(&wstrDefaultID)) && wstrDefaultID != nullptr)
                {
                    SPDLOG_DEBUG(L"GetDefaultDeviceID:{}", wstrDefaultID);
                    CoTaskMemFree(wstrDefaultID);
                }
                IPropertyStore* pProperties = nullptr;
                if (SUCCEEDED(immDevice->OpenPropertyStore(STGM_READ, &pProperties)) && pProperties != nullptr)
                {
                    PROPVARIANT vName;
                    PropVariantInit(&vName);
                    if (SUCCEEDED(pProperties->GetValue(PKEY_Device_FriendlyName, &vName)) && vName.vt == VT_LPWSTR && vName.pwszVal != nullptr)
                    {
                        SPDLOG_DEBUG(L"FriendlyName:{}", vName.pwszVal);
                    }
                    PropVariantClear(&vName);
                    pProperties->Release();
                }
                immDevice->Release();
            }
        }
#endif
        // pwstrDeviceIdがdefaultDeviceと同じで、UNPLUGGGEDならミュートにする。などが考えられる。
        break;
    case DEVICE_STATE_ACTIVE:
        SPDLOG_DEBUG(L"OnDeviceStateChanged pwstrDeviceId:{} / DEVICE_STATE_ACTIVE:{}", safeDeviceId, (int)dwNewState);
        break;
    case DEVICE_STATE_DISABLED:
        SPDLOG_DEBUG(L"OnDeviceStateChanged pwstrDeviceId:{} / DEVICE_STATE_DISABLED:{}", safeDeviceId, (int)dwNewState);
        break;
    case DEVICE_STATE_NOTPRESENT:
        SPDLOG_DEBUG(L"OnDeviceStateChanged pwstrDeviceId:{} / DEVICE_STATE_NOTPRESENT:{}", safeDeviceId, (int)dwNewState);
        break;
    }
    return S_OK;
}

HRESULT __stdcall VolumeController::OnDeviceAdded(LPCWSTR pwstrDeviceId)
{
    SPDLOG_DEBUG(L"OnDeviceAdded pwstrDeviceId:{}", pwstrDeviceId ? pwstrDeviceId : L"(null)");
    return S_OK;
}

HRESULT __stdcall VolumeController::OnDeviceRemoved(LPCWSTR pwstrDeviceId)
{
    SPDLOG_DEBUG(L"OnDeviceRemoved pwstrDeviceId:{}", pwstrDeviceId ? pwstrDeviceId : L"(null)");
    return S_OK;
}

HRESULT __stdcall VolumeController::OnDefaultDeviceChanged(EDataFlow flow, ERole role, LPCWSTR pwstrDefaultDeviceId)
{
    SPDLOG_DEBUG(L"OnDefaultDeviceChanged EDataFlow:{} / ERole:{} / pwstrDefaultDeviceId:{}", (int)flow, (int)role, pwstrDefaultDeviceId ? pwstrDefaultDeviceId : L"(null)");
    // Only listen for console and communication device changes.
    if ((role != eConsole && role != eCommunications) ||
        (flow != eRender && flow != eCapture))
    {
        return S_OK;
    }
    return S_OK;
}

HRESULT __stdcall VolumeController::OnPropertyValueChanged(LPCWSTR pwstrDeviceId, const PROPERTYKEY key)
{
#ifdef ENABLE_LOGWINDOW
    RPC_WSTR waString = nullptr;
    if (UuidToString(&key.fmtid, &waString) == RPC_S_OK && waString != nullptr)
    {
        SPDLOG_DEBUG(L"OnPropertyValueChanged pwstrDeviceId:{} / PROPERTYKEY:guid {}, pid:{}", pwstrDeviceId ? pwstrDeviceId : L"(null)", reinterpret_cast<LPCWSTR>(waString), key.pid);
        RpcStringFree(&waString);
    }
#else
    UNREFERENCED_PARAMETER(pwstrDeviceId);
    UNREFERENCED_PARAMETER(key);
#endif
    return S_OK;
}

void VolumeController::GetDefaultDevice()
{
}

#include "PowerSupport.h"
#include <cstring>
#include <rpc.h>
#pragma comment(lib, "Rpcrt4.lib")

PowerSupport::PowerSupport()
{
    SYSTEM_POWER_CAPABILITIES spc = {};
    if (CallNtPowerInformation(SystemPowerCapabilities, nullptr, 0, &spc, sizeof(spc)) == 0) {
        SPDLOG_INFO(L"Connected Standby (Modern Standby) : {}", spc.AoAc);
        modernStandbySupport = !!spc.AoAc;
    }
}

PowerSupport::~PowerSupport()
{
    UnregisterStandbyMessage();
}

bool PowerSupport::IsModernStandby() const
{
    return modernStandbySupport;
}

bool PowerSupport::RegisterStandbyMessage(HWND hwnd)
{
    UnregisterStandbyMessage();
    isSuspended = false;

    if (const HMODULE user32 = GetModuleHandle(TEXT("user32.dll"))) {
        using RegisterSuspendResumeNotificationFn = HPOWERNOTIFY(WINAPI*)(HANDLE, DWORD);
        const auto fnRegister = reinterpret_cast<RegisterSuspendResumeNotificationFn>(
            GetProcAddress(user32, "RegisterSuspendResumeNotification"));
        if (fnRegister != nullptr) {
            suspendResumeNotifyHandle = fnRegister(hwnd, DEVICE_NOTIFY_WINDOW_HANDLE);
            SPDLOG_INFO(L"RegisterSuspendResumeNotification handle:{:x}", reinterpret_cast<uintptr_t>(suspendResumeNotifyHandle));
        }
    }

    if (modernStandbySupport) {
        // Modern Standby ではサスペンド移行通知(DAM)に遅延があるため、即時ミュート向けにディスプレイ状態も監視する
        powerNotifyHandle = RegisterPowerSettingNotification(hwnd, &GUID_CONSOLE_DISPLAY_STATE, DEVICE_NOTIFY_WINDOW_HANDLE);
        if (powerNotifyHandle == nullptr) {
            powerNotifyHandle = RegisterPowerSettingNotification(hwnd, &GUID_MONITOR_POWER_ON, DEVICE_NOTIFY_WINDOW_HANDLE);
        }
        return powerNotifyHandle != nullptr || suspendResumeNotifyHandle != nullptr;
    }
    return true;
}

void PowerSupport::UnregisterStandbyMessage()
{
    if (powerNotifyHandle != nullptr) {
        UnregisterPowerSettingNotification(powerNotifyHandle);
        powerNotifyHandle = nullptr;
    }
    if (suspendResumeNotifyHandle != nullptr) {
        if (const HMODULE user32 = GetModuleHandle(TEXT("user32.dll"))) {
            using UnregisterSuspendResumeNotificationFn = BOOL(WINAPI*)(HPOWERNOTIFY);
            const auto fnUnregister = reinterpret_cast<UnregisterSuspendResumeNotificationFn>(
                GetProcAddress(user32, "UnregisterSuspendResumeNotification"));
            if (fnUnregister != nullptr) {
                fnUnregister(suspendResumeNotifyHandle);
            }
        }
        suspendResumeNotifyHandle = nullptr;
    }
}

PowerSupport::POWER_RESUME_STATUS PowerSupport::HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    if (uMsg != WM_POWERBROADCAST) {
        return POWER_RESUME_STATUS::NONE;
    }

    switch (wParam)
    {
    case PBT_POWERSETTINGCHANGE:
    {
        const auto* lppbc = reinterpret_cast<const POWERBROADCAST_SETTING*>(lParam);
        if (lppbc == nullptr || lppbc->DataLength < sizeof(DWORD)) {
            return POWER_RESUME_STATUS::NONE;
        }
        DWORD state = 0;
        std::memcpy(&state, lppbc->Data, sizeof(DWORD));
#ifdef ENABLE_LOGWINDOW
        RPC_WSTR waString = nullptr;
        if (UuidToString(&lppbc->PowerSetting, &waString) == RPC_S_OK && waString != nullptr) {
            SPDLOG_INFO(L"PBT_POWERSETTINGCHANGE guid:{} length:{} state:{}", reinterpret_cast<LPCWSTR>(waString), lppbc->DataLength, state);
            RpcStringFree(&waString);
        }
#endif
        if (lppbc->PowerSetting == GUID_CONSOLE_DISPLAY_STATE) {
            if (state == PowerMonitorOff) {
                if (!isSuspended) {
                    isSuspended = true;
                    return POWER_RESUME_STATUS::SUSPEND;
                }
                return POWER_RESUME_STATUS::NONE;
            }
            if (state == PowerMonitorOn) {
                if (isSuspended) {
                    isSuspended = false;
                    return POWER_RESUME_STATUS::RESUME;
                }
                return POWER_RESUME_STATUS::NONE;
            }
            // PowerMonitorDim (2) 等は状態遷移として扱わない
            return POWER_RESUME_STATUS::NONE;
        }
        if (lppbc->PowerSetting == GUID_MONITOR_POWER_ON) {
            if (state == 0) {
                if (!isSuspended) {
                    isSuspended = true;
                    return POWER_RESUME_STATUS::SUSPEND;
                }
                return POWER_RESUME_STATUS::NONE;
            }
            if (isSuspended) {
                isSuspended = false;
                return POWER_RESUME_STATUS::RESUME;
            }
            return POWER_RESUME_STATUS::NONE;
        }
        return POWER_RESUME_STATUS::NONE;
    }
    case PBT_APMSUSPEND:
        SPDLOG_INFO(L"PBT_APMSUSPEND:{}", static_cast<uintptr_t>(lParam));
        if (!isSuspended) {
            isSuspended = true;
            return POWER_RESUME_STATUS::SUSPEND;
        }
        return POWER_RESUME_STATUS::NONE;
    case PBT_APMRESUMESUSPEND:
        SPDLOG_INFO(L"PBT_APMRESUMESUSPEND:{}", static_cast<uintptr_t>(lParam));
        if (isSuspended) {
            isSuspended = false;
            return POWER_RESUME_STATUS::RESUME;
        }
        return POWER_RESUME_STATUS::NONE;
    case PBT_APMRESUMEAUTOMATIC:
        SPDLOG_INFO(L"PBT_APMRESUMEAUTOMATIC:{}", static_cast<uintptr_t>(lParam));
        return POWER_RESUME_STATUS::NONE;
    default:
        return POWER_RESUME_STATUS::NONE;
    }
}

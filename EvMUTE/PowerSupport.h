#pragma once
#include <PowrProf.h>
#pragma comment(lib, "Powrprof.lib")

class PowerSupport
{
    bool modernStandbySupport = false;
    bool isSuspended = false;               // サスペンド／画面オフ遷移中フラグ（起動時の誤復帰通知と二重発火を抑止）
    HPOWERNOTIFY powerNotifyHandle = nullptr;
    HPOWERNOTIFY suspendResumeNotifyHandle = nullptr;
public:
    PowerSupport();
    ~PowerSupport();

    enum class POWER_RESUME_STATUS { NONE, SUSPEND, RESUME };

    bool IsModernStandby() const;
    bool RegisterStandbyMessage(HWND hwnd);
    void UnregisterStandbyMessage();
    POWER_RESUME_STATUS HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam);
};

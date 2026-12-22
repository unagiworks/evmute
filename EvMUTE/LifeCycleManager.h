#pragma once
/*
    プロセススクワッティングマネージャー
    LifeCycleManager::

    機能：
        o レジストリへの登録と削除
        o スタートアップへの登録と削除

        終了メッセージへの常駐解除確認
            WM_QUERYENDSESSION
            WM_ENDSESSION

        シャットダウンメッセージへの応答処理
            ShutdownBlockReasonCreate
            ShutdownBlockReasonDestroy

        o Application Auto Re-Open
            RegisterApplicationRestart

        終了処理の遅延
            SetProcessShutdownParameters

        o 二重起動抑止

        o コマンドライン解析
*/
#include <windows.h>
#include <string>
#include <map>
#include <optional>

class LifeCycleManager
{
public:
    using CMDARGSTYPE = std::map<std::wstring, std::wstring>;

    LifeCycleManager();
    explicit LifeCycleManager(bool restartManager);
    ~LifeCycleManager();

    enum class STARTUPSTATUS { NOSTART, ALLUSER, PERUSER, AUTORESTART };

    bool SingleProcess(bool global = false);
    bool ProgramExit();
    STARTUPSTATUS IsAutoStart() const;
    BOOL AutoStart(STARTUPSTATUS status);
    BOOL RemoveAutoStart();
    std::optional<std::wstring> GetCommandLineArg(const std::wstring key);


    LRESULT WindowMessageFilter(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

private:
    HANDLE hMutex = NULL;
    bool autoRunMode = false;
    CMDARGSTYPE commandLineArgs;
    CMDARGSTYPE ParseCommandLine(LPCWSTR commandline = nullptr, bool optionLowerCase = true, LPCWSTR optionswitch = L"-/");
};


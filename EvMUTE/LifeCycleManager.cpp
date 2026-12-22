#include <windows.h>
#include <strsafe.h>
#include <shlwapi.h>
#include <map>
#include <optional>
#include "LifeCycleManager.h"
#include <WinReg/WinReg.hpp>

#define EVMUTE_CMDOPTION_AUTOSTART      L"-run"
#define EVMUTE_CMDOPTION_REGAUTOSTART   L"-autostart"
#define EVMUTE_CMDOPTION_NOAUTORUNMODE  L"noautorun"

LifeCycleManager::LifeCycleManager()
{
    SPDLOG_TRACE("LifeCycleManager");
    commandLineArgs = ParseCommandLine();
#ifdef _UWP
    autoRunMode = false;
#else
    autoRunMode = true;
#endif
    if (GetCommandLineArg(EVMUTE_CMDOPTION_AUTOSTART) || GetCommandLineArg(EVMUTE_CMDOPTION_REGAUTOSTART)) {
        autoRunMode = true;
    }
    if (GetCommandLineArg(EVMUTE_CMDOPTION_NOAUTORUNMODE)) {
        autoRunMode = false;
    }
    SPDLOG_INFO("AutoRun Mode:{}", autoRunMode ? "true" : "false");
}

LifeCycleManager::LifeCycleManager(bool restartManager) : LifeCycleManager::LifeCycleManager()
{
    if (restartManager) {
        //RegisterApplicationRestart(L"--restart", RESTART_NO_CRASH | RESTART_NO_HANG | RESTART_NO_REBOOT);
        //SPDLOG_TRACE("RegisterApplicationRestart");
    }
}

LifeCycleManager::~LifeCycleManager()
{
    ProgramExit();
}

bool LifeCycleManager::SingleProcess(bool global)
{
    if (hMutex != NULL) {
        ProgramExit();
    }
    if (global) {
        hMutex = CreateMutex(NULL, FALSE, L"Global\\EvMUTE mutex");
    }
    else {
        hMutex = CreateMutex(NULL, FALSE, L"EvMUTE mutex");
    }
    if (hMutex == NULL) {
        return false;
    }
    else if (GetLastError() == ERROR_ALREADY_EXISTS)
    {
        CloseHandle(hMutex);
        hMutex = NULL;
        return false;
    }

    return true;
}

bool LifeCycleManager::ProgramExit()
{
    if (hMutex != NULL) {
        CloseHandle(hMutex);
        hMutex = NULL;
        return true;
    }
    return false;
}

LifeCycleManager::STARTUPSTATUS LifeCycleManager::IsAutoStart() const
{
    const std::wstring autorunSubKey = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Run";
    try {
        winreg::RegKey hck_key{ HKEY_CURRENT_USER, autorunSubKey, KEY_READ };
        DWORD type = hck_key.QueryValueType(L"EvMUTE");
        if (type == REG_SZ || type == REG_EXPAND_SZ) {
            return STARTUPSTATUS::PERUSER;
        }
    }
    catch (const winreg::RegException& e)
    {
        UNREFERENCED_PARAMETER(e);
        SPDLOG_DEBUG("WinReg exception: HKEY_CURRENT_USER {}", e.what());
    }
    return STARTUPSTATUS::NOSTART;
}

BOOL LifeCycleManager::AutoStart(STARTUPSTATUS status)
{
    UNREFERENCED_PARAMETER(status);
    if (!autoRunMode) return FALSE;
    if (GetCommandLineArg(EVMUTE_CMDOPTION_AUTOSTART)) return FALSE;
    const std::wstring autorunSubKey = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Run";
    wchar_t modulePath[MAX_PATH] = {};
    wchar_t fullPath[1024] = {};
    wchar_t unexpandedPath[1024] = {};
    SPDLOG_TRACE("AutoStart");
    DWORD pathLen = GetModuleFileNameW(NULL, modulePath, ARRAYSIZE(modulePath));
    if (pathLen == 0 || pathLen >= ARRAYSIZE(modulePath)) {
        return FALSE;
    }

    DWORD fullLen = GetFullPathNameW(modulePath, ARRAYSIZE(fullPath), fullPath, NULL);
    LPCWSTR resolvedPath = (fullLen > 0 && fullLen < ARRAYSIZE(fullPath)) ? fullPath : modulePath;
    SPDLOG_INFO(L"AutoRun GetFullPathName:{}", resolvedPath);

    std::wstring exePath;
    if (PathUnExpandEnvStringsW(resolvedPath, unexpandedPath, ARRAYSIZE(unexpandedPath))) {
        exePath = unexpandedPath;
    }
    else {
        exePath = resolvedPath;
    }
    SPDLOG_INFO(L"AutoRun PathUnExpandEnvStrings:{}", exePath);

    std::wstring commandLine = exePath;
    if (commandLine.empty() || commandLine.front() != L'"') {
        commandLine = L"\"" + commandLine + L"\"";
    }
    commandLine += L" -" EVMUTE_CMDOPTION_AUTOSTART;

    try {
        winreg::RegKey key{ HKEY_CURRENT_USER, autorunSubKey };
        key.SetExpandStringValue(L"EvMUTE", commandLine);
        SPDLOG_INFO(L"AutoRun Registory:{} CommandLine:{}", autorunSubKey, commandLine);
    }
    catch (const winreg::RegException& e)
    {
        UNREFERENCED_PARAMETER(e);
        SPDLOG_ERROR("WinReg exeption: {}", e.what());
        return FALSE;
    }
    return TRUE;
}

BOOL LifeCycleManager::RemoveAutoStart()
{
    if (!autoRunMode) return FALSE;
    const std::wstring autorunSubKey = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Run";
    try {
        winreg::RegKey key{ HKEY_CURRENT_USER, autorunSubKey };
        key.DeleteValue(L"EvMUTE");
        SPDLOG_INFO(L"Removed AutoRun Registory:{}", autorunSubKey);
    }
    catch (const winreg::RegException& e)
    {
        UNREFERENCED_PARAMETER(e);
        SPDLOG_ERROR("WinReg exeption: {}", e.what());
        return FALSE;
    }
    return TRUE;
}

std::optional<std::wstring> LifeCycleManager::GetCommandLineArg(const std::wstring key)
{
    const auto it = commandLineArgs.find(key);
    if (it == commandLineArgs.cend()) {
        return std::nullopt;
    }
    return it->second;
}

LRESULT LifeCycleManager::WindowMessageFilter(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_CLOSE:
        SPDLOG_DEBUG(L"LifeCycleManager:WindowMessageFilter:WM_CLOSE:hwnd{:x} wParam:{} lParam:{}", reinterpret_cast<uintptr_t>(hwnd), static_cast<uintptr_t>(wParam), static_cast<uintptr_t>(lParam));
        //if (MessageBox(NULL, L"Would you like to remove existing programs?", L"EvMUTE", MB_OKCANCEL | MB_ICONQUESTION) == IDOK)
        //{
        //    RemoveAutoStart();
        //    DestroyWindow(hwnd);
        //    return TRUE;
        //}
        break;
    //case WM_QUERYENDSESSION:
    //    RegisterApplicationRestart(L"--restart", RESTART_NO_CRASH | RESTART_NO_HANG | RESTART_NO_REBOOT);
    //    SPDLOG_TRACE("RegisterApplicationRestart");
    //    return TRUE;
    //    break;
    }
    return FALSE;
}


/*
C:\TEMP\PROGRAM\proc.exe -s --autostart test /p:"日本語も使える" "document and settings"
key, value
{0} = C:\TEMP\PROGRAM\proc.exe
{1} = test
{2} = document and settings
-AUTOSTART = ""
S = ""
P = 日本語も使える
*/
LifeCycleManager::CMDARGSTYPE LifeCycleManager::ParseCommandLine(LPCWSTR commandLine, bool optionLowerCase, LPCWSTR optionSwitch)
{
    CMDARGSTYPE args;
    wchar_t key[1024] = {};
    wchar_t value[1024] = {};
    int nArgs;
    int nNokey = 0;
    LPTSTR *lplpszArgs;

    lplpszArgs = CommandLineToArgvW(commandLine ? commandLine : GetCommandLine(), &nArgs);
    if (lplpszArgs == nullptr) {
        return args;
    }
    for (int i = 0; i < nArgs; i++) {

        if (StrCSpn(lplpszArgs[i], optionSwitch) == 0) {
            int valuepos = StrCSpn(&lplpszArgs[i][1], L":");
            StringCchCopyN(key, ARRAYSIZE(key), &lplpszArgs[i][1], valuepos);
            if (optionLowerCase) {
                CharLower(key);
            }
            if (lplpszArgs[i][1 + valuepos] == L':') {
                StringCchCopy(value, ARRAYSIZE(value), &lplpszArgs[i][2 + valuepos]);
            }
            else {
                value[0] = L'\0';
            }
        }
        else {
            StringCchPrintf(key, ARRAYSIZE(key), L"{%d}", nNokey);
            StringCchCopy(value, ARRAYSIZE(value), lplpszArgs[i]);
            nNokey++;
        }
        args[key] = value;
        SPDLOG_DEBUG(L"ParseCommandLine {} key:{} value:{}", i, key, value);
    }
    LocalFree(lplpszArgs);

    return args;
}

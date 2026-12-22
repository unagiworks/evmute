// ElverWixUtilities.cpp : DLL アプリケーション用にエクスポートされる関数を定義します。

#include "stdafx.h"

#include <windows.h>
#include <msi.h>
#include <msiquery.h>
#include <shellapi.h>
#include <shlwapi.h>

#include <string>
#include <vector>

#pragma comment(lib, "msi.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "shlwapi.lib")

namespace {

void LogMessage(MSIHANDLE hInstall, const std::wstring& message)
{
    PMSIHANDLE hRecord = MsiCreateRecord(1);
    if (hRecord)
    {
        MsiRecordSetStringW(hRecord, 0, message.c_str());
        MsiProcessMessage(hInstall, INSTALLMESSAGE_INFO, hRecord);
    }
}

UINT GetMsiProperty(MSIHANDLE hInstall, LPCWSTR name, std::wstring& value)
{
    DWORD cch = 0;
    UINT ret = MsiGetPropertyW(hInstall, name, const_cast<LPWSTR>(L""), &cch);
    if (ret == ERROR_MORE_DATA)
    {
        std::vector<WCHAR> buf(static_cast<size_t>(cch) + 1, L'\0');
        DWORD bufSize = cch + 1;
        ret = MsiGetPropertyW(hInstall, name, buf.data(), &bufSize);
        if (ret == ERROR_SUCCESS)
        {
            value.assign(buf.data(), bufSize);
        }
    }
    else if (ret == ERROR_SUCCESS)
    {
        value.clear();
    }
    return ret;
}

UINT GetFormattedMsiProperty(MSIHANDLE hInstall, LPCWSTR name, std::wstring& value)
{
    std::wstring raw;
    UINT ret = GetMsiProperty(hInstall, name, raw);
    if (ret != ERROR_SUCCESS || raw.empty())
    {
        value = raw;
        return ret;
    }

    PMSIHANDLE hRecord = MsiCreateRecord(0);
    if (!hRecord)
    {
        return ERROR_OUTOFMEMORY;
    }

    ret = MsiRecordSetStringW(hRecord, 0, raw.c_str());
    if (ret != ERROR_SUCCESS)
    {
        return ret;
    }

    DWORD cch = 0;
    ret = MsiFormatRecordW(hInstall, hRecord, const_cast<LPWSTR>(L""), &cch);
    if (ret == ERROR_MORE_DATA)
    {
        std::vector<WCHAR> buf(static_cast<size_t>(cch) + 1, L'\0');
        DWORD bufSize = cch + 1;
        ret = MsiFormatRecordW(hInstall, hRecord, buf.data(), &bufSize);
        if (ret == ERROR_SUCCESS)
        {
            value.assign(buf.data(), bufSize);
        }
    }
    else if (ret == ERROR_SUCCESS)
    {
        value.clear();
    }
    return ret;
}

bool IsMsiPropertySet(MSIHANDLE hInstall, LPCWSTR name)
{
    std::wstring value;
    return GetMsiProperty(hInstall, name, value) == ERROR_SUCCESS && !value.empty();
}

} // namespace

extern "C" UINT __stdcall ElverWixPathUnExpandAndQuote(MSIHANDLE hInstall)
{
    LogMessage(hInstall, L"ElverWixPathUnExpandAndQuote: Initialized.");

    std::wstring targetPath;
    if (GetFormattedMsiProperty(hInstall, L"ElverWixTargetPath", targetPath) != ERROR_SUCCESS)
    {
        LogMessage(hInstall, L"ElverWixPathUnExpandAndQuote: Failed to get ElverWixTargetPath.");
        return ERROR_INSTALL_FAILURE;
    }

    WCHAR path[MAX_PATH] = L"";
    if (!PathUnExpandEnvStringsW(targetPath.c_str(), path, MAX_PATH))
    {
        wcsncpy_s(path, targetPath.c_str(), _TRUNCATE);
    }
    PathQuoteSpacesW(path);

    LogMessage(hInstall, std::wstring(L"ElverWixPathUnExpandAndQuote: path=") + path);

    if (MsiSetPropertyW(hInstall, L"ElverWixTargetPath", path) != ERROR_SUCCESS)
    {
        LogMessage(hInstall, L"ElverWixPathUnExpandAndQuote: Failed to set ElverWixTargetPath.");
        return ERROR_INSTALL_FAILURE;
    }

    return ERROR_SUCCESS;
}

extern "C" UINT __stdcall ElverWixShellExec(MSIHANDLE hInstall)
{
    LogMessage(hInstall, L"ElverWixShellExec: Initialized.");

    std::wstring target;
    std::wstring param;
    if (GetFormattedMsiProperty(hInstall, L"ElverWixShellExecTarget", target) != ERROR_SUCCESS)
    {
        LogMessage(hInstall, L"ElverWixShellExec: Failed to get ElverWixShellExecTarget.");
        return ERROR_INSTALL_FAILURE;
    }
    if (GetFormattedMsiProperty(hInstall, L"ElverWixShellExecParam", param) != ERROR_SUCCESS)
    {
        LogMessage(hInstall, L"ElverWixShellExec: Failed to get ElverWixShellExecParam.");
        return ERROR_INSTALL_FAILURE;
    }

    std::vector<WCHAR> execDir(target.begin(), target.end());
    execDir.push_back(L'\0');
    PathRemoveFileSpecW(execDir.data());

    LogMessage(hInstall, std::wstring(L"ElverWixShellExec: execute=") + target);
    LogMessage(hInstall, std::wstring(L"ElverWixShellExec: directory=") + execDir.data());
    LogMessage(hInstall, std::wstring(L"ElverWixShellExec: param=") + param);

    ShellExecuteW(NULL, L"open", target.c_str(), param.c_str(), execDir.data(), SW_SHOWNORMAL);

    return ERROR_SUCCESS;
}

extern "C" UINT __stdcall ElverFindRelatedProducts(MSIHANDLE hInstall)
{
    LogMessage(hInstall, L"ElverFindRelatedProducts: Initialized.");

    std::wstring originalAllUsers;
    GetMsiProperty(hInstall, L"ALLUSERS", originalAllUsers);

    if (MsiSetPropertyW(hInstall, L"ALLUSERS", L"") != ERROR_SUCCESS)
    {
        LogMessage(hInstall, L"ElverFindRelatedProducts: Failed to clear ALLUSERS.");
        return ERROR_INSTALL_FAILURE;
    }

    MsiDoActionW(hInstall, L"FindRelatedProducts");

    bool detectedPerUser = IsMsiPropertySet(hInstall, L"WIX_UPGRADE_DETECTED");
    LogMessage(hInstall, std::wstring(L"ElverFindRelatedProducts: perUser=") + (detectedPerUser ? L"1" : L"0"));

    UINT result = ERROR_SUCCESS;
    if (detectedPerUser)
    {
        if (MsiSetPropertyW(hInstall, L"ElverWixUpgradeDetected", L"perUser") != ERROR_SUCCESS)
        {
            LogMessage(hInstall, L"ElverFindRelatedProducts: Failed to set ElverWixUpgradeDetected=perUser.");
            result = ERROR_INSTALL_FAILURE;
        }
    }
    else
    {
        if (MsiSetPropertyW(hInstall, L"ALLUSERS", L"1") != ERROR_SUCCESS)
        {
            LogMessage(hInstall, L"ElverFindRelatedProducts: Failed to set ALLUSERS=1.");
            result = ERROR_INSTALL_FAILURE;
        }
        else
        {
            MsiDoActionW(hInstall, L"FindRelatedProducts");

            bool detectedPerMachine = IsMsiPropertySet(hInstall, L"WIX_UPGRADE_DETECTED");
            LogMessage(hInstall, std::wstring(L"ElverFindRelatedProducts: perMachine=") + (detectedPerMachine ? L"1" : L"0"));
            if (detectedPerMachine)
            {
                if (MsiSetPropertyW(hInstall, L"ElverWixUpgradeDetected", L"perMachine") != ERROR_SUCCESS)
                {
                    LogMessage(hInstall, L"ElverFindRelatedProducts: Failed to set ElverWixUpgradeDetected=perMachine.");
                    result = ERROR_INSTALL_FAILURE;
                }
            }
        }
    }

    MsiSetPropertyW(hInstall, L"ALLUSERS", originalAllUsers.c_str());

    return result;
}

extern "C" UINT __stdcall ElverWixRemoveUserStartup(MSIHANDLE hInstall)
{
    LogMessage(hInstall, L"ElverWixRemoveUserStartup: Initialized.");

    LSTATUS status = RegDeleteKeyValueW(
        HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
        L"EvMUTE");
    if (status == ERROR_SUCCESS)
    {
        LogMessage(hInstall, L"ElverWixRemoveUserStartup: Removed HKCU Run entry.");
    }
    else if (status == ERROR_FILE_NOT_FOUND)
    {
        LogMessage(hInstall, L"ElverWixRemoveUserStartup: HKCU Run entry not found.");
    }
    else
    {
        LogMessage(hInstall, L"ElverWixRemoveUserStartup: Failed to remove HKCU Run entry: " + std::to_wstring(status));
    }

    return ERROR_SUCCESS;
}

extern "C" UINT __stdcall ElverWixRemoveUserSettings(MSIHANDLE hInstall)
{
    LogMessage(hInstall, L"ElverWixRemoveUserSettings: Initialized.");

    LSTATUS status = RegDeleteTreeW(HKEY_CURRENT_USER, L"SOFTWARE\\UnagiWORKS\\EvMUTE");
    if (status == ERROR_SUCCESS)
    {
        LogMessage(hInstall, L"ElverWixRemoveUserSettings: Removed HKCU\\SOFTWARE\\UnagiWORKS\\EvMUTE.");
    }
    else if (status == ERROR_FILE_NOT_FOUND)
    {
        LogMessage(hInstall, L"ElverWixRemoveUserSettings: HKCU\\SOFTWARE\\UnagiWORKS\\EvMUTE not found.");
    }
    else
    {
        LogMessage(hInstall, L"ElverWixRemoveUserSettings: Failed to remove HKCU\\SOFTWARE\\UnagiWORKS\\EvMUTE: " + std::to_wstring(status));
    }

    HKEY hParent = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"SOFTWARE\\UnagiWORKS", 0, KEY_READ, &hParent) == ERROR_SUCCESS)
    {
        DWORD subKeys = 0;
        DWORD values = 0;
        LSTATUS queryStatus = RegQueryInfoKeyW(
            hParent, nullptr, nullptr, nullptr,
            &subKeys, nullptr, nullptr, &values,
            nullptr, nullptr, nullptr, nullptr);
        RegCloseKey(hParent);

        if (queryStatus == ERROR_SUCCESS && subKeys == 0 && values == 0)
        {
            LSTATUS delParent = RegDeleteKeyW(HKEY_CURRENT_USER, L"SOFTWARE\\UnagiWORKS");
            if (delParent == ERROR_SUCCESS)
            {
                LogMessage(hInstall, L"ElverWixRemoveUserSettings: Removed empty HKCU\\SOFTWARE\\UnagiWORKS.");
            }
        }
    }

    return ERROR_SUCCESS;
}

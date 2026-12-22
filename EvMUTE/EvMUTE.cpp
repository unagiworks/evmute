#include "stdafx.h"
#include <windows.h>
#include <strsafe.h>
#include <cassert>
#include <vector>
#include <algorithm>
#include <WinReg/WinReg.hpp>
#include "EvMUTE.h"
#include "VolumeController.h"
#include "version.h"

#define SETTINGS_STR(var) L#var

EvMUTE::EvMUTE() : settings{}
{
    settings[SETTINGS::STARTUP_DISABLE] = true;     //レジストリ未登録の初回時はスタートアップ無効扱い

    settings[SETTINGS::PLUGMUTE] = false;
    settings[SETTINGS::SUSPENDMUTE] = true;
    settings[SETTINGS::SIGNOFFMUTE] = true;
    settings[SETTINGS::PLAYTESTSOUND] = true;

    SettingsLoad();
}

EvMUTE::~EvMUTE()
{
}

bool EvMUTE::SetSetting(const SETTINGS set, bool value)
{
    assert(set < SETTINGS::SETTINGS_MAX);
    settings[set] = value;
    return SettingsSave();
}

bool EvMUTE::GetSetting(const SETTINGS set) const
{
    assert(set < SETTINGS::SETTINGS_MAX);
    return settings[set];
}

long EvMUTE::GetSettingAll() const
{
    long result = 0;
    long s = 1;
    for (int i = 0; i < SETTINGS::SETTINGS_MAX; i++, s <<= 1) {
        if (GetSetting(static_cast<SETTINGS>(i))) {
            result += s;
        }
    }
    return result;
}


void EvMUTE::DoSuspend(const SETTINGS reason)
{
    if (GetSetting(reason)) {
        ToMute();
    }
}

bool EvMUTE::DoResume(const SETTINGS reason)
{
    // 該当機能の自動ミュートが有効かつ復帰時にミュート状態ならバルーン表示
    if (!GetSetting(reason)) return false;
    if (volumeController.IsMuted()) return true;
    return false;
}

void EvMUTE::DoUnmute()
{
    ToUnmute();
}

void EvMUTE::ToMute()
{
    volumeController.SetMute(true);
}

void EvMUTE::ToUnmute()
{
    if (volumeController.IsMuted()) {
        volumeController.SetMute(false);
        if (GetSetting(EvMUTE::SETTINGS::PLAYTESTSOUND)) {
            PlayTestSound();
        }
    }
}

void EvMUTE::PlayTestSound()
{
    Sleep(300);
    MessageBeep(MB_ICONASTERISK);
}

bool EvMUTE::SettingsSave()
{
    const std::wstring evmuteSubKey = L"SOFTWARE\\UnagiWORKS\\EvMUTE\\";
    wchar_t buf[10];
    StringCbPrintfW(buf, sizeof(buf), L"%02d.%02d", VERSION);
    try {
        winreg::RegKey key{ HKEY_CURRENT_USER, evmuteSubKey + buf };
        key.SetDwordValue(SETTINGS_STR(STARTUP_DISABLE), settings[SETTINGS::STARTUP_DISABLE]);
        key.SetDwordValue(SETTINGS_STR(PLUGMUTE), settings[SETTINGS::PLUGMUTE]);
        key.SetDwordValue(SETTINGS_STR(SUSPENDMUTE), settings[SETTINGS::SUSPENDMUTE]);
        key.SetDwordValue(SETTINGS_STR(SIGNOFFMUTE), settings[SETTINGS::SIGNOFFMUTE]);
        key.SetDwordValue(SETTINGS_STR(PLAYTESTSOUND), settings[SETTINGS::PLAYTESTSOUND]);
        SPDLOG_INFO(L"SettingsSave:{} version:{}", evmuteSubKey, buf);
    }
    catch (const winreg::RegException& e)
    {
        UNREFERENCED_PARAMETER(e);
        SPDLOG_ERROR("WinReg exeption: {}", e.what());
        return false;
    }
    return true;
}

bool EvMUTE::SettingsLoad()
{
    const std::wstring evmuteSubKey = L"SOFTWARE\\UnagiWORKS\\EvMUTE\\";
    wchar_t buf[10];
    StringCbPrintfW(buf, sizeof(buf), L"%02d.%02d", VERSION);
    const std::wstring ver = buf;
    std::wstring migratever = buf;
    try {
        std::wstring str;
        winreg::RegKey keyroot{ HKEY_CURRENT_USER, evmuteSubKey, KEY_READ };
        std::vector<std::wstring> subKeyNames = keyroot.EnumSubKeys();

        std::sort(subKeyNames.begin(), subKeyNames.end());
        for (const auto& s : subKeyNames)
        {
            SPDLOG_DEBUG(L"subkeylist:{}", s);
            if (s > ver) break;
            migratever = s;
        }
        SPDLOG_DEBUG(L"version:{} migratever:{} ", buf, migratever);

        winreg::RegKey key{ HKEY_CURRENT_USER, evmuteSubKey + migratever, KEY_READ };
        if (auto val = key.TryGetDwordValue(SETTINGS_STR(STARTUP_DISABLE))) {
            settings[SETTINGS::STARTUP_DISABLE] = (val.value() != 0);
        }
        if (auto val = key.TryGetDwordValue(SETTINGS_STR(PLUGMUTE))) {
            settings[SETTINGS::PLUGMUTE] = (val.value() != 0);
        }
        if (auto val = key.TryGetDwordValue(SETTINGS_STR(SUSPENDMUTE))) {
            settings[SETTINGS::SUSPENDMUTE] = (val.value() != 0);
        }
        if (auto val = key.TryGetDwordValue(SETTINGS_STR(SIGNOFFMUTE))) {
            settings[SETTINGS::SIGNOFFMUTE] = (val.value() != 0);
        }
        if (auto val = key.TryGetDwordValue(SETTINGS_STR(PLAYTESTSOUND))) {
            settings[SETTINGS::PLAYTESTSOUND] = (val.value() != 0);
        }

        SPDLOG_INFO(L"SettingsLoad:{} version:{}", evmuteSubKey, migratever);
    }
    catch (const winreg::RegException& e)
    {
        UNREFERENCED_PARAMETER(e);
        SPDLOG_ERROR("WinReg exeption: {}", e.what());
        return false;
    }
    return true;
}

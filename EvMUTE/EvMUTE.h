#pragma once
/*
    EvMUTE モデル層
    設定の保持
        値の設定、取得
        値の永続化（レジストリ）
    ミュートの実行
        音声ミュート
*/
#include "VolumeController.h"

class EvMUTE
{
public:
    EvMUTE();
    ~EvMUTE();

    enum SETTINGS {
        STARTUP_DISABLE,
        PLUGMUTE, SUSPENDMUTE, SIGNOFFMUTE, SCREENLOCKMUTE, DEVICECHANGEMUTE,
        PLAYTESTSOUND,
        SETTINGS_MAX
    };

    bool SetSetting(const SETTINGS set, bool value);
    bool GetSetting(const SETTINGS set) const;
    long GetSettingAll() const;

    void DoSuspend(const SETTINGS reason);
    bool DoResume(const SETTINGS reason);

    // バルーンへのクリック、トレイアイコンクリックでミュートを解除する
    void DoUnmute();

private:
    VolumeController volumeController;

    bool settings[SETTINGS::SETTINGS_MAX];

    void ToMute();
    void ToUnmute();
    void PlayTestSound();
    bool SettingsSave();
    bool SettingsLoad();
};

// EvMUTE.h

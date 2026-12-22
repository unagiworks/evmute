# Overview
Windows デスクトップアプリケーション用の通知領域アイコン(Notification Area Icons)管理クラスです。  
Windows Notification Area にまつわる様々な workaround をここに集めています。

# Supported Versions
* Windows 7 later.
* Target Windows SDK Version 8.1 later.
* Visual Studio 2012 later.

# Specification
## ライブラリ実装
* ヘッダオンリーライブラリ
## 通知アイコン実装
* 疑似的な非表示ウィンドウを追加して、メッセージループを自前処理する
* タスクトレイメニューを表示する（左クリック、右クリック）
* 各種アクションに対するコールバックを Observer パターンで設定する
* バルーンメッセージを表示する
* アイコン追加に関するタイムアウトを正しく処理する
* Explorer Shell が再起動した場合の通知アイコン再構築イベントを正しく処理する
## 実装したいけど未実装
* アイコンイメージをアニメーションする
* ToolTipメッセージを動的に変更する
* リッチフライアウトに対応
* nidをGUIDに対応する
* プロセス常駐にまつわるイベントの代理処理
	- アプリケーション終了時の常駐終了確認
	- OS側からの終了要請イベントに対する処理

# Getting Started
```cpp
#include "NotificationIcons.h"

auto trayicon = new ELVER::NotificationIcons;

trayicon->Attach( mainwindow );	// this -> desltype class MainWindow;

trayicon->CreateIcon( 0, Window(), LoadIcon(hInst, MAKEINTRESOURCE(IDI_AUTOMUTE)), true );
trayicon->CreateIcon( 1, Window(), LoadIcon(hInst, MAKEINTRESOURCE(IDI_AUTOMUTE)), false );
trayicon->CreateIcon( 2, Window(), LoadIcon(hInst, MAKEINTRESOURCE(IDI_AUTOMUTE)), true
						, GetSubMenu(LoadMenu(NULL, MAKEINTRESOURCE(IDR_MENU1)), 1 )
						, GetSubMenu(LoadMenu(NULL, MAKEINTRESOURCE(IDR_MENU1)), 0) );

delete trayicon;
```

```cpp
class MainWindow : public ELVER::NotificationIcons::Observer
{
	void OnNotificationIconClick(TID nid) override {};
	void OnNotificationIconDoubleClick(TID nid) override {};
	void OnNotificationIconRightClick(TID nid) override {};
	void OnNotificationIconMenuSelected(UINT menuid) override {};
	void OnNotificationIconBaloonClick(TID nid) override {};
}
```

# See Also
[Notification Area (Microsoft Docs)](https://docs.microsoft.com/en-us/windows/desktop/uxguide/winenv-notification)
> The notification area has been known historically as the system tray or status area.

# License
Licensed under the MIT License at:  
http://www.opensource.org/licenses/mit-license.php

/***
 * Windows Notification Area Icon Class
 *   Copyright (c) 2018 Takamasa IMAMURA
 * This software is released under the MIT License.
 * https://opensource.org/licenses/mit-license.php
 */
#pragma once
static_assert(NTDDI_VERSION >= NTDDI_WIN7, "SDK Version Error");
#include <windows.h>
#include <vector>

namespace ELVER {

//TODO:クラスの名前空間に隠す
enum class subjectmode { LEFT_CLICKED, LEFT_DOUBLECLICKED, RIGHT_CLICKED, CONTEXTMENU_SELECT, BALOON_CLICKED };
using TID = UINT;

enum class TTNI_TAG { TTNI_INFO, TTNI_ERROR, TTNI_WARNING, TTNI_USER };

class NotificationIcons
{
public:
	class Observer
	{
	public:
		Observer() {}
		virtual ~Observer() {}
		virtual bool OnNotificationIconClick(TID nid) { return false; };
		virtual bool OnNotificationIconDoubleClick(TID nid) { return false; };
		virtual bool OnNotificationIconRightClick(TID nid) { return false; };
		virtual bool OnNotificationIconMenuSelected(UINT menuid) { return false; };
		virtual bool OnNotificationIconBaloonClick(TID nid) { return false; };
	};

	NotificationIcons();
	virtual ~NotificationIcons();

	void Attach(Observer* const observer);
	void Detach(Observer* const observer);
	BOOL CreateIcon(TID tid, HWND hWnd, PCWSTR tooltipTitle = nullptr, HICON hIcon = nullptr, bool bSupportDoubleClick = false, HMENU hMenuRight = nullptr, HMENU hMenuLeft = nullptr);
	BOOL RemoveIcon(TID tid);
	BOOL Destroy();
	BOOL SetToolTipText(TID tid, PCWSTR tooltiptitle);
#if 0
	BOOL SetIcon(HICON);
	BOOL SetAnimationIcons();
	void ShowIcon();
	void HideIcon();
	void AnimateIcon(int speed);
#endif
	BOOL ShowBalloon(TID tid, TTNI_TAG, LPCTSTR message, LPCTSTR titile = nullptr, HICON baloonicon = nullptr, BOOL respectquiettime = false);
	static LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

	// non-copyable
	NotificationIcons(const NotificationIcons&) = delete;
	NotificationIcons& operator=(const NotificationIcons&) = delete;
private:
	struct Impl;
	Impl* pimpl;
};

} // namespace ELVER

#include "details/NotificationIcons_impl.h"

/***
 * Windows Notification Area Icon Class
 *   Copyright (c) 2018 Takamasa IMAMURA
 * This software is released under the MIT License.
 * https://opensource.org/licenses/mit-license.php
 */
#pragma once
//TODO:GUID対応
//TODO:アイコンリソースについてHighDPI対応(LoadIconMetric)
//#include "stdafx.h"
#include <windows.h>
#include <shellapi.h>
#include <commctrl.h>
#include <strsafe.h>
#include <vector>
#include <set>
//#include <array>
#include "NotificationIcons.h"

namespace ELVER {

static const UINT WMAPP_NOTIFYCALLBACK = WM_APP + 1;
static const int DOUBLECLICKTIMER_ID = 0x1;
static const int TASKTRAYICON_MAX = 10;
static const int RETRY_COUNT_MAX = 10;
static const int RETRY_WAIT_TIME_MS = 1000;

const wchar_t szWindowClass[] = L"NotificationIconBehindWindow";

struct TrayIconInfo
{
	bool activate = false;
	GUID iconGuid;
	bool supportDoubleClick = false;
	HICON trayIcon = nullptr;
	HMENU leftMenu = nullptr;
	HMENU rightMenu = nullptr;
	// std::vector<HICON> animatedIcons;
	NOTIFYICONDATA nid;
};

struct NotificationIcons::Impl
{
	HINSTANCE hInstance = 0;
	HWND hParentWnd = 0;
	HWND hTTNI_WHnd = 0;
	NotificationIcons* pub = 0;
	bool doubleClickTimedout = true;
	POINT clickPoint = {};
	TID clickNid = 0;
	UINT s_uTaskbarRestart = 0;
	TrayIconInfo trayIconInfos[TASKTRAYICON_MAX] = {};
	//	std::array<TrayIconInfo, TASKTRAYICON_MAX> trayIconInfos = {};
	std::set<Observer*> m_observers;

	Impl(NotificationIcons* thisptr) : pub(thisptr) {
		hInstance = GetModuleHandle(nullptr);
	}

	// Icon IDs index trayIconInfos, and WMAPP_NOTIFYCALLBACK can be posted by any process on the desktop.
	static bool IsValidTid(TID tid) noexcept
	{
		return tid < TASKTRAYICON_MAX;
	}

	// NOTIFYICON_VERSION_4 passes signed screen coordinates in wParam (GET_X_LPARAM / GET_Y_LPARAM).
	// <windowsx.h> is not included because its macros conflict with ATL/WTL.
	static POINT PointFromNotifyWParam(WPARAM wParam) noexcept
	{
		return { static_cast<short>(LOWORD(wParam)), static_cast<short>(HIWORD(wParam)) };
	}

	void RegisterWindowClass(PCWSTR pszClassName, PCWSTR pszMenuName, WNDPROC lpfnWndProc)
	{
		WNDCLASSEX wcex = { sizeof(wcex) };
		wcex.style = CS_HREDRAW | CS_VREDRAW;
		wcex.lpfnWndProc = lpfnWndProc;
		wcex.hInstance = hInstance;
		wcex.hIcon = 0; // LoadIcon(g_hInst, MAKEINTRESOURCE(IDI_NOTIFICATIONICON));
		wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
		wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
		wcex.lpszMenuName = pszMenuName;
		wcex.lpszClassName = pszClassName;
		RegisterClassEx(&wcex);
	}

	void Init(HWND hWnd, bool bSupportDoubleClick)
	{
		hParentWnd = hWnd;
		//SupportDoubleClick = bSupportDoubleClick;
		if (!hTTNI_WHnd) {
			RegisterWindowClass(szWindowClass, 0, WndProc);
			hTTNI_WHnd = CreateWindow(szWindowClass, L"TTNI", WS_OVERLAPPEDWINDOW,
				CW_USEDEFAULT, 0, 250, 200, NULL, NULL, hInstance, static_cast<LPVOID>(pub));
		}

	}

	void notify(TID nid, subjectmode act, UINT menuid = 0)
	{
		for (auto& it : m_observers) {
			switch (act) {
			case subjectmode::LEFT_CLICKED:
				it->OnNotificationIconClick(nid);
				break;
			case subjectmode::LEFT_DOUBLECLICKED:
				it->OnNotificationIconDoubleClick(nid);
				break;
			case subjectmode::RIGHT_CLICKED:
				it->OnNotificationIconRightClick(nid);
				break;
			case subjectmode::CONTEXTMENU_SELECT:
				if (!it->OnNotificationIconMenuSelected(menuid)) {
					SendMessage(hParentWnd, WM_COMMAND, menuid, 0);
				}
				break;
			case subjectmode::BALOON_CLICKED:
				it->OnNotificationIconBaloonClick(nid);
				break;
			}
		}
	}

	void InvokeLeftClick(TID nid)
	{
		const HMENU hLeftMenu = trayIconInfos[nid].leftMenu;
		if (hLeftMenu) {
			SetForegroundWindow(hTTNI_WHnd);	//majinai
			TrackPopupMenuEx(hLeftMenu, TPM_LEFTALIGN | TPM_LEFTBUTTON | TPM_VERTICAL,
				clickPoint.x, clickPoint.y, hTTNI_WHnd, 0);
		}
		else {
			notify(nid, subjectmode::LEFT_CLICKED);
		}
	}

	void InvokeLeftDoubleClick(TID nid)
	{
		notify(nid, subjectmode::LEFT_DOUBLECLICKED);
	}

	void InvokeRightClick(TID nid)
	{
		const HMENU hRightMenu = trayIconInfos[nid].rightMenu;
		if (hRightMenu) {
			SetForegroundWindow(hTTNI_WHnd);	//majinai
			TrackPopupMenuEx(hRightMenu, TPM_LEFTALIGN | TPM_LEFTBUTTON | TPM_VERTICAL,
				clickPoint.x, clickPoint.y, hTTNI_WHnd, 0);
		}
		else {
			notify(nid, subjectmode::RIGHT_CLICKED);
		}
	}

	void menuselect(UINT menuid)
	{
		notify(0, subjectmode::CONTEXTMENU_SELECT, menuid);
	}

	void InvokeBaloonClick(TID nid)
	{
		notify(nid, subjectmode::BALOON_CLICKED);
	}

	BOOL AddTaskTrayIcon(TrayIconInfo& perIconInfo) {	
		Shell_NotifyIcon(NIM_DELETE, &perIconInfo.nid);		//majinai
		// Windows StartUp add icon timed-out and retry.
		if (!Shell_NotifyIcon(NIM_ADD, &perIconInfo.nid)) {	// ERROR_TIMEOUT
			int retrycount = 0;
			while (!Shell_NotifyIcon(NIM_MODIFY, &perIconInfo.nid)) {
				Sleep(RETRY_WAIT_TIME_MS);
				if (Shell_NotifyIcon(NIM_ADD, &perIconInfo.nid)) break;
				if (++retrycount > RETRY_COUNT_MAX) return FALSE;
			}
		}
		// NOTIFYICON_VERSION_4 is prefered
		perIconInfo.nid.uVersion = NOTIFYICON_VERSION_4;
		return Shell_NotifyIcon(NIM_SETVERSION, &perIconInfo.nid);
	}

	BOOL RestoreToolTip(TID tid)
	{
		// After the balloon is dismissed, restore the tooltip.
		NOTIFYICONDATA nid = { sizeof(nid) };
		nid.uFlags = NIF_SHOWTIP;
		nid.hWnd = hTTNI_WHnd;
		nid.uID = tid;
		return Shell_NotifyIcon(NIM_MODIFY, &nid);
	}

};

inline NotificationIcons::NotificationIcons()
	: pimpl(new NotificationIcons::Impl(this))
{
}


inline NotificationIcons::~NotificationIcons()
{
	Destroy();
	delete pimpl;
}

inline void NotificationIcons::Attach(Observer* const observer)
{
	pimpl->m_observers.emplace(observer);
}

inline void NotificationIcons::Detach(Observer* const observer)
{
	pimpl->m_observers.erase(observer);
	if (pimpl->m_observers.empty()) {
		Destroy();
	}
}

inline BOOL NotificationIcons::CreateIcon(TID tid, HWND hWnd, PCWSTR tooltipTitle, HICON hIcon, bool bSupportDoubleClick, HMENU hMenuRight, HMENU hMenuLeft)
{
	if (!Impl::IsValidTid(tid)) return FALSE;
	TrayIconInfo& perIconInfo = pimpl->trayIconInfos[tid];
	pimpl->Init(hWnd, bSupportDoubleClick);
	perIconInfo.supportDoubleClick = bSupportDoubleClick;
	perIconInfo.rightMenu = hMenuRight;
	perIconInfo.leftMenu = hMenuLeft;

	perIconInfo.nid.cbSize = sizeof(NOTIFYICONDATA);
	perIconInfo.nid.hWnd = pimpl->hTTNI_WHnd;
	// add the icon, setting the icon, tooltip, and callback message.
	// the icon will be identified with the GUID
//	nid.uFlags = NIF_ICON | NIF_TIP | NIF_MESSAGE | NIF_SHOWTIP | NIF_GUID | NIF_REALTIME;
	perIconInfo.nid.uFlags = NIF_ICON | NIF_TIP | NIF_MESSAGE | NIF_SHOWTIP ;

		perIconInfo.nid.uID = tid;
	perIconInfo.nid.uCallbackMessage = WMAPP_NOTIFYCALLBACK;

	perIconInfo.nid.hIcon = hIcon ? hIcon : reinterpret_cast<HICON>(GetClassLongPtr(pimpl->hParentWnd, GCLP_HICON/*GCLP_HICONSM*/));

//	LoadIconMetric(pimpl->hInstance, IDI_SHIELD, LIM_SMALL, &(nid.hIcon));
	StringCchCopy(perIconInfo.nid.szTip, ARRAYSIZE(perIconInfo.nid.szTip), tooltipTitle);

	if (pimpl->AddTaskTrayIcon(perIconInfo)) {
		perIconInfo.activate = true;
		pimpl->s_uTaskbarRestart = RegisterWindowMessage(TEXT("TaskbarCreated"));
		return TRUE;
	}
	return FALSE;
}

inline BOOL NotificationIcons::RemoveIcon(TID tid)
{
	if (!Impl::IsValidTid(tid)) return FALSE;
	TrayIconInfo& perIconInfo = pimpl->trayIconInfos[tid];
	perIconInfo.activate = false;
	return Shell_NotifyIcon(NIM_DELETE, &perIconInfo.nid);
}

inline BOOL NotificationIcons::Destroy()
{
	for (auto& perIconInfo : pimpl->trayIconInfos) {
		if (perIconInfo.activate) {
			RemoveIcon(perIconInfo.nid.uID);
		}
	}
	if (pimpl->hTTNI_WHnd) {
		DestroyWindow(pimpl->hTTNI_WHnd);
		pimpl->hTTNI_WHnd = nullptr;
	}
	return true;
}

inline BOOL NotificationIcons::ShowBalloon(TID tid, TTNI_TAG baloontype, LPCTSTR message, LPCTSTR titile, HICON baloonicon, BOOL respectquiettime)
{
	NOTIFYICONDATA nid = { sizeof(nid) };
	nid.uFlags = NIF_INFO;
	switch (baloontype) {
	case TTNI_TAG::TTNI_INFO:
		nid.dwInfoFlags = NIIF_INFO;
		break;
	case TTNI_TAG::TTNI_WARNING:
		nid.dwInfoFlags = NIIF_WARNING;
		break;
	case TTNI_TAG::TTNI_ERROR:
		nid.dwInfoFlags = NIIF_ERROR;
		break;
	case TTNI_TAG::TTNI_USER:
		nid.dwInfoFlags = NIIF_USER | NIIF_LARGE_ICON;
		nid.hBalloonIcon = baloonicon ? baloonicon : reinterpret_cast<HICON>(GetClassLongPtr(pimpl->hParentWnd, GCLP_HICON/*GCLP_HICONSM*/));
		break;
	}
	if (respectquiettime) {
		nid.dwInfoFlags = nid.dwInfoFlags | NIIF_RESPECT_QUIET_TIME;
	}
	nid.hWnd = pimpl->hTTNI_WHnd;
	nid.uID = tid;
	if(titile)  StringCchCopy(nid.szInfoTitle, ARRAYSIZE(nid.szInfoTitle), titile);
	if(message) StringCchCopy(nid.szInfo, ARRAYSIZE(nid.szInfo), message);
	return Shell_NotifyIcon(NIM_MODIFY, &nid);
}

inline BOOL NotificationIcons::SetToolTipText(TID tid, PCWSTR tooltiptitle)
{
	NOTIFYICONDATA nid = { sizeof(nid) };
	nid.uFlags = NIF_TIP | NIF_SHOWTIP;
	nid.hWnd = pimpl->hTTNI_WHnd;
	nid.uID = tid;
	StringCchCopy(nid.szTip, ARRAYSIZE(nid.szTip), tooltiptitle);
	return Shell_NotifyIcon(NIM_MODIFY, &nid);
}

inline LRESULT CALLBACK NotificationIcons::WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	const NotificationIcons* const lp = reinterpret_cast<NotificationIcons*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));

	TID nid;
	switch (message)
	{
	case WM_CREATE:
	{
			const CREATESTRUCT* const pCreate = reinterpret_cast<CREATESTRUCT*>(lParam);
			SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pCreate->lpCreateParams));
	}
	break;
	case WM_COMMAND:
	{
		if (lp) {
			lp->pimpl->menuselect(LOWORD(wParam));
		}
	}
	break;
	case WM_TIMER:
		if (wParam == DOUBLECLICKTIMER_ID)
		{
			KillTimer(hwnd, 1);
			if (lp) if (! lp->pimpl->doubleClickTimedout) {
				lp->pimpl->doubleClickTimedout = true;
				lp->pimpl->InvokeLeftClick(lp->pimpl->clickNid);
			}
		}
		break;
	case WM_MOUSEWHEEL:
		OutputDebugString(L"WM_MOUSEWHEEL\n");
		break;
	case WMAPP_NOTIFYCALLBACK:
	{
		nid = HIWORD(lParam);
		if (! lp || ! Impl::IsValidTid(nid)) break;
		const TrayIconInfo& periconInfo = lp->pimpl->trayIconInfos[nid];
		switch (LOWORD(lParam))
		{
//		case NIN_SELECT:
		case WM_LBUTTONDOWN:
			SetForegroundWindow(hwnd);	//majinai
			lp->pimpl->clickNid = nid;
			lp->pimpl->clickPoint = Impl::PointFromNotifyWParam(wParam);
			if (periconInfo.supportDoubleClick) {
				lp->pimpl->doubleClickTimedout = false;
				SetTimer(hwnd, DOUBLECLICKTIMER_ID, GetDoubleClickTime(), NULL);
			}
			else {
				lp->pimpl->doubleClickTimedout = true;
				lp->pimpl->InvokeLeftClick(nid);
			}
			break;
		case WM_LBUTTONDBLCLK:
			if (! lp->pimpl->doubleClickTimedout) {
				lp->pimpl->doubleClickTimedout = true;
				lp->pimpl->InvokeLeftDoubleClick(nid);
			}
			break;
		case NIN_BALLOONTIMEOUT:
			if (lp) lp->pimpl->RestoreToolTip(nid);
			break;
		case NIN_BALLOONHIDE:
			break;
		case NIN_BALLOONUSERCLICK:
			if (lp) {
				lp->pimpl->RestoreToolTip(nid);
				lp->pimpl->InvokeBaloonClick(nid);
			}
			break;
		case WM_CONTEXTMENU:
			lp->pimpl->clickPoint = Impl::PointFromNotifyWParam(wParam);
			lp->pimpl->doubleClickTimedout = true;
			lp->pimpl->InvokeRightClick(nid);
			break;
		default:
			break;
		}
		break;
	}
	case WM_DESTROY:
		break;
	default:
		if (message != 0 && lp && message == lp->pimpl->s_uTaskbarRestart) {
			for (auto& perIconInfo : lp->pimpl->trayIconInfos) {
				if (perIconInfo.activate) {
					lp->pimpl->AddTaskTrayIcon(perIconInfo);
				}
			}
			break;
		}
		return DefWindowProc(hwnd, message, wParam, lParam);
	}
	return 0;
}

} // namespace ELVER

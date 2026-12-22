// stdafx.h : include file for standard system include files,
//  or project specific include files that are used frequently, but
//  are changed infrequently
//

#pragma once

// Change these values to use different versions
#define WINVER          0x0A00
#define _WIN32_WINNT    0x0A00
#define _WIN32_IE       0x0700
#define _RICHEDIT_VER   0x0500

#define _ATL_NO_OPENGL
#define _ATL_NO_AUTOMATIC_NAMESPACE
#define _WTL_NO_AUTOMATIC_NAMESPACE

#define _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING   //for spdlog

#include <Windows.h>
#include <atlbase.h>
#include <atlapp.h>

extern WTL::CAppModule _Module;

#include <atlwin.h>

#include <atlimage.h>
#include <atlframe.h>
//#include <atlmisc.h>   //WTL::CString
#include <atlctrls.h>
#include <atldlgs.h>
#include <atlctrls.h>
#include <atlctrlx.h>  // CHyperLinkを使用するため

#if defined _M_IX86
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='x86' publicKeyToken='6595b64144ccf1df' language='*'\"")
#elif defined _M_IA64
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='ia64' publicKeyToken='6595b64144ccf1df' language='*'\"")
#elif defined _M_X64
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='amd64' publicKeyToken='6595b64144ccf1df' language='*'\"")
#else
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#endif

/***
 winrtcpp
 */
#ifdef _UWP
#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.System.h>
#include <winrt/Windows.ApplicationModel.h>
#pragma comment(lib, "windowsapp")
#endif

/***
 NotificationIcons
 */
#include <NotificationIcons.h>

 /***
  spdlog
  */
  // spdlogのWideStringサポートを有効にする
#define SPDLOG_WCHAR_TO_UTF8_SUPPORT
#define SPDLOG_WCHAR_FILENAMES

// spdlogをDEBUGモード時のみ有効にする（Releaseではプログラムフットプリントサイズの増加無し）
#ifdef _DEBUG
#define ENABLE_LOGWINDOW
#endif

#ifdef ENABLE_LOGWINDOW
#define SPDLOG_ACTIVE_LEVEL SPDLOG_LEVEL_TRACE
#else
#define SPDLOG_ACTIVE_LEVEL SPDLOG_LEVEL_OFF
#endif

#undef min
#undef max
#include <spdlog/spdlog.h>

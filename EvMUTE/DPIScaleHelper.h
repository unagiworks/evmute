#pragma once
#include <windows.h>

namespace ELVER {

class DPIScale {
    static const int BaseDPI = 96;
    int iDpi = BaseDPI;
public:

    DPIScale() {
    }

    inline int InitDPI(HWND hwnd = NULL) {
        iDpi = GetDPI(hwnd);
        return iDpi;
    }

    inline int DPI(int p) const
    {
        return MulDiv(p, iDpi, BaseDPI);
    }

    inline int DPI96(int p) const
    {
        return MulDiv((p), BaseDPI, iDpi);
    }

    bool EnableNonClientDpiScaling(HWND hwnd) const
    {
        if (GetOSVer() >= 100) {
            typedef BOOL(WINAPI*fnTypeEnableNCScaling)(HWND);
            const HMODULE hModule = GetModuleHandle(TEXT("user32.dll"));
            if (hModule)
            {
                const fnTypeEnableNCScaling fnEnableNCScaling = (fnTypeEnableNCScaling)GetProcAddress(hModule, "EnableNonClientDpiScaling");
                if (fnEnableNCScaling)
                {
                    fnEnableNCScaling(hwnd);
                }
            }
        }
        return true;
    }

    int GetOSVer() const
    {
        int ver = 0;
        if (IsWindows8Point1OrGreater())
        {
            /*
            PROCESS_DPI_AWARENESS m_Awareness;
            HANDLE hProcess;
            hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, GetCurrentProcessId());
            GetProcessDpiAwareness(hProcess, &m_Awareness);
            */
            ver = 81;
        }
        /*
        if (IsWindows10OrGreater())
        {
            ver = 100;
        }
        */
        return ver;
    }

    int GetDPI(HWND hwnd) const
    {
        if (hwnd != NULL)
        {
            typedef UINT(WINAPI* fnTypeGetDpiForWindow)(HWND);
            const HMODULE hModule = GetModuleHandle(TEXT("user32.dll"));
            if (hModule)
            {
                const fnTypeGetDpiForWindow fnGetDpiForWindow =
                    reinterpret_cast<fnTypeGetDpiForWindow>(GetProcAddress(hModule, "GetDpiForWindow"));
                if (fnGetDpiForWindow)
                {
                    const UINT dpi = fnGetDpiForWindow(hwnd);
                    if (dpi > 0)
                    {
                        return static_cast<int>(dpi);
                    }
                }
            }
        }
        return GetDPI();
    }

    int GetDPI(int x, int y) const
    {
        int dpix = BaseDPI, dpiy = BaseDPI;
        /*
        if (GetOSVer() >= 81)
        {
            //Windows 8.1
            HRESULT  hr = E_FAIL;
            HMONITOR hMonitor;
            POINT pt = { x,y };
            hMonitor = MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST);
            hr = GetDpiForMonitor(hMonitor, MDT_EFFECTIVE_DPI, &dpix, &dpiy);
        }
        else */
        //Windows 10
    //	iDpi = GetDpiForWindow(hwnd);
    //	GetDpiForMonitor
        //Windows 7

        return GetDPI();
    }
    int GetDPI() const
    {
        int dpix = BaseDPI, dpiy = BaseDPI;
        HDC hdc = GetDC(NULL);
        if (hdc)
        {
            dpix = GetDeviceCaps(hdc, LOGPIXELSX);
            dpiy = GetDeviceCaps(hdc, LOGPIXELSY);
            ReleaseDC(NULL, hdc);
        }
        return dpix;
    }
};

} //namespace ELVER


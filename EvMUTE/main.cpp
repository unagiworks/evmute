// EvMUTE.cpp : main source file for EvMUTE.exe
//

#include "resource.h"
#include "MainFrm.h"
#include "version.h"
#include <spdlog/sinks/basic_file_sink.h>

WTL::CAppModule _Module;

bool MakeConsole()
{
#ifdef ENABLE_LOGWINDOW
    // コンソールを作成する
    AllocConsole();
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCtrlHandler([](DWORD dwCtrlType) -> BOOL {
        if (dwCtrlType == CTRL_C_EVENT) {
            FreeConsole();
            return TRUE;
        }
        return FALSE;
    }, TRUE);
    HMENU hmenu = GetSystemMenu(GetConsoleWindow(), FALSE);
    RemoveMenu(hmenu, SC_CLOSE, MF_BYCOMMAND);
#endif
    return true;
}


int WINAPI _tWinMain(HINSTANCE hInstance, HINSTANCE /*hPrevInstance*/, LPTSTR /*lpstrCmdLine*/, int nCmdShow)
{
    SetDllDirectory(L"");   // DLL Preloading Vulnerabilities Prevent. 

    HRESULT hRes = S_OK;
#ifdef _UWP
    winrt::init_apartment(winrt::apartment_type::single_threaded);
#else
    hRes = ::CoInitialize(NULL);
    ATLASSERT(SUCCEEDED(hRes));
#endif
    WTL::AtlInitCommonControls(ICC_LINK_CLASS);	// add flags to support other controls

    hRes = _Module.Init(NULL, hInstance);
    ATLASSERT(SUCCEEDED(hRes));

    WTL::CMessageLoop theLoop;
    _Module.AddMessageLoop(&theLoop);

    MakeConsole();

#ifdef ENABLE_LOGWINDOW
    wchar_t appdirectory[MAX_PATH] = {};
    DWORD expandedLen = ExpandEnvironmentStrings(L"%APPDATA%\\UnagiWORKS\\EvMUTE", appdirectory, _countof(appdirectory));
    if (expandedLen > 0 && expandedLen < _countof(appdirectory))
    {
        int result = SHCreateDirectory(NULL, appdirectory);
        if (result == ERROR_SUCCESS || result == ERROR_ALREADY_EXISTS || result == ERROR_FILE_EXISTS)
        {
            wchar_t logfilepath[MAX_PATH] = {};
            if (PathCombine(logfilepath, appdirectory, L"evmute.log") != NULL)
            {
                std::vector<spdlog::sink_ptr> sinks;
                sinks.push_back(std::make_shared<spdlog::sinks::wincolor_stdout_sink_mt>());
                sinks.push_back(std::make_shared<spdlog::sinks::basic_file_sink_mt>(logfilepath));
                spdlog::set_default_logger(std::make_shared<spdlog::logger>("multisink", sinks.begin(), sinks.end()));
            }
        }
    }

    SPDLOG_INFO(L"Starting EvMUTE Program ================================");
    SPDLOG_INFO(L"Execute Path : {}", GetCommandLine());
    SPDLOG_INFO("Version : {}", VERSION_STR);
    SPDLOG_INFO("Tag : {}", BUILD_VERSION);
    SPDLOG_INFO("Build Date : {}", BUILD_DATE);
    SPDLOG_INFO("Repository : {}", BUILD_REPO);
#endif

    int nRet = FALSE;
    {
        CMainFrame wnd;
        if (wnd.Init()) {
            wnd.Create(NULL, ATL::CWindow::rcDefault,
                L"EvMUTE BehindWindow", WS_OVERLAPPEDWINDOW);
            //wnd.ShowWindow(SW_SHOW);
            nRet = theLoop.Run();
        }
    }

#ifdef ENABLE_LOGWINDOW
    FreeConsole();
    if (auto logger = spdlog::get("multisink")) {
        logger->flush();
    }
#endif
    SPDLOG_DEBUG("TERMINATE WinMain");

    _Module.RemoveMessageLoop();
    _Module.Term();

#ifdef _UWP
    winrt::uninit_apartment();
#else
    ::CoUninitialize();
#endif

    return nRet;
}

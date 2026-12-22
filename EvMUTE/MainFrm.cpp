// MainFrm.cpp : implmentation of the CMainFrame class
//
/////////////////////////////////////////////////////////////////////////////

#include "resource.h"

#include "MainFrm.h"
#include "CAboutDlg.h"
#include "PowerSupport.h"
#include "Htmlhelp.h"
#pragma comment( lib, "Htmlhelp.lib" )

BOOL CMainFrame::PreTranslateMessage(MSG* pMsg)
{
    LRESULT ret;
    if(pMsg->message == WM_CLOSE) SPDLOG_DEBUG(L"PreTranslateMessage msg:{}", pMsg->message);
    ret = CFrameWindowImpl<CMainFrame>::PreTranslateMessage(pMsg);
    if (pMsg->message == WM_CLOSE) SPDLOG_DEBUG(L"PreTranslateMessage ret:{}", ret);
    if (!ret) {
        ret = lifeCycleManager.WindowMessageFilter(pMsg->hwnd, pMsg->message, pMsg->wParam, pMsg->lParam);
        if (pMsg->message == WM_CLOSE) SPDLOG_DEBUG(L"lifeCycleManager:PreTranslateMessage ret:{}", ret);
    }
    return !!ret;
}

//BOOL CMainFrame::OnIdle()
//{
//    //	SPDLOG_TRACE("OnIdle");
//    return FALSE;
//}

bool CMainFrame::Init()
{
    if (lifeCycleManager.GetCommandLineArg(L"-run") && evmuteimpl.GetSetting(EvMUTE::SETTINGS::STARTUP_DISABLE)) {
        SPDLOG_INFO(L"Startup Disabled.");
        return false;
    }
    if (lifeCycleManager.SingleProcess()) {
        SPDLOG_INFO(L"Program Started.");
        if (evmuteimpl.GetSetting(EvMUTE::SETTINGS::STARTUP_DISABLE)) {
            evmuteimpl.SetSetting(EvMUTE::SETTINGS::STARTUP_DISABLE, false);
            registerAutoStartup = true;
        }
        lifeCycleManager.AutoStart(LifeCycleManager::STARTUPSTATUS::PERUSER);
        return true;
    }
    SPDLOG_ERROR(L"Program Start Error.");
    return false;
}

LRESULT CMainFrame::OnCreate(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& bHandled)
{
    SPDLOG_TRACE("OnCreate");
    HtmlHelp(NULL, NULL, HH_INITIALIZE, reinterpret_cast<DWORD_PTR>(&htmlHelpCookie));
    hMenuRoot = LoadMenu(NULL, MAKEINTRESOURCE(IDR_TASKTRAYMENU));
    hMenu = (hMenuRoot != NULL) ? GetSubMenu(hMenuRoot, 0) : NULL;
    trayIcon.Attach(this);
    trayIcon.CreateIcon(0, this->m_hWnd, L"EvMUTE", NULL, false, hMenu);
    powerSupport.RegisterStandbyMessage(this->m_hWnd);
    // register object for message filtering and idle updates
    WTL::CMessageLoop* pLoop = _Module.GetMessageLoop();
    ATLASSERT(pLoop != NULL);
    pLoop->AddMessageFilter(this);
//    pLoop->AddIdleHandler(this);

    UpdateMenu();

    SPDLOG_INFO("PROGRAM START");
    if (registerAutoStartup) {
        trayIcon.ShowBalloon(0, ELVER::TTNI_TAG::TTNI_USER, ATL::CString(MAKEINTRESOURCE(IDS_BALOON_STARTUP)), ATL::CString(MAKEINTRESOURCE(IDS_BALOONTITLE_STARTUP)));
    }
    else {
        if (evmuteimpl.DoResume(EvMUTE::SETTINGS::SIGNOFFMUTE)) {
            auto result = trayIcon.ShowBalloon(0, ELVER::TTNI_TAG::TTNI_USER, ATL::CString(MAKEINTRESOURCE(IDS_BALOON_MUTED)), ATL::CString(MAKEINTRESOURCE(IDS_BALOON_SIGNON)));
            SPDLOG_INFO("SIGNOFFMUTE Sound muted. baloon status:{}", result);
        }
    }
    bHandled = FALSE;

    return 0;
}

LRESULT CMainFrame::OnQueryEndSession(UINT, WPARAM wParam, LPARAM lParam, BOOL & bHandled)
{
    SPDLOG_TRACE("OnQueryEndSession:{}", static_cast<uintptr_t>(lParam));
    /*
    ENDSESSION_CLOSEAPP		0x1
    ENDSESSION_CRITICAL		0x40000000
    ENDSESSION_LOGOFF		0x80000000
    */
    if ((lParam & ENDSESSION_CLOSEAPP) != 0) {
        RegisterApplicationRestart(L"--restart", RESTART_NO_CRASH | RESTART_NO_HANG | RESTART_NO_REBOOT);
    }
#ifdef ENABLE_LOGWINDOW
    if (auto logger = spdlog::get("multisink")) {
        logger->flush();
    }
#endif
    bHandled = TRUE;
    return TRUE;
}

LRESULT CMainFrame::OnEndSession(UINT, WPARAM wParam, LPARAM lParam, BOOL & bHandled)
{
    SPDLOG_TRACE("OnEndSession:{}, {}", static_cast<uintptr_t>(wParam), static_cast<uintptr_t>(lParam));
    if (wParam == FALSE) {
        bHandled = TRUE;
        return 0;
    }
    if (GetSystemMetrics(SM_SHUTTINGDOWN)) {    // RestartManager を除く
        evmuteimpl.DoSuspend(EvMUTE::SETTINGS::SIGNOFFMUTE);
        SPDLOG_TRACE("EvMUTE::SETTINGS::SIGNOFFMUTE");
    }
#ifdef ENABLE_LOGWINDOW
    if (auto logger = spdlog::get("multisink")) {
        logger->flush();
    }
#endif
    DestroyWindow();
    bHandled = TRUE;
    return 0;
}

LRESULT CMainFrame::OnClose(UINT, WPARAM wParam, LPARAM lParam, BOOL & bHandled)
{
    SPDLOG_TRACE("OnClose hwnd:{:x} userRequestedExit:{}", reinterpret_cast<uintptr_t>(this->m_hWnd), userRequestedExit);
    if (userRequestedExit) {
        evmuteimpl.SetSetting(EvMUTE::SETTINGS::STARTUP_DISABLE, true);
        lifeCycleManager.RemoveAutoStart();
    }
    bHandled = FALSE;
    return 0;
}

LRESULT CMainFrame::OnDestroy(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& bHandled)
{
    SPDLOG_TRACE("OnDestroy");
    powerSupport.UnregisterStandbyMessage();
    trayIcon.Detach(this);
    if (hMenuRoot != NULL) {
        DestroyMenu(hMenuRoot);
        hMenuRoot = NULL;
        hMenu = NULL;
    }
    // unregister message filtering and idle updates
    WTL::CMessageLoop* pLoop = _Module.GetMessageLoop();
    ATLASSERT(pLoop != NULL);
    pLoop->RemoveMessageFilter(this);
//    pLoop->RemoveIdleHandler(this);
    HtmlHelp(NULL, NULL, HH_CLOSE_ALL, 0);
    HtmlHelp(NULL, NULL, HH_UNINITIALIZE, htmlHelpCookie);

    bHandled = FALSE;
    return 0;
}

LRESULT CMainFrame::OnPowerBroadcast(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL& bHandled)
{
    switch (powerSupport.HandleMessage(uMsg, wParam, lParam))
    {
    case PowerSupport::POWER_RESUME_STATUS::RESUME:
        SPDLOG_INFO("POWER_RESUME_STATUS::RESUME");
        if (evmuteimpl.DoResume(EvMUTE::SETTINGS::SUSPENDMUTE)) {
            trayIcon.ShowBalloon(0, ELVER::TTNI_TAG::TTNI_USER, ATL::CString(MAKEINTRESOURCE(IDS_BALOON_MUTED)), ATL::CString(MAKEINTRESOURCE(IDS_BALOON_SLEEP)));
        }
        bHandled = TRUE;
        return TRUE;
    case PowerSupport::POWER_RESUME_STATUS::SUSPEND:
        SPDLOG_INFO("POWER_RESUME_STATUS::SUSPEND");
        evmuteimpl.DoSuspend(EvMUTE::SETTINGS::SUSPENDMUTE);
        bHandled = TRUE;
        return TRUE;
    }
    bHandled = FALSE;
    return FALSE;
}

LRESULT CMainFrame::OnFileExit(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& bHandled)
{
    if (MessageBox(ATL::CString(MAKEINTRESOURCE(IDS_TERMINATE_CONFIRMATION)), L"EvMUTE", MB_OKCANCEL | MB_ICONQUESTION) == IDOK) {
        userRequestedExit = true;
        PostMessage(WM_CLOSE);
        bHandled = TRUE;
        return 0;
    }
    bHandled = TRUE;
    return 0;
}

LRESULT CMainFrame::OnAboutDialog(WORD, WORD, HWND, BOOL &)
{
    if (activeAboutDialog) {
        SPDLOG_DEBUG("Already About Dialog");
        return FALSE;
    }
    ATL::CString supportinfo;
    DWORD autostartstatus = 0;
#ifdef _UWP
    //auto rt = winrt::Windows::ApplicationModel::StartupTask::GetAsync(winrt::param::hstring(L"evmute_startupTask")).get();
    //winrt::Windows::ApplicationModel::StartupTaskState state = rt.State();
    //autostartstatus = static_cast<DWORD>(state);
    autostartstatus = static_cast<DWORD>(lifeCycleManager.IsAutoStart());
#else
    autostartstatus = static_cast<DWORD>(lifeCycleManager.IsAutoStart());
#endif
    supportinfo.Format(L"settinginfo:%04X autostartmode:%d modernstandby:%d"
        , evmuteimpl.GetSettingAll()
        , autostartstatus
        , powerSupport.IsModernStandby()
    );
    SPDLOG_DEBUG("Do About Dialog");
    CAboutDlg dlgAbout{ supportinfo };
    activeAboutDialog = true;
    dlgAbout.DoModal();
    activeAboutDialog = false;
    return TRUE;
}

LRESULT CMainFrame::OnHelpMenu(WORD, WORD, HWND hwnd, BOOL &)
{
    wchar_t helppath[MAX_PATH] = {};
    wchar_t respath[MAX_PATH] = {};
    wchar_t muipath[MAX_PATH] = {};
    wchar_t cchLocaleName[LOCALE_NAME_MAX_LENGTH] = {};

    DWORD len = GetModuleFileName(NULL, respath, ARRAYSIZE(respath));
    if (len == 0 || len >= ARRAYSIZE(respath)) {
        MessageBox(L"Help file not found.", L"EvMUTE", MB_OK | MB_ICONSTOP);
        return TRUE;
    }
    PathRemoveFileSpec(respath);

    bool found = false;
    if (GetUserDefaultLocaleName(cchLocaleName, ARRAYSIZE(cchLocaleName)) > 0 &&
        PathCombine(muipath, respath, cchLocaleName) != NULL &&
        PathCombine(helppath, muipath, L"EvMUTE.chm") != NULL &&
        PathFileExists(helppath)) {
        found = true;
    }
    if (!found && PathCombine(helppath, respath, L"EvMUTE.chm") != NULL && PathFileExists(helppath)) {
        found = true;
    }
    SPDLOG_DEBUG(L"OnHelpMenu helppath:{}", helppath);
    if (!found || !HtmlHelp(NULL, helppath, HH_DISPLAY_TOC, 0)) {
        MessageBox(L"Help file not found.", L"EvMUTE", MB_OK| MB_ICONSTOP);
    }
    return TRUE;
}

LRESULT CMainFrame::OnSettingsChange(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL & bHandled)
{
    SPDLOG_DEBUG("wNotifyCode:{}  wID:{} hWndCtl:{:x}", (int)wNotifyCode, (int)wID, reinterpret_cast<uintptr_t>(hWndCtl));
    switch (wID) {
    case ID_TASKTRAYMENU_MUTEWHENTHEPLUGISDISCONNECTED:
        evmuteimpl.SetSetting(EvMUTE::SETTINGS::PLUGMUTE, !evmuteimpl.GetSetting(EvMUTE::SETTINGS::PLUGMUTE));
        break;
    case ID_TASKTRAYMENU_MUTEWHENSUSPENDED:
        evmuteimpl.SetSetting(EvMUTE::SETTINGS::SUSPENDMUTE, !evmuteimpl.GetSetting(EvMUTE::SETTINGS::SUSPENDMUTE));
        break;
    case ID_TASKTRAYMENU_MUTEWHENSIGNOUT:
        evmuteimpl.SetSetting(EvMUTE::SETTINGS::SIGNOFFMUTE, !evmuteimpl.GetSetting(EvMUTE::SETTINGS::SIGNOFFMUTE));
        break;
    case ID_TASKTRAYMENU_UNMUTEOPERATIONWHENPLAYTESTSOUND:
        evmuteimpl.SetSetting(EvMUTE::SETTINGS::PLAYTESTSOUND, !evmuteimpl.GetSetting(EvMUTE::SETTINGS::PLAYTESTSOUND));
        break;
    default:
        bHandled = FALSE;
        return FALSE;
    }
    UpdateMenu();
    bHandled = TRUE;
    return 0;
}

LRESULT CMainFrame::OnDeviceChange(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL & bHandled)
{
    SPDLOG_DEBUG("uMsg:{}  wParam:{} lParam:{}", uMsg, static_cast<uintptr_t>(wParam), static_cast<uintptr_t>(lParam));
    bHandled = FALSE;
    return FALSE;
}

bool CMainFrame::OnNotificationIconClick(ELVER::TID nid)
{
    SPDLOG_TRACE("OnNotificationIconClick");
    evmuteimpl.DoUnmute();
    return true;
}

bool CMainFrame::OnNotificationIconRightClick(ELVER::TID nid)
{
    SPDLOG_TRACE("OnNotificationIconRightClick");
    return true;
}

bool CMainFrame::OnNotificationIconBaloonClick(ELVER::TID nid)
{
    SPDLOG_TRACE("OnNotificationIconBaloonClick");
    evmuteimpl.DoUnmute();
    return true;
}

void CMainFrame::UpdateMenu()
{
    if (hMenu == NULL) {
        return;
    }
    CheckMenuItem(hMenu, ID_TASKTRAYMENU_MUTEWHENSUSPENDED,
        evmuteimpl.GetSetting(EvMUTE::SETTINGS::SUSPENDMUTE) ? (MF_BYCOMMAND | MF_CHECKED) : (MF_BYCOMMAND | MF_UNCHECKED));
    CheckMenuItem(hMenu, ID_TASKTRAYMENU_MUTEWHENTHEPLUGISDISCONNECTED,
        evmuteimpl.GetSetting(EvMUTE::SETTINGS::PLUGMUTE) ? (MF_BYCOMMAND | MF_CHECKED) : (MF_BYCOMMAND | MF_UNCHECKED));
    CheckMenuItem(hMenu, ID_TASKTRAYMENU_MUTEWHENSIGNOUT,
        evmuteimpl.GetSetting(EvMUTE::SETTINGS::SIGNOFFMUTE) ? (MF_BYCOMMAND | MF_CHECKED) : (MF_BYCOMMAND | MF_UNCHECKED));
    CheckMenuItem(hMenu, ID_TASKTRAYMENU_UNMUTEOPERATIONWHENPLAYTESTSOUND,
        evmuteimpl.GetSetting(EvMUTE::SETTINGS::PLAYTESTSOUND) ? (MF_BYCOMMAND | MF_CHECKED) : (MF_BYCOMMAND | MF_UNCHECKED));
}

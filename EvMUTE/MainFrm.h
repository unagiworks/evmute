// MainFrm.h : interface of the CMainFrame class
//
/////////////////////////////////////////////////////////////////////////////

#pragma once
#include <windows.h>
#include <NotificationIcons.h>
#include "PowerSupport.h"
#include "EvMUTE.h"
#include "LifeCycleManager.h"

class CMainFrame :
    public WTL::CFrameWindowImpl<CMainFrame>,
    public WTL::CUpdateUI<CMainFrame>,
    public WTL::CMessageFilter/*, public WTL::CIdleHandler*/,
    public ELVER::NotificationIcons::Observer
{
    ELVER::NotificationIcons trayIcon;
    PowerSupport powerSupport;
    EvMUTE evmuteimpl;
    HMENU hMenuRoot = NULL;
    HMENU hMenu = NULL;
    bool registerAutoStartup = false;
    bool userRequestedExit = false;
    LifeCycleManager lifeCycleManager;
    bool activeAboutDialog = false;
    DWORD htmlHelpCookie = NULL;
public:
    DECLARE_FRAME_WND_CLASS(NULL, IDR_MAINFRAME)

    CMainFrame() : lifeCycleManager(true) {}
    //	~CMainFrame();

    virtual BOOL PreTranslateMessage(MSG* pMsg) override;
//    virtual BOOL OnIdle() override;

    BEGIN_UPDATE_UI_MAP(CMainFrame)
    END_UPDATE_UI_MAP()

    BEGIN_MSG_MAP(CMainFrame)
        MESSAGE_HANDLER(WM_CREATE, OnCreate)
        MESSAGE_HANDLER(WM_QUERYENDSESSION, OnQueryEndSession)
        MESSAGE_HANDLER(WM_ENDSESSION, OnEndSession)
        MESSAGE_HANDLER(WM_CLOSE, OnClose)
        MESSAGE_HANDLER(WM_DESTROY, OnDestroy)
        MESSAGE_HANDLER(WM_POWERBROADCAST, OnPowerBroadcast)
        MESSAGE_HANDLER(WM_DEVICECHANGE, OnDeviceChange)		//TODO:DEBUG
        COMMAND_ID_HANDLER(ID_APP_EXIT, OnFileExit)
        COMMAND_ID_HANDLER(ID_TASKTRAYMENU_ABOUT, OnAboutDialog)
        COMMAND_ID_HANDLER(ID_TASKTRAYMENU_HELP, OnHelpMenu)
        COMMAND_ID_HANDLER(ID_TASKTRAYMENU_MUTEWHENTHEPLUGISDISCONNECTED, OnSettingsChange)
        COMMAND_ID_HANDLER(ID_TASKTRAYMENU_MUTEWHENSUSPENDED, OnSettingsChange)
        COMMAND_ID_HANDLER(ID_TASKTRAYMENU_MUTEWHENSIGNOUT, OnSettingsChange)
        COMMAND_ID_HANDLER(ID_TASKTRAYMENU_UNMUTEOPERATIONWHENPLAYTESTSOUND, OnSettingsChange)
        CHAIN_MSG_MAP(CUpdateUI<CMainFrame>)
        CHAIN_MSG_MAP(CFrameWindowImpl<CMainFrame>)
    END_MSG_MAP()

    // Handler prototypes (uncomment arguments if needed):
    //	LRESULT MessageHandler(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/)
    //	LRESULT CommandHandler(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/)
    //	LRESULT NotifyHandler(int /*idCtrl*/, LPNMHDR /*pnmh*/, BOOL& /*bHandled*/)

    LRESULT OnCreate(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/);
    LRESULT OnQueryEndSession(UINT /*uMsg*/, WPARAM wParam, LPARAM lParam, BOOL& bHandled);
    LRESULT OnEndSession(UINT /*uMsg*/, WPARAM wParam, LPARAM lParam, BOOL& bHandled);
    LRESULT OnClose(UINT /*uMsg*/, WPARAM wParam, LPARAM lParam, BOOL& bHandled);
    LRESULT OnDestroy(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& bHandled);
    LRESULT OnPowerBroadcast(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL& /*bHandled*/);
    LRESULT OnFileExit(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/);
    LRESULT OnAboutDialog(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/);
    LRESULT OnHelpMenu(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/);
    LRESULT OnSettingsChange(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL& bHandled);

    LRESULT OnDeviceChange(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL& bHandled);

    bool OnNotificationIconClick(ELVER::TID nid) override;
    bool OnNotificationIconRightClick(ELVER::TID nid) override;
    bool OnNotificationIconBaloonClick(ELVER::TID nid) override;

    bool Init();
private:
    void UpdateMenu();
};

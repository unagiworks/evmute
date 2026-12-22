#pragma once
#include "resource.h"
#include "DPIScaleHelper.h"

class CAboutDlg :
    public ATL::CDialogImpl<CAboutDlg>
{
    WTL::CEdit creditTextEdit;
    WTL::CEdit creditTextEdit2;
    WTL::CStatic versionStaticText;
    WTL::CStatic imageUnagiworks;
    ATL::CImage image2;
    WTL::CLinkCtrl voteSimlink;
    WTL::CLinkCtrl rateAppSimlink;
    HIMAGELIST hImg;
    HBITMAP hBitmap = NULL;
    HFONT hBigFont = NULL;
    HFONT hSmallFont = NULL;
    HFONT hEmphasizeFont = NULL;
    int bmpW, bmpH;
    ELVER::DPIScale dpiScale;
    ATL::CString supportOutput;
public:
    enum { IDD = IDD_ABOUTBOX };

    BEGIN_MSG_MAP(CAboutDlg)
        MESSAGE_HANDLER(WM_INITDIALOG, OnInitDialog)
        MESSAGE_HANDLER(WM_DRAWITEM, OnDrawItem)
        COMMAND_ID_HANDLER(IDOK, OnOK)
        COMMAND_ID_HANDLER(IDCANCEL, OnCancel)
		NOTIFY_HANDLER(IDC_SYSLINK_WEB, NM_CLICK, OnNMClickSyslinkDialog)
        NOTIFY_HANDLER(IDC_SYSLINK_EVMUTEWEB, NM_CLICK, OnNMClickSyslinkDialog)
        NOTIFY_HANDLER(IDC_SYSLINK_TWITTER, NM_CLICK, OnNMClickSyslinkDialog)
        NOTIFY_HANDLER(IDC_SYSLINK_GITHUB, NM_CLICK, OnNMClickSyslinkDialog)
        NOTIFY_HANDLER(IDC_SYSLINK_DONATEANDVOTE, NM_CLICK, OnNMClickSyslinkDialog)
        NOTIFY_HANDLER(IDC_SYSLINK_RATEAPP, NM_CLICK, OnNMClickSyslinkDialog)
        NOTIFY_HANDLER(IDC_SYSLINK_FEEDBACK, NM_CLICK, OnNMClickSyslinkDialog)
    END_MSG_MAP()

    // Handler prototypes (uncomment arguments if needed):
    //	LRESULT MessageHandler(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/)
    //	LRESULT CommandHandler(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/)
    //	LRESULT NotifyHandler(int /*idCtrl*/, LPNMHDR /*pnmh*/, BOOL& /*bHandled*/)
    CAboutDlg(const ATL::CString& suportOutpu);
    ~CAboutDlg();

    LRESULT OnInitDialog(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/);
    LRESULT OnDrawItem(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/);
    LRESULT OnOK(WORD /*wNotifyCode*/, WORD wID, HWND /*hWndCtl*/, BOOL& /*bHandled*/);
    LRESULT OnCancel(WORD /*wNotifyCode*/, WORD wID, HWND /*hWndCtl*/, BOOL& /*bHandled*/);
	LRESULT OnNMClickSyslinkDialog(int /*idCtrl*/, LPNMHDR pNMHDR, BOOL& /*bHandled*/);
};


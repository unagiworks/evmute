#include <string>
#include "version.h"
#include "resource.h"
#include "CAboutDlg.h"
#include "DPIScaleHelper.h"

CAboutDlg::CAboutDlg(const ATL::CString & supportinfo) : supportOutput{ supportinfo }
{
}

CAboutDlg::~CAboutDlg()
{
    DeleteObject(hBigFont);
    DeleteObject(hSmallFont);
    DeleteObject(hEmphasizeFont);
    DeleteObject(hBitmap);
}

LRESULT CAboutDlg::OnInitDialog(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/)
{
    CenterWindow();
    dpiScale.InitDPI(m_hWnd);

    LOGFONT logfont;
    GetObject(this->GetFont(), sizeof(LOGFONT), &logfont);
    SPDLOG_DEBUG(L"Font:{}", logfont.lfFaceName);

    // Version - Donate / Rate Links
    versionStaticText = GetDlgItem(IDC_STATIC_VERSION);
    voteSimlink = GetDlgItem(IDC_SYSLINK_DONATEANDVOTE);
    rateAppSimlink = GetDlgItem(IDC_SYSLINK_RATEAPP);
    voteSimlink.SetWindowText(ATL::CString(MAKEINTRESOURCE(IDS_DLG_DONATION)));
#ifdef _UWP
    versionStaticText.SetWindowText(TEXT("Version " VERSION_STR " (DesktopBridge Edition)"));
    rateAppSimlink.SetWindowText(ATL::CString(MAKEINTRESOURCE(IDS_DLG_RATEAPP)));
    rateAppSimlink.EnableWindow(TRUE);
    rateAppSimlink.ShowWindow(SW_SHOW);
#else
    versionStaticText.SetWindowText(TEXT("Version " VERSION_STR));
    rateAppSimlink.EnableWindow(FALSE);
    rateAppSimlink.ShowWindow(SW_HIDE);
#endif

    // Credit Text
    creditTextEdit = GetDlgItem(IDC_EDIT_CREDIT);
    HINSTANCE hInst = _Module.GetModuleInstance();
    std::string licenseText;
    HRSRC hrsrc = FindResource(hInst, MAKEINTRESOURCE(IDR_LICENSE), TEXT("TEXT"));
    if (hrsrc != NULL) {
        DWORD dwSize = SizeofResource(hInst, hrsrc);
        HGLOBAL hres = LoadResource(hInst, hrsrc);
        if (hres != NULL && dwSize > 0) {
            LPCSTR szBuf = static_cast<LPCSTR>(LockResource(hres));
            if (szBuf != nullptr) {
                licenseText.assign(szBuf, dwSize);
            }
        }
    }

    creditTextEdit.SetWindowText(TEXT(BUILD_VERSION "\r\n"));
#if BUILD_TAG_DIRTYFLG != 0
    creditTextEdit.AppendText(TEXT(BUILD_DATE "\r\n"));
#endif
//    creditTextEdit.AppendText(TEXT(BUILD_REPO "\r\n"));
    creditTextEdit.AppendText(supportOutput + L"\r\n");
    creditTextEdit.AppendText(TEXT("\r\n"));
    if (!licenseText.empty()) {
        creditTextEdit.AppendText(ATL::CA2T(licenseText.c_str(), CP_UTF8));
    }

    // Font - Credit
    logfont.lfHeight = dpiScale.DPI(12);
    logfont.lfWidth = 0; //auto
    hSmallFont = CreateFontIndirect(&logfont);
    creditTextEdit.SetFont(hSmallFont);

    // Font - Version
    logfont.lfHeight = dpiScale.DPI(20);
    logfont.lfWidth = 0; //auto
    hEmphasizeFont = CreateFontIndirect(&logfont);
    versionStaticText.SetFont(hEmphasizeFont);

    // Font - EvMTUE Title
    logfont.lfHeight = dpiScale.DPI(48);
    logfont.lfWidth = 0; //auto
    hBigFont = CreateFontIndirect(&logfont);
    creditTextEdit2 = GetDlgItem(IDC_STATIC_PROGRAMNAME);
    creditTextEdit2.SetFont(hBigFont);

    // Bitmap - UnagiWORKS Logo
    imageUnagiworks = GetDlgItem(IDC_STATIC_IMAGE);
    hBitmap = LoadBitmap(hInst, MAKEINTRESOURCE(IDB_BITMAP1));
    //	hBitmap = LoadBitmap(hInst, MAKEINTRESOURCE(IDB_BITMAP_UNAGIWORKS));
    BITMAP bmp;
    GetObject(hBitmap, sizeof(bmp), &bmp);
    bmpW = bmp.bmWidth;
    bmpH = bmp.bmHeight;
    imageUnagiworks.SetBitmap(hBitmap);

    return TRUE;
}

LRESULT CAboutDlg::OnDrawItem(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL &bHandled)
{
    if (wParam == IDC_STATIC_IMAGE) {
        // UnagiWORKS Logo を伸長する
        LPDRAWITEMSTRUCT lpDIS = (LPDRAWITEMSTRUCT)lParam;
        if (lpDIS == nullptr || hBitmap == NULL) {
            return 0;
        }
        HDC hMem = CreateCompatibleDC(lpDIS->hDC);
        HDC hMem2 = CreateCompatibleDC(lpDIS->hDC);
        HBITMAP hBitmap2 = CreateCompatibleBitmap(lpDIS->hDC, lpDIS->rcItem.right, lpDIS->rcItem.bottom);
        if (hMem != NULL && hMem2 != NULL && hBitmap2 != NULL) {
            HGDIOBJ hOldBmp = SelectObject(hMem, hBitmap);
            HGDIOBJ hOldBmp2 = SelectObject(hMem2, hBitmap2);
            SetStretchBltMode(hMem2, HALFTONE);
            SetBrushOrgEx(hMem2, 0, 0, NULL);
            RECT rect = lpDIS->rcItem;
            SPDLOG_DEBUG("RECT:{},{} - {},{}", rect.left, rect.top, rect.right, rect.bottom);
            RECT itemrect = {};
            imageUnagiworks.GetClientRect(&itemrect);
            SPDLOG_DEBUG("ITEMRECT:{},{} - {},{}", itemrect.left, itemrect.top, itemrect.right, itemrect.bottom);
            StretchBlt(hMem2, 0, 0, rect.right, rect.bottom, hMem, 0, 0, bmpW, bmpH, SRCCOPY);
            TransparentBlt(lpDIS->hDC, 0, 0, rect.right, rect.bottom, hMem2, 0, 0, rect.right, rect.bottom, RGB(255, 255, 255));
            SelectObject(hMem2, hOldBmp2);
            SelectObject(hMem, hOldBmp);
        }
        if (hBitmap2 != NULL) {
            DeleteObject(hBitmap2);
        }
        if (hMem2 != NULL) {
            DeleteDC(hMem2);
        }
        if (hMem != NULL) {
            DeleteDC(hMem);
        }
        bHandled = TRUE;
        return 0;
    }
    return LRESULT();
}

LRESULT CAboutDlg::OnOK(WORD /*wNotifyCode*/, WORD wID, HWND /*hWndCtl*/, BOOL& /*bHandled*/)
{
    EndDialog(wID);
    return 0;
}

LRESULT CAboutDlg::OnCancel(WORD /*wNotifyCode*/, WORD wID, HWND /*hWndCtl*/, BOOL& /*bHandled*/)
{
    EndDialog(wID);
    return 0;
}


LRESULT CAboutDlg::OnNMClickSyslinkDialog(int /*idCtrl*/, LPNMHDR pNMHDR, BOOL& bHandled)
{
    auto plink = reinterpret_cast<PNMLINK>(pNMHDR);
    SPDLOG_DEBUG(L"ilink:{} szurl:{} mask:{} state:{} statemask:{} szid:{}",
        plink->item.iLink, plink->item.szUrl, plink->item.mask, plink->item.state, plink->item.stateMask, plink->item.szID);

    auto url = plink->item.szUrl;
    if (url && url[0] != L'\0') {
#ifdef _UWP
        // Windows 10 S のレギュレーションで ShellExecute が適格しないため
        try {
            winrt::Windows::Foundation::Uri uri{ url };
            winrt::Windows::System::Launcher::LaunchUriAsync(uri);
        }
        catch (const winrt::hresult_error& e) {
            UNREFERENCED_PARAMETER(e);
            SPDLOG_ERROR(L"LaunchUriAsync failed: 0x{:08X} {}", static_cast<unsigned long>(e.code()), e.message().c_str());
        }
#else
        ShellExecuteW(NULL, L"open", url, NULL, NULL, SW_SHOWNORMAL);
#endif
        bHandled = FALSE;
    }

    return 0;
}

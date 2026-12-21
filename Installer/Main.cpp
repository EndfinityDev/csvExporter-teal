#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <thread>
#include <ShlObj.h>

// Common Controls library
#pragma comment(lib, "comctl32.lib")
#pragma comment(linker,"\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#include "resource.h"
#include "GameLocationManager.h"
#include "InstallationManager.h"

#include "MessageBoxManager.h"

// ── Color Palette ──────────────────────────────────────────────
static const COLORREF CLR_BG          = RGB(245, 245, 245);   // Light grey page background
static const COLORREF CLR_HEADER_BG   = RGB(30,  30,  30);    // Dark header band
static const COLORREF CLR_ACCENT      = RGB(0,   120,  215);  // Windows-blue accent
static const COLORREF CLR_TEXT_DARK   = RGB(24,  24,  24);    // Primary text
static const COLORREF CLR_TEXT_LIGHT  = RGB(255, 255, 255);   // Header text
static const COLORREF CLR_TEXT_MUTED  = RGB(100, 100, 100);   // Secondary text
static const COLORREF CLR_BTN_BG      = RGB(0,   120,  215);  // Install button fill
static const COLORREF CLR_BTN_HOVER   = RGB(0,   100,  185);  // Install button hover

// ── Layout Constants ───────────────────────────────────────────
static const int WIN_WIDTH       = 460;
static const int CLIENT_HEIGHT   = 310;  // Desired client area height (non-client added at runtime)
static const int MARGIN          = 24;
static const int HEADER_HEIGHT   = 60;

// ── Global Control Handles ─────────────────────────────────────
#define IDC_INSTALL_BUTTON              1001
#define IDC_PROGRESS_BAR                1002
#define IDC_CHECKBOX_USERFILES          1003
#define IDC_CHECKBOX_USERFILES_OVERWRITE 1004
#define IDC_STATUS_TEXT                 1005
#define IDC_TITLE_LABEL                 1006
#define IDC_SUBTITLE_LABEL              1007
#define IDC_SECTION_LABEL               1008

HWND hStatusText;
HWND hProgressBar;
HWND hInstallBtn;
HWND hCheckboxUserFiles;
HWND hCheckboxUserFilesOverwrite;
HWND hTitleLabel;
HWND hSubtitleLabel;
HWND hSectionLabel;

// ── Brushes & Pens ─────────────────────────────────────────────
HBRUSH hBgBrush         = NULL;
HBRUSH hHeaderBrush     = NULL;
bool   bInstallHovered  = false;
bool   bInstallDisabled = false;

// Forward declarations
LRESULT CALLBACK WindowProc(HWND, UINT, WPARAM, LPARAM);
void    PaintButton(HDC, HWND, bool hovered, bool disabled);
void    SetInstallButtonState(bool hovered);

// ── Installation Logic ─────────────────────────────────────────
void RunInstallation(HWND hWnd) 
{
    bool bOverwriteUserFiles = IsWindowEnabled(hCheckboxUserFilesOverwrite);

    SetWindowText(hStatusText, L"Finding game location\u2026");
    EnableWindow(hInstallBtn, FALSE); // Disable button during install
    bInstallDisabled = true;
    InvalidateRect(hInstallBtn, NULL, TRUE);
    EnableWindow(hCheckboxUserFiles, FALSE);     // Disable checkboxes so settings can't change
    EnableWindow(hCheckboxUserFilesOverwrite, FALSE);

                            // Reset progress bar to zero
    SendMessage(hProgressBar, PBM_SETBARCOLOR, 0, CLR_ACCENT);
    SendMessage(hProgressBar, PBM_SETPOS, 0, 0);

    UpdateWindow(hWnd);

    // Read checkbox states
    bool bWriteUserFiles = (SendMessage(hCheckboxUserFiles, BM_GETCHECK, 0, 0) == BST_CHECKED);
    bOverwriteUserFiles = bOverwriteUserFiles && (SendMessage(hCheckboxUserFilesOverwrite, BM_GETCHECK, 0, 0) == BST_CHECKED);

    std::wstring gameFolder = GameLocationManager::FindSteamGameFolder(L"293760", L"Automation");

    if (gameFolder.empty())
    {
        // Inform the user before opening the folder picker
        MessageBox(hWnd,
            L"The game location could not be found automatically.\n\nPlease select the game folder that contains the \"UE427\" folder.",
            L"Manual Selection Required",
            MB_OK | MB_ICONINFORMATION);

        // Keep prompting until a valid folder (containing "UE427") is selected
        while (true)
        {
            // Create the Explorer-style folder picker dialog
            IFileOpenDialog* pDialog = nullptr;
            HRESULT hr = CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_ALL,
                IID_IFileOpenDialog, reinterpret_cast<void**>(&pDialog));
            if (FAILED(hr))
            {
                MessageBox(hWnd, L"Failed to open the folder selection dialog.", L"Error", MB_OK | MB_ICONERROR);
                break;
            }

            // Configure the dialog: folder-picking mode
            DWORD dwOptions = 0;
            pDialog->GetOptions(&dwOptions);
            pDialog->SetOptions(dwOptions | FOS_PICKFOLDERS | FOS_PATHMUSTEXIST);
            pDialog->SetTitle(L"Select the folder containing \"UE427\"");

            // Show the dialog
            hr = pDialog->Show(hWnd);
            if (FAILED(hr))
            {
                // Dialog was closed without a selection -> fall through to error prompt
                pDialog->Release();
                break;
            }

            // Get the selected folder path
            IShellItem* pItem = nullptr;
            pDialog->GetResult(&pItem);
            pDialog->Release();

            if (pItem)
            {
                PWSTR pszPath = nullptr;
                if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszPath)) && pszPath)
                {
                    std::wstring selectedPath = pszPath;
                    CoTaskMemFree(pszPath);

                    // Build the path to the UE427 folder
                    std::wstring ue427Path = selectedPath;
                    if (!ue427Path.empty() && ue427Path.back() != L'\\')
                        ue427Path += L'\\';
                    ue427Path += L"UE427";

                    DWORD attrs = GetFileAttributes(ue427Path.c_str());
                    if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY))
                    {
                        gameFolder = selectedPath;
                        pItem->Release();
                        break; // Valid folder selected
                    }

                    // Selected folder doesn't contain UE427 -> ask again
                    MessageBox(hWnd,
                        L"The selected folder does not contain a \"UE427\" folder.\n\nPlease select a different folder.",
                        L"Invalid Folder",
                        MB_OK | MB_ICONWARNING);
                }
                pItem->Release();
            }
        }

        if (gameFolder.empty())
        {
            // Dialog closed without a valid selection
            MessageBox(hWnd, L"Failed to find the game location", L"Installation Failed", MB_OK | MB_ICONERROR);
            SendMessage(hWnd, WM_CLOSE, 0, 0);
        }
    }
    SendMessage(hProgressBar, PBM_SETPOS, 25, 0);

    // Install binaries
    SetWindowText(hStatusText, L"Unpacking binaries\u2026");

    std::wstring gameExportPluginsDir = gameFolder + L"\\UE427\\AutomationGame\\Content\\ExportPlugins";
    //MessageBoxW(hWnd, gameExportPluginsDir.c_str(), L"Directory", MB_OK);

    if (!InstallationManager::UnpackResource(IDR_ZIPFILE_BINARIES, gameExportPluginsDir, InstallationManager::UnpackArchive, true))
        {
        MessageBox(hWnd, L"Failed to install exporter binaries", L"Installation Failed", MB_OK | MB_ICONERROR);
        SendMessage(hWnd, WM_CLOSE, 0, 0);
    }
    SendMessage(hProgressBar, PBM_SETPOS, 50, 0);

    // Install readme
    SetWindowText(hStatusText, L"Initializing application data\u2026");
    TCHAR path[MAX_PATH];
    if (!(SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, SHGFP_TYPE_CURRENT, path) == S_OK))
    {
        MessageBox(hWnd, L"Failed to find application data location. Exporter binaries have been installed successfully", L"Installation Failed", MB_OK | MB_ICONERROR);
        SendMessage(hWnd, WM_CLOSE, 0, 0);
    }

    std::wstring appDataDir = std::wstring(path) + L"\\AutomationGame\\CSVExporter Teal";
    if (!InstallationManager::UnpackResource(IDR_README, appDataDir, InstallationManager::WriteFile, true, L"ReadMe.txt"))
    {
                MessageBox(hWnd, L"Failed to initialize application data. Exporter binaries have been installed successfully", L"Installation Failed", MB_OK | MB_ICONERROR);
        SendMessage(hWnd, WM_CLOSE, 0, 0);
    }
    SendMessage(hProgressBar, PBM_SETPOS, 75, 0);

    if (bWriteUserFiles)  
    {
        // Install user files
        SetWindowText(hStatusText, L"Extracting user files\u2026");
        std::wstring userFilesFolder = appDataDir + L"\\UserFiles";
        if (!InstallationManager::UnpackResource(IDR_ZIPFILE_USERFILES, userFilesFolder, InstallationManager::UnpackArchive, bOverwriteUserFiles))
        {
            MessageBox(hWnd, L"Failed to unpack user files. Exporter binaries have been installed successfully", L"Installation Failed", MB_OK | MB_ICONERROR);
            SendMessage(hWnd, WM_CLOSE, 0, 0);
        }
    }
    SendMessage(hProgressBar, PBM_SETPOS, 100, 0);

    SetWindowText(hStatusText, L"Installation complete!");
    //MessageBox(hWnd, L"The CSVExporter Teal was successfully installed!", L"Success", MB_OK | MB_ICONINFORMATION);

    // Ask the user if they want to open the ReadMe file
    const std::wstring readmePath = appDataDir + L"\\ReadMe.txt";
    MessageBoxManager::ShowOpenDialog(
        L"The installation is complete. Would you like to open the ReadMe file now?",
        L"Success",
        readmePath);

    SendMessage(hWnd, WM_CLOSE, 0, 0);
}

// ── Custom Drawing Helpers ─────────────────────────────────────

void PaintButton(HDC hdc, HWND hBtn, bool hovered, bool disabled)
{
    RECT rc;
    GetClientRect(hBtn, &rc);

    COLORREF fillColor = disabled ? RGB(180, 180, 180) : (hovered ? CLR_BTN_HOVER : CLR_BTN_BG);
    COLORREF textColor = disabled ? RGB(100, 100, 100) : CLR_TEXT_LIGHT;

    // Draw rounded-rect button
    HBRUSH btnBrush = CreateSolidBrush(fillColor);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, btnBrush);
    HPEN pen = CreatePen(PS_SOLID, 1, fillColor);
    HPEN oldPen = (HPEN)SelectObject(hdc, pen);

    // Simple filled rectangle (rounded corners are tricky without extended region code)
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, 6, 6);

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(btnBrush);
    DeleteObject(pen);

    // Draw centered text
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, textColor);

    HFONT hFont = CreateFont(17, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, ANSI_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HFONT oldFont = (HFONT)SelectObject(hdc, hFont);

    RECT textRc = rc;
    DrawText(hdc, L"Install", -1, &textRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, oldFont);
    DeleteObject(hFont);
}

void SetInstallButtonState(bool hovered)
{
    bInstallHovered = hovered;
    InvalidateRect(hInstallBtn, NULL, TRUE);
}

// ── Window Procedure ───────────────────────────────────────────

LRESULT CALLBACK WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) 
{
    switch (uMsg) 
    {
        case WM_CREATE: 
        {
            // Allocate brushes once
            hBgBrush     = CreateSolidBrush(CLR_BG);
            hHeaderBrush = CreateSolidBrush(CLR_HEADER_BG);

            // Fonts
            HFONT hFontTitle = CreateFont(20, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, ANSI_CHARSET,
                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

            HFONT hFontSubtitle = CreateFont(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, ANSI_CHARSET,
                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

            HFONT hFontBody = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, ANSI_CHARSET,
                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

            HFONT hFontSmall = CreateFont(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, ANSI_CHARSET,
                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

            // ── Header area is custom-drawn in WM_PAINT ──
            // Title text drawn over dark header
            hTitleLabel = CreateWindow(L"STATIC", L"CSVExporter Teal",
                WS_VISIBLE | WS_CHILD | SS_LEFT | SS_NOPREFIX,
                MARGIN, 14, 300, 28, hWnd, (HMENU)IDC_TITLE_LABEL, NULL, NULL);
            SendMessage(hTitleLabel, WM_SETFONT, (WPARAM)hFontTitle, TRUE);

            hSubtitleLabel = CreateWindow(L"STATIC", L"Installer",
                WS_VISIBLE | WS_CHILD | SS_LEFT | SS_NOPREFIX,
                MARGIN, 38, 300, 20, hWnd, (HMENU)IDC_SUBTITLE_LABEL, NULL, NULL);
            SendMessage(hSubtitleLabel, WM_SETFONT, (WPARAM)hFontSubtitle, TRUE);

            // ── Options section ──
            int yPos = HEADER_HEIGHT + 20;

            hSectionLabel = CreateWindow(L"STATIC", L"Options",
                WS_VISIBLE | WS_CHILD | SS_LEFT | SS_NOPREFIX,
                MARGIN, yPos, 200, 22, hWnd, (HMENU)IDC_SECTION_LABEL, NULL, NULL);
            SendMessage(hSectionLabel, WM_SETFONT, (WPARAM)hFontSubtitle, TRUE);
            yPos += 30;

            hCheckboxUserFiles = CreateWindow(L"BUTTON", L"Install optional user files",
                WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX,
                MARGIN + 4, yPos, 380, 26, hWnd, (HMENU)IDC_CHECKBOX_USERFILES, NULL, NULL);
            SendMessage(hCheckboxUserFiles, WM_SETFONT, (WPARAM)hFontBody, TRUE);
            SendMessage(hCheckboxUserFiles, BM_SETCHECK, BST_CHECKED, 0);
            yPos += 32;

            hCheckboxUserFilesOverwrite = CreateWindow(L"BUTTON", L"Overwrite existing user files",
                WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX,
                MARGIN + 4, yPos, 380, 26, hWnd, (HMENU)IDC_CHECKBOX_USERFILES_OVERWRITE, NULL, NULL);
                                                SendMessage(hCheckboxUserFilesOverwrite, WM_SETFONT, (WPARAM)hFontBody, TRUE);
            yPos += 40;

            // ── Status & Progress ──
            hStatusText = CreateWindow(L"STATIC", L"Ready to install.",
                WS_VISIBLE | WS_CHILD | SS_LEFT,
                MARGIN, yPos, 400, 22, hWnd, (HMENU)IDC_STATUS_TEXT, NULL, NULL);
            SendMessage(hStatusText, WM_SETFONT, (WPARAM)hFontSmall, TRUE);
            yPos += 28;

                        hProgressBar = CreateWindow(PROGRESS_CLASS, L"",
                WS_VISIBLE | WS_CHILD | PBS_SMOOTH,
                MARGIN, yPos, WIN_WIDTH - MARGIN * 2, 10, hWnd, (HMENU)IDC_PROGRESS_BAR, NULL, NULL);
            SendMessage(hProgressBar, PBM_SETRANGE, 0, MAKELPARAM(0, 100));
            SendMessage(hProgressBar, PBM_SETBARCOLOR, 0, CLR_ACCENT);
            yPos += 24;

                        // ── Install Button (owner-drawn) ──
            hInstallBtn = CreateWindow(L"BUTTON", L"Install",
                WS_VISIBLE | WS_CHILD | BS_OWNERDRAW | WS_TABSTOP,
                WIN_WIDTH - MARGIN - 120, yPos, 120, 38, hWnd, (HMENU)IDC_INSTALL_BUTTON, NULL, NULL);

            break;
        }

                        case WM_ERASEBKGND:
        {
            HDC hdc = (HDC)wParam;
            RECT rc;
            GetClientRect(hWnd, &rc);

            // Fill body with light grey
            RECT bodyRect = { 0, HEADER_HEIGHT, rc.right, rc.bottom };
            FillRect(hdc, &bodyRect, hBgBrush);

            // Fill header with dark color
            RECT hdrRect = { 0, 0, rc.right, HEADER_HEIGHT };
            FillRect(hdc, &hdrRect, hHeaderBrush);

            // Accent line under header
            HPEN pen = CreatePen(PS_SOLID, 2, CLR_ACCENT);
            HPEN oldPen = (HPEN)SelectObject(hdc, pen);
            MoveToEx(hdc, 0, HEADER_HEIGHT - 1, NULL);
            LineTo(hdc, rc.right, HEADER_HEIGHT - 1);
            SelectObject(hdc, oldPen);
            DeleteObject(pen);

            return 1; // We handled it
        }

        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            EndPaint(hWnd, &ps);
            return 0;
        }

        case WM_DRAWITEM:
        {
            DRAWITEMSTRUCT* dis = (DRAWITEMSTRUCT*)lParam;
            if (dis->CtlID == IDC_INSTALL_BUTTON)
            {
                PaintButton(dis->hDC, dis->hwndItem, bInstallHovered, bInstallDisabled);
                return TRUE;
            }
            break;
        }

        case WM_CTLCOLORSTATIC: 
        {
            HDC hdcStatic = (HDC)wParam;
            HWND hCtrl = (HWND)lParam;
            SetBkMode(hdcStatic, TRANSPARENT);

            // Header labels get white text on dark background
            if (hCtrl == hTitleLabel || hCtrl == hSubtitleLabel)
            {
                SetTextColor(hdcStatic, CLR_TEXT_LIGHT);
                return (INT_PTR)hHeaderBrush;
            }

            // Section label gets accent color
            if (hCtrl == hSectionLabel)
            {
                SetTextColor(hdcStatic, CLR_ACCENT);
                return (INT_PTR)hBgBrush;
            }

            // Status text gets muted color
            if (hCtrl == hStatusText)
            {
                SetTextColor(hdcStatic, CLR_TEXT_MUTED);
                return (INT_PTR)hBgBrush;
            }

            // Default: dark text on light background
            SetTextColor(hdcStatic, CLR_TEXT_DARK);
            return (INT_PTR)hBgBrush;
        }

        case WM_CTLCOLORBTN:
        {
            HDC hdcBtn = (HDC)wParam;
            SetBkMode(hdcBtn, TRANSPARENT);
            return (INT_PTR)hBgBrush;
        }

                                                case WM_MOUSEMOVE:
        {
            if (!bInstallDisabled && hInstallBtn)
            {
                // Convert button rect from screen coords to parent client coords
                RECT btnRect;
                GetWindowRect(hInstallBtn, &btnRect);
                MapWindowPoints(NULL, hWnd, (POINT*)&btnRect, 2);

                POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
                bool nowHovered = PtInRect(&btnRect, pt) ? true : false;

                if (nowHovered != bInstallHovered)
                {
                    SetInstallButtonState(nowHovered);
                }
            }
            break;
        }

        case WM_COMMAND: 
        {
            int controlId = LOWORD(wParam);
            int notificationCode = HIWORD(wParam);

            if (controlId == IDC_CHECKBOX_USERFILES && notificationCode == BN_CLICKED) 
            {
                LRESULT isChecked = SendMessage(hCheckboxUserFiles, BM_GETCHECK, 0, 0);

                if (isChecked == BST_CHECKED) 
                {
                    EnableWindow(hCheckboxUserFilesOverwrite, TRUE);
                }
                else 
                {
                    EnableWindow(hCheckboxUserFilesOverwrite, FALSE);
                    SendMessage(hCheckboxUserFilesOverwrite, BM_SETCHECK, BST_UNCHECKED, 0);
                }
                InvalidateRect(hWnd, NULL, TRUE);
            }

            if (controlId == IDC_INSTALL_BUTTON && notificationCode == BN_CLICKED) 
            {
                std::thread(RunInstallation, hWnd).detach();
            }
            break;
        }

        case WM_DESTROY:
            if (hBgBrush) DeleteObject(hBgBrush);
            if (hHeaderBrush) DeleteObject(hHeaderBrush);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hWnd, uMsg, wParam, lParam);
}


int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) 
{
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);

    const wchar_t CLASS_NAME[] = L"InstallerWindowClass";

    WNDCLASS wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);

    RegisterClass(&wc);

            DWORD dwStyle = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;

    // Create window with initial size estimate
    HWND hWnd = CreateWindowEx(
        0, CLASS_NAME, L"CSVExporter Teal Installer",
        dwStyle,
        CW_USEDEFAULT, CW_USEDEFAULT,
        WIN_WIDTH + 16, CLIENT_HEIGHT + 60,
        NULL, NULL, hInstance, NULL
    );

    if (hWnd == NULL)
    {
        return 0;
    }

    // Measure actual non-client area and resize to get exact client dimensions
    RECT rcWin, rcClient;
    GetWindowRect(hWnd, &rcWin);
    GetClientRect(hWnd, &rcClient);
    int ncWidth  = (rcWin.right - rcWin.left) - rcClient.right;
    int ncHeight = (rcWin.bottom - rcWin.top) - rcClient.bottom;

    SetWindowPos(hWnd, NULL, 0, 0,
        WIN_WIDTH + ncWidth, CLIENT_HEIGHT + ncHeight,
        SWP_NOZORDER | SWP_NOACTIVATE);

    // Center window on screen
    GetWindowRect(hWnd, &rcWin);
    int scrW = GetSystemMetrics(SM_CXSCREEN);
    int scrH = GetSystemMetrics(SM_CYSCREEN);
    int x = (scrW - (rcWin.right - rcWin.left)) / 2;
    int y = (scrH - (rcWin.bottom - rcWin.top)) / 2;
    SetWindowPos(hWnd, NULL, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);

    ShowWindow(hWnd, nCmdShow);

    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) 
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}

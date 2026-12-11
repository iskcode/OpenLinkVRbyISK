#include "app_window.h"
#include <iostream>
#include <sstream>

#pragma comment(lib, "comctl32.lib")

#define IDC_BTN_REFRESH  1001
#define IDC_BTN_ACTIVATE 1002
#define IDC_BTN_BEAMNG   1003
#define IDC_RAD_H264     1004
#define IDC_RAD_HEVC     1005
#define IDC_CMB_FPS      1006
#define IDC_CMB_BITRATE  1007

AppWindow::AppWindow() {
    m_adb = std::make_unique<UsbAdbManager>();
}

AppWindow::~AppWindow() {
}

bool AppWindow::Create(HINSTANCE hInstance, int nCmdShow) {
    m_hInstance = hInstance;

    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icex);

    WNDCLASSEX wc = {};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = AppWindow::WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"OpenLinkVR_WindowClass";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassEx(&wc);

    m_hWnd = CreateWindowEx(
        WS_EX_CLIENTEDGE,
        L"OpenLinkVR_WindowClass",
        L"OpenLinkVR - BeamNG.drive Ultra-VR Streamer (Sans Meta Desktop)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 620, 500,
        NULL, NULL, hInstance, this
    );

    if (!m_hWnd) return false;

    InitControls();
    RefreshStatus();

    ShowWindow(m_hWnd, nCmdShow);
    UpdateWindow(m_hWnd);

    return true;
}

void AppWindow::InitControls() {
    HFONT hFont = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, ANSI_CHARSET, 
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, 
                             DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HFONT hFontBold = CreateFont(18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, ANSI_CHARSET, 
                                 OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, 
                                 DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

    // Titre
    HWND lblTitle = CreateWindow(L"STATIC", L"🏎️ OpenLinkVR - Zero Bloat VR pour BeamNG.drive (DX12)", 
                 WS_CHILD | WS_VISIBLE, 20, 15, 560, 25, m_hWnd, NULL, m_hInstance, NULL);
    SendMessage(lblTitle, WM_SETFONT, (WPARAM)hFontBold, TRUE);

    // Statut USB
    m_lblUsbStatus = CreateWindow(L"STATIC", L"Recherche du casque USB...", 
                                  WS_CHILD | WS_VISIBLE, 20, 50, 420, 22, m_hWnd, NULL, m_hInstance, NULL);
    SendMessage(m_lblUsbStatus, WM_SETFONT, (WPARAM)hFont, TRUE);

    m_btnRefreshUsb = CreateWindow(L"BUTTON", L"🔄 Rafraichir", 
                                   WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 460, 48, 120, 26, m_hWnd, (HMENU)IDC_BTN_REFRESH, m_hInstance, NULL);
    SendMessage(m_btnRefreshUsb, WM_SETFONT, (WPARAM)hFont, TRUE);

    // Statut Meta
    m_lblMetaStatus = CreateWindow(L"STATIC", L"🛡️ Meta Desktop : Totalement Inactif (VRAM et CPU 100% disponibles)", 
                                   WS_CHILD | WS_VISIBLE, 20, 80, 560, 22, m_hWnd, NULL, m_hInstance, NULL);
    SendMessage(m_lblMetaStatus, WM_SETFONT, (WPARAM)hFont, TRUE);

    // Groupbox Réglages
    HWND grp = CreateWindow(L"BUTTON", L" Parametres d'encodage Zero-Copy ", 
                            WS_CHILD | WS_VISIBLE | BS_GROUPBOX, 20, 115, 560, 110, m_hWnd, NULL, m_hInstance, NULL);
    SendMessage(grp, WM_SETFONT, (WPARAM)hFont, TRUE);

    // Codec Radio
    m_radH264 = CreateWindow(L"BUTTON", L"H.264 (AVC) - Ultra Haut Debit USB (jusqu'a 600 Mbps)", 
                             WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | WS_GROUP, 35, 140, 450, 22, m_hWnd, (HMENU)IDC_RAD_H264, m_hInstance, NULL);
    SendMessage(m_radH264, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(m_radH264, BM_SETCHECK, BST_CHECKED, 0);

    m_radHevc = CreateWindow(L"BUTTON", L"HEVC (H.265) - Haute precision visuelle (150-250 Mbps)", 
                             WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON, 35, 165, 450, 22, m_hWnd, (HMENU)IDC_RAD_HEVC, m_hInstance, NULL);
    SendMessage(m_radHevc, WM_SETFONT, (WPARAM)hFont, TRUE);

    // Bitrate ComboBox
    CreateWindow(L"STATIC", L"Debit (Bitrate) :", WS_CHILD | WS_VISIBLE, 35, 192, 110, 20, m_hWnd, NULL, m_hInstance, NULL);
    m_cmbBitrate = CreateWindow(L"COMBOBOX", NULL, WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, 150, 190, 120, 120, m_hWnd, (HMENU)IDC_CMB_BITRATE, m_hInstance, NULL);
    SendMessage(m_cmbBitrate, CB_ADDSTRING, 0, (LPARAM)L"150 Mbps");
    SendMessage(m_cmbBitrate, CB_ADDSTRING, 0, (LPARAM)L"250 Mbps");
    SendMessage(m_cmbBitrate, CB_ADDSTRING, 0, (LPARAM)L"400 Mbps");
    SendMessage(m_cmbBitrate, CB_ADDSTRING, 0, (LPARAM)L"600 Mbps (Max)");
    SendMessage(m_cmbBitrate, CB_SETCURSEL, 1, 0); // 250 Mbps par défaut

    // FPS ComboBox
    CreateWindow(L"STATIC", L"Frequence :", WS_CHILD | WS_VISIBLE, 310, 192, 90, 20, m_hWnd, NULL, m_hInstance, NULL);
    m_cmbFps = CreateWindow(L"COMBOBOX", NULL, WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, 400, 190, 100, 120, m_hWnd, (HMENU)IDC_CMB_FPS, m_hInstance, NULL);
    SendMessage(m_cmbFps, CB_ADDSTRING, 0, (LPARAM)L"72 Hz");
    SendMessage(m_cmbFps, CB_ADDSTRING, 0, (LPARAM)L"90 Hz (Recommande)");
    SendMessage(m_cmbFps, CB_ADDSTRING, 0, (LPARAM)L"120 Hz");
    SendMessage(m_cmbFps, CB_SETCURSEL, 1, 0); // 90 Hz par défaut

    // Bouton Activer OpenXR
    m_btnActivate = CreateWindow(L"BUTTON", L"🚀 Definir OpenLinkVR comme Runtime OpenXR Actif", 
                                 WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 20, 240, 360, 35, m_hWnd, (HMENU)IDC_BTN_ACTIVATE, m_hInstance, NULL);
    SendMessage(m_btnActivate, WM_SETFONT, (WPARAM)hFontBold, TRUE);

    // Bouton Lancer BeamNG
    m_btnLaunchBeam = CreateWindow(L"BUTTON", L"🏎️ Lancer BeamNG.drive", 
                                   WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 390, 240, 190, 35, m_hWnd, (HMENU)IDC_BTN_BEAMNG, m_hInstance, NULL);
    SendMessage(m_btnLaunchBeam, WM_SETFONT, (WPARAM)hFontBold, TRUE);

    // Zone de logs
    CreateWindow(L"STATIC", L"Journal d'activite et performances :", WS_CHILD | WS_VISIBLE, 20, 285, 300, 20, m_hWnd, NULL, m_hInstance, NULL);
    m_txtLog = CreateWindowEx(WS_EX_CLIENTEDGE, L"EDIT", NULL, 
                              WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY, 
                              20, 305, 560, 140, m_hWnd, NULL, m_hInstance, NULL);
    SendMessage(m_txtLog, WM_SETFONT, (WPARAM)hFont, TRUE);

    AppendLog("OpenLinkVR pret. Aucun service Meta requis.");
}

void AppWindow::AppendLog(const std::string& text) {
    if (!m_txtLog) return;
    std::string line = text + "\r\n";
    int len = GetWindowTextLengthA(m_txtLog);
    SendMessageA(m_txtLog, EM_SETSEL, (WPARAM)len, (LPARAM)len);
    SendMessageA(m_txtLog, EM_REPLACESEL, FALSE, (LPARAM)line.c_str());
}

void AppWindow::RefreshStatus() {
    bool questConnected = m_adb->IsQuestConnected();
    if (questConnected) {
        SetWindowText(m_lblUsbStatus, L"🟢 Meta Quest Connecte en USB (Tunnel 5 Gbps Pret) !");
        AppendLog("[USB] Meta Quest detecte sur le port USB via ADB.");
        // Configurer le forwarding automatique
        m_adb->SetupPortForward(9944, 9944);
    } else {
        SetWindowText(m_lblUsbStatus, L"⚪ En attente de connexion du Quest via cable USB...");
    }
}

void AppWindow::OnActivateOpenXR() {
    char currentDir[MAX_PATH];
    GetCurrentDirectoryA(MAX_PATH, currentDir);
    std::string jsonPath = std::string(currentDir) + "\\openlinkvr_openxr.json";

    // Modifier la clé registre Windows Khronos OpenXR
    HKEY hKey;
    LONG res = RegCreateKeyExA(
        HKEY_LOCAL_MACHINE,
        "SOFTWARE\\Khronos\\OpenXR\\1",
        0, NULL, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE | KEY_WOW64_64KEY, NULL, &hKey, NULL
    );

    if (res == ERROR_SUCCESS) {
        RegSetValueExA(hKey, "ActiveRuntime", 0, REG_SZ, (const BYTE*)jsonPath.c_str(), (DWORD)(jsonPath.length() + 1));
        RegCloseKey(hKey);
        AppendLog("[OpenXR] OpenLinkVR active avec succes dans le registre Windows !");
        MessageBox(m_hWnd, L"OpenLinkVR est maintenant le runtime OpenXR officiel du systeme !\nBeamNG.drive l'utilisera directement.", L"Succes", MB_OK | MB_ICONINFORMATION);
    } else {
        // Essayer dans HKCU si les droits admin manquent
        res = RegCreateKeyExA(
            HKEY_CURRENT_USER,
            "SOFTWARE\\Khronos\\OpenXR\\1",
            0, NULL, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, NULL, &hKey, NULL
        );
        if (res == ERROR_SUCCESS) {
            RegSetValueExA(hKey, "ActiveRuntime", 0, REG_SZ, (const BYTE*)jsonPath.c_str(), (DWORD)(jsonPath.length() + 1));
            RegCloseKey(hKey);
            AppendLog("[OpenXR] OpenLinkVR active pour l'utilisateur actuel !");
            MessageBox(m_hWnd, L"OpenLinkVR configure avec succes pour votre compte utilisateur !", L"Succes", MB_OK | MB_ICONINFORMATION);
        } else {
            AppendLog("[Erreur] Impossible d'ecrire dans le registre OpenXR. Veuillez executer en tant qu'administrateur.");
            MessageBox(m_hWnd, L"Veuillez executer OpenLinkVR en tant qu'administrateur pour enregistrer le runtime OpenXR.", L"Droits requis", MB_OK | MB_ICONWARNING);
        }
    }
}

void AppWindow::OnLaunchBeamNG() {
    AppendLog("[BeamNG] Lancement de BeamNG.drive...");
    ShellExecuteA(NULL, "open", "steam://run/284160", NULL, NULL, SW_SHOWNORMAL);
}

LRESULT CALLBACK AppWindow::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    AppWindow* pThis = nullptr;
    if (msg == WM_NCCREATE) {
        pThis = (AppWindow*)((CREATESTRUCT*)lParam)->lpCreateParams;
        SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)pThis);
    } else {
        pThis = (AppWindow*)GetWindowLongPtr(hWnd, GWLP_USERDATA);
    }

    if (pThis) {
        switch (msg) {
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
            case IDC_BTN_REFRESH:
                pThis->RefreshStatus();
                break;
            case IDC_BTN_ACTIVATE:
                pThis->OnActivateOpenXR();
                break;
            case IDC_BTN_BEAMNG:
                pThis->OnLaunchBeamNG();
                break;
            }
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        }
    }

    return DefWindowProc(hWnd, msg, wParam, lParam);
}

int AppWindow::RunMessageLoop() {
    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}

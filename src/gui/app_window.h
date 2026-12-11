#pragma once

#include <windows.h>
#include <commctrl.h>
#include <string>
#include <memory>
#include "../transport/usb_adb_manager.h"

class AppWindow {
public:
    AppWindow();
    ~AppWindow();

    bool Create(HINSTANCE hInstance, int nCmdShow);
    int RunMessageLoop();

    static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

private:
    void InitControls();
    void RefreshStatus();
    void OnActivateOpenXR();
    void OnLaunchBeamNG();
    void AppendLog(const std::string& text);

    HWND m_hWnd = nullptr;
    HINSTANCE m_hInstance = nullptr;

    HWND m_lblUsbStatus = nullptr;
    HWND m_lblMetaStatus = nullptr;
    HWND m_radH264 = nullptr;
    HWND m_radHevc = nullptr;
    HWND m_cmbFps = nullptr;
    HWND m_cmbBitrate = nullptr;
    HWND m_btnActivate = nullptr;
    HWND m_btnRefreshUsb = nullptr;
    HWND m_btnLaunchBeam = nullptr;
    HWND m_txtLog = nullptr;

    std::unique_ptr<UsbAdbManager> m_adb;
};

#include "app_window.h"

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    AppWindow app;
    if (!app.Create(hInstance, nCmdShow)) {
        return -1;
    }
    return app.RunMessageLoop();
}

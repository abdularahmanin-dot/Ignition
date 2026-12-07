#include <windows.h>
#include "MainWindow.h"

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    MainWindow mainWnd(hInstance);

    if (!mainWnd.Create(nCmdShow)) {
        return 0;
    }

    return mainWnd.RunMessageLoop();
}

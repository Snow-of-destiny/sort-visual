#include <windows.h>
#include <string.h>

#include "ui/window.h"

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow)
{
    int demo = (lpCmdLine != 0 && strstr(lpCmdLine, "--demo") != 0) ? 1 : 0;

    (void)hPrevInstance;
    return runApp(hInstance, nCmdShow, demo);
}

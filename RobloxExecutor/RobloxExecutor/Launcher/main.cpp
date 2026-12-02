#include "window.hpp"
#include <Windows.h>

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int) {
    if (!Window::Create(hInst)) {
        MessageBoxW(nullptr, L"Failed to create window.", L"RobloxExecutor", MB_ICONERROR);
        return 1;
    }
    Window::RunMessageLoop();
    return 0;
}

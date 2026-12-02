#pragma once
#include <Windows.h>
#include <string>

namespace Window {
    bool Create(HINSTANCE hInst);
    void RunMessageLoop();
    void Log(const std::wstring& line);
    void SetStatus(const std::wstring& text, COLORREF color);
}

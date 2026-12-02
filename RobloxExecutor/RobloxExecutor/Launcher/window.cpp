#include "window.hpp"
#include "embed.hpp"
#include "injector.hpp"
#include "resource.h"

#include <Windows.h>
#include <CommCtrl.h>
#include <thread>
#include <atomic>

#pragma comment(lib, "comctl32.lib")

// ── Layout ────────────────────────────────────────────────────
static constexpr int W       = 540;
static constexpr int H       = 400;
static constexpr int MARGIN  = 12;
static constexpr int BTN_H   = 34;

// ── Controls ──────────────────────────────────────────────────
static HWND g_hwnd    = nullptr;
static HWND g_log     = nullptr;
static HWND g_status  = nullptr;
static HWND g_btnInj  = nullptr;
static HWND g_btnAtt  = nullptr;
static HWND g_prog    = nullptr;

static HFONT g_fontUI  = nullptr;
static HFONT g_fontLog = nullptr;

static std::atomic<bool> g_working{ false };

// WM_APP messages for thread-safe UI updates
#define WM_LOG_LINE  (WM_APP + 1)   // lParam = new std::wstring*
#define WM_SET_STAT  (WM_APP + 2)   // wParam = COLORREF, lParam = new std::wstring*

// ── Status data ───────────────────────────────────────────────
struct StatusData { std::wstring text; COLORREF color; };
static StatusData g_stat{ L"Idle", RGB(140, 140, 140) };

// ── Helpers ───────────────────────────────────────────────────
static std::wstring Timestamp() {
    SYSTEMTIME st{};
    GetLocalTime(&st);
    wchar_t buf[16];
    swprintf_s(buf, L"%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);
    return buf;
}

static void AppendLog(const std::wstring& line) {
    std::wstring full = L"[" + Timestamp() + L"]  " + line + L"\r\n";
    int len = GetWindowTextLengthW(g_log);
    SendMessageW(g_log, EM_SETSEL, (WPARAM)len, (LPARAM)len);
    SendMessageW(g_log, EM_REPLACESEL, FALSE, (LPARAM)full.c_str());
    SendMessageW(g_log, EM_SCROLL, SB_BOTTOM, 0);
}

void Window::Log(const std::wstring& line) {
    PostMessageW(g_hwnd, WM_LOG_LINE, 0,
        (LPARAM)new std::wstring(line));
}

void Window::SetStatus(const std::wstring& text, COLORREF color) {
    PostMessageW(g_hwnd, WM_SET_STAT,
        (WPARAM)color, (LPARAM)new std::wstring(text));
}

// ── Status panel paint ────────────────────────────────────────
static void PaintStatus(HWND hw) {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(hw, &ps);
    RECT rc; GetClientRect(hw, &rc);

    HBRUSH bg = CreateSolidBrush(RGB(28, 28, 32));
    FillRect(dc, &rc, bg);
    DeleteObject(bg);

    // Colored dot
    HBRUSH dot = CreateSolidBrush(g_stat.color);
    RECT dr{ rc.left + 8, rc.top + 8, rc.left + 20, rc.top + 20 };
    FillRect(dc, &dr, dot);
    DeleteObject(dot);

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(215, 215, 215));
    SelectObject(dc, g_fontUI);
    RECT tr{ rc.left + 28, rc.top + 3, rc.right - 4, rc.bottom };
    DrawTextW(dc, g_stat.text.c_str(), -1, &tr,
        DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    EndPaint(hw, &ps);
}

static LRESULT CALLBACK StatusSubclass(HWND hw, UINT msg,
    WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg == WM_PAINT) { PaintStatus(hw); return 0; }
    return DefSubclassProc(hw, msg, wp, lp);
}

// ── Worker threads ────────────────────────────────────────────
static void WorkerInject(bool wait_for_process) {
    g_working = true;
    EnableWindow(g_btnInj, FALSE);
    EnableWindow(g_btnAtt, FALSE);
    SendMessageW(g_prog, PBM_SETMARQUEE, TRUE, 50);

    Window::SetStatus(L"Extracting payload\u2026", RGB(200, 180, 0));
    Window::Log(L"Extracting embedded DLL\u2026");

    std::wstring dll = Embed::ExtractPayload();
    if (dll.empty()) {
        Window::Log(L"[ERR] Failed to write DLL to temp folder.");
        Window::SetStatus(L"Extract failed", RGB(210, 50, 50));
        goto done;
    }
    Window::Log(L"DLL -> " + dll);

    {
        DWORD pid = 0;

        if (wait_for_process) {
            Window::SetStatus(L"Waiting for Roblox\u2026", RGB(200, 180, 0));
            for (int i = 0; i < 60 && !pid; ++i) {
                pid = Injector::FindProcessId(L"RobloxPlayerBeta.exe");
                if (!pid) Sleep(1000);
            }
        } else {
            pid = Injector::FindProcessId(L"RobloxPlayerBeta.exe");
        }

        if (!pid) {
            Window::Log(L"[ERR] RobloxPlayerBeta.exe not found.");
            Window::SetStatus(L"Process not found", RGB(210, 50, 50));
            goto done;
        }

        Window::Log(L"Found RobloxPlayerBeta.exe  PID=" + std::to_wstring(pid));
        Window::SetStatus(L"Injecting\u2026", RGB(200, 180, 0));

        auto r = Injector::Inject(pid, dll);
        Window::Log(r.message);

        if (r.success)
            Window::SetStatus(L"Injected \u2713  Press INSERT in-game", RGB(50, 200, 80));
        else
            Window::SetStatus(L"Failed  err=" + std::to_wstring(r.error_code),
                RGB(210, 50, 50));
    }

done:
    SendMessageW(g_prog, PBM_SETMARQUEE, FALSE, 0);
    EnableWindow(g_btnInj, TRUE);
    EnableWindow(g_btnAtt, TRUE);
    g_working = false;
}

// ── WndProc ───────────────────────────────────────────────────
static LRESULT CALLBACK WndProc(HWND hw, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {

    case WM_CREATE: {
        SetClassLongPtrW(hw, GCLP_HBRBACKGROUND,
            (LONG_PTR)CreateSolidBrush(RGB(22, 22, 26)));

        g_fontUI = CreateFontW(16, 0, 0, 0, FW_NORMAL, 0, 0, 0,
            DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
        g_fontLog = CreateFontW(13, 0, 0, 0, FW_NORMAL, 0, 0, 0,
            DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Consolas");

        // Title
        HWND title = CreateWindowExW(0, L"STATIC", L"RobloxExecutor",
            WS_CHILD | WS_VISIBLE | SS_CENTER,
            0, 10, W, 30, hw, nullptr, nullptr, nullptr);
        HFONT bigFont = CreateFontW(24, 0, 0, 0, FW_BOLD, 0, 0, 0,
            DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
        SendMessageW(title, WM_SETFONT, (WPARAM)bigFont, TRUE);

        // Subtitle
        HWND sub = CreateWindowExW(0, L"STATIC",
            L"Open Roblox first, then click Attach  \u2014  or click Inject to auto-wait",
            WS_CHILD | WS_VISIBLE | SS_CENTER,
            0, 40, W, 18, hw, nullptr, nullptr, nullptr);
        HFONT smallFont = CreateFontW(13, 0, 0, 0, FW_NORMAL, 0, 0, 0,
            DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
        SendMessageW(sub, WM_SETFONT, (WPARAM)smallFont, TRUE);

        // Buttons
        g_btnAtt = CreateWindowExW(0, L"BUTTON", L"Attach Now",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            MARGIN, 68, 180, BTN_H,
            hw, (HMENU)(UINT_PTR)IDC_BTN_ATT, nullptr, nullptr);
        SendMessageW(g_btnAtt, WM_SETFONT, (WPARAM)g_fontUI, TRUE);

        g_btnInj = CreateWindowExW(0, L"BUTTON", L"Inject (wait for Roblox)",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            MARGIN + 192, 68, 220, BTN_H,
            hw, (HMENU)(UINT_PTR)IDC_BTN_INJ, nullptr, nullptr);
        SendMessageW(g_btnInj, WM_SETFONT, (WPARAM)g_fontUI, TRUE);

        // Log
        g_log = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", nullptr,
            WS_CHILD | WS_VISIBLE | WS_VSCROLL |
            ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
            MARGIN, 114, W - MARGIN * 2, H - 188,
            hw, (HMENU)(UINT_PTR)IDC_LOG, nullptr, nullptr);
        SendMessageW(g_log, WM_SETFONT, (WPARAM)g_fontLog, TRUE);

        // Progress bar
        g_prog = CreateWindowExW(0, PROGRESS_CLASSW, nullptr,
            WS_CHILD | WS_VISIBLE | PBS_MARQUEE | PBS_SMOOTH,
            MARGIN, H - 70, W - MARGIN * 2, 6,
            hw, (HMENU)(UINT_PTR)IDC_PROGRESS, nullptr, nullptr);

        // Status bar
        g_status = CreateWindowExW(0, L"STATIC", nullptr,
            WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
            MARGIN, H - 58, W - MARGIN * 2, 34,
            hw, (HMENU)(UINT_PTR)IDC_STATUS, nullptr, nullptr);
        SetWindowSubclass(g_status, StatusSubclass, 1, 0);

        Window::Log(L"Ready.");
        return 0;
    }

    case WM_COMMAND:
        if (!g_working) {
            if (LOWORD(wp) == IDC_BTN_ATT)
                std::thread(WorkerInject, false).detach();
            if (LOWORD(wp) == IDC_BTN_INJ)
                std::thread(WorkerInject, true).detach();
        }
        return 0;

    case WM_LOG_LINE: {
        auto* s = reinterpret_cast<std::wstring*>(lp);
        AppendLog(*s);
        delete s;
        return 0;
    }

    case WM_SET_STAT: {
        auto* s = reinterpret_cast<std::wstring*>(lp);
        g_stat = { *s, (COLORREF)wp };
        delete s;
        InvalidateRect(g_status, nullptr, FALSE);
        return 0;
    }

    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT: {
        HDC dc = (HDC)wp;
        SetTextColor(dc, RGB(205, 205, 205));
        SetBkColor(dc, RGB(30, 30, 34));
        static HBRUSH editBg = CreateSolidBrush(RGB(30, 30, 34));
        return (LRESULT)editBg;
    }

    case WM_DESTROY:
        if (g_fontUI)  DeleteObject(g_fontUI);
        if (g_fontLog) DeleteObject(g_fontLog);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hw, msg, wp, lp);
}

// ── Public ────────────────────────────────────────────────────
bool Window::Create(HINSTANCE hInst) {
    INITCOMMONCONTROLSEX ice{ sizeof(ice),
        ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&ice);

    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"RbxExec";

    if (!RegisterClassExW(&wc)) return false;

    g_hwnd = CreateWindowExW(WS_EX_APPWINDOW,
        L"RbxExec", L"RobloxExecutor",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, W, H,
        nullptr, nullptr, hInst, nullptr);

    if (!g_hwnd) return false;
    ShowWindow(g_hwnd, SW_SHOW);
    UpdateWindow(g_hwnd);
    return true;
}

void Window::RunMessageLoop() {
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

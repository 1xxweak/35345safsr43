#include "ui.hpp"
#include "../Payload/executor.hpp"

#include "imgui/imgui.h"
#include "imgui/backends/imgui_impl_win32.h"
#include "imgui/backends/imgui_impl_dx11.h"

#include <Windows.h>
#include <array>
#include <string>

static ID3D11Device*        g_dev   = nullptr;
static ID3D11DeviceContext* g_ctx   = nullptr;
static HWND                 g_hwnd  = nullptr;
static bool                 g_init  = false;
static bool                 g_show  = true;

static std::array<char, 65536> g_buf{};

using fn_WndProc = LRESULT(CALLBACK*)(HWND, UINT, WPARAM, LPARAM);
static fn_WndProc g_oWndProc = nullptr;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND,UINT,WPARAM,LPARAM);

static LRESULT CALLBACK hkWndProc(HWND hw, UINT msg, WPARAM wp, LPARAM lp) {
    if (g_show && ImGui_ImplWin32_WndProcHandler(hw, msg, wp, lp)) return TRUE;
    return CallWindowProcW(g_oWndProc, hw, msg, wp, lp);
}

void UI::Init(IDXGISwapChain* chain, ID3D11Device* dev, ID3D11DeviceContext* ctx) {
    g_dev = dev; g_ctx = ctx;
    DXGI_SWAP_CHAIN_DESC sd{}; chain->GetDesc(&sd);
    g_hwnd = sd.OutputWindow;

    g_oWndProc = (fn_WndProc)SetWindowLongPtrW(g_hwnd, GWLP_WNDPROC,
        (LONG_PTR)hkWndProc);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    ImGui::StyleColorsDark();
    ImGui_ImplWin32_Init(g_hwnd);
    ImGui_ImplDX11_Init(dev, ctx);
    g_buf.fill(0);
    g_init = true;
}

void UI::Render() {
    if (!g_init) return;
    if (GetAsyncKeyState(VK_INSERT) & 1) g_show = !g_show;

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    if (g_show) {
        ImGui::SetNextWindowSize({ 620, 460 }, ImGuiCond_Once);
        ImGui::Begin("RobloxExecutor  [INSERT to toggle]", &g_show);

        ImGui::InputTextMultiline("##s", g_buf.data(), g_buf.size(),
            { -1.f, 350.f }, ImGuiInputTextFlags_AllowTabInput);

        if (ImGui::Button("Execute", { 110, 30 }))
            if (g_buf[0]) Executor::Submit(std::string(g_buf.data()));

        ImGui::SameLine();
        if (ImGui::Button("Clear", { 80, 30 })) g_buf.fill(0);

        const char* err = Executor::LastError();
        if (err && err[0])
            ImGui::TextColored({ 1.f, 0.3f, 0.3f, 1.f }, "Error: %s", err);
        else
            ImGui::TextColored({ 0.3f, 1.f, 0.4f, 1.f }, "Ready");

        ImGui::End();
    }

    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

void UI::Shutdown() {
    if (!g_init) return;
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    if (g_oWndProc)
        SetWindowLongPtrW(g_hwnd, GWLP_WNDPROC, (LONG_PTR)g_oWndProc);
    g_init = false;
}

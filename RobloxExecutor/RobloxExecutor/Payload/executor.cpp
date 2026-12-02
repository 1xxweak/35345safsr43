#include "executor.hpp"
#include "luau_bypass.hpp"
#include "scheduler.hpp"
#include "../UI/ui.hpp"

#include <Windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <MinHook.h>
#include <cstring>

using fn_Present = HRESULT(WINAPI*)(IDXGISwapChain*, UINT, UINT);
static fn_Present g_oPresent = nullptr;
static char       g_lastErr[512] = {};

static HRESULT WINAPI hkPresent(IDXGISwapChain* chain, UINT sync, UINT flags) {
    static bool s_init = false;
    if (!s_init) {
        s_init = true;
        ID3D11Device* dev = nullptr;
        chain->GetDevice(__uuidof(ID3D11Device), (void**)&dev);
        if (dev) {
            ID3D11DeviceContext* ctx = nullptr;
            dev->GetImmediateContext(&ctx);
            UI::Init(chain, dev, ctx);
            dev->Release();
            if (ctx) ctx->Release();
        }
        LuauBypass::Init();
    }

    if (LuauBypass::IsReady()) {
        std::string script;
        while (Scheduler::Pop(script)) {
            std::string err;
            if (!LuauBypass::Execute(script, err))
                strncpy_s(g_lastErr, err.c_str(), sizeof(g_lastErr) - 1);
            else
                g_lastErr[0] = '\0';
        }
    }

    UI::Render();
    return g_oPresent(chain, sync, flags);
}

static bool HookPresent() {
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount        = 1;
    sd.BufferDesc.Format  = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage        = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow       = GetDesktopWindow();
    sd.SampleDesc.Count   = 1;
    sd.Windowed           = TRUE;
    sd.SwapEffect         = DXGI_SWAP_EFFECT_DISCARD;

    ID3D11Device* dev = nullptr; ID3D11DeviceContext* ctx = nullptr;
    IDXGISwapChain* chain = nullptr; D3D_FEATURE_LEVEL fl;

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION,
        &sd, &chain, &dev, &fl, &ctx);
    if (FAILED(hr)) return false;

    void** vtable = *(void***)chain;
    void*  present = vtable[8];
    chain->Release(); dev->Release(); ctx->Release();

    MH_Initialize();
    if (MH_CreateHook(present, &hkPresent, (void**)&g_oPresent) != MH_OK)
        return false;
    return MH_EnableHook(present) == MH_OK;
}

bool Executor::Init()  { return HookPresent(); }
void Executor::Shutdown() {
    MH_DisableHook(MH_ALL_HOOKS);
    MH_Uninitialize();
    UI::Shutdown();
    Scheduler::Clear();
}
void Executor::Submit(const std::string& s) { Scheduler::Push(s); }
const char* Executor::LastError() { return g_lastErr; }

#pragma once
#include <d3d11.h>
#include <dxgi.h>

namespace UI {
    void Init(IDXGISwapChain* chain, ID3D11Device* dev, ID3D11DeviceContext* ctx);
    void Render();
    void Shutdown();
}

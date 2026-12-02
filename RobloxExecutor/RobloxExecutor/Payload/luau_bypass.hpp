#pragma once
#include <Windows.h>
#include <cstdint>
#include <string>

// ─────────────────────────────────────────────────────────────
//  FILL THESE before building.  All values are RVAs from
//  RobloxPlayerBeta.exe base.  Set 0 = "not found yet".
// ─────────────────────────────────────────────────────────────
namespace Offsets {
    constexpr uintptr_t kRLuaState       = 0; // UNSET — global lua_State*
    constexpr uintptr_t kLuaLLoadBuffer  = 0; // UNSET — luaL_loadbuffer
    constexpr uintptr_t kLuaPCall        = 0; // UNSET — lua_pcall
    constexpr uintptr_t kLuaGetField     = 0; // UNSET — lua_getfield
    constexpr uintptr_t kLuaSetTop       = 0; // UNSET — lua_settop / lua_pop
}

namespace LuauBypass {
    bool Init();
    bool IsReady();
    bool Execute(const std::string& script, std::string& err_out);
}

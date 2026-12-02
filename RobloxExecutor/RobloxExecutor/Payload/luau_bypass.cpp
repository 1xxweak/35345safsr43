#include "luau_bypass.hpp"

struct lua_State;
using fn_luaL_loadbuffer = int(__cdecl*)(lua_State*, const char*, size_t, const char*);
using fn_lua_pcall       = int(__cdecl*)(lua_State*, int, int, int);
using fn_lua_getfield    = void(__cdecl*)(lua_State*, int, const char*);
using fn_lua_settop      = void(__cdecl*)(lua_State*, int);

static uintptr_t          g_base            = 0;
static lua_State**        g_pState          = nullptr;
static fn_luaL_loadbuffer g_luaL_loadbuffer = nullptr;
static fn_lua_pcall       g_lua_pcall       = nullptr;
static fn_lua_getfield    g_lua_getfield    = nullptr;
static fn_lua_settop      g_lua_settop      = nullptr;
static bool               g_ready           = false;

static uintptr_t Rva(uintptr_t rva) { return g_base + rva; }

bool LuauBypass::Init() {
    g_base = (uintptr_t)GetModuleHandleW(L"RobloxPlayerBeta.exe");
    if (!g_base) return false;

    if (!Offsets::kRLuaState || !Offsets::kLuaLLoadBuffer ||
        !Offsets::kLuaPCall  || !Offsets::kLuaGetField    ||
        !Offsets::kLuaSetTop) {
        OutputDebugStringA("[Executor] One or more Luau offsets are UNSET");
        return false;
    }

    g_pState          = (lua_State**)Rva(Offsets::kRLuaState);
    g_luaL_loadbuffer = (fn_luaL_loadbuffer)Rva(Offsets::kLuaLLoadBuffer);
    g_lua_pcall       = (fn_lua_pcall)Rva(Offsets::kLuaPCall);
    g_lua_getfield    = (fn_lua_getfield)Rva(Offsets::kLuaGetField);
    g_lua_settop      = (fn_lua_settop)Rva(Offsets::kLuaSetTop);

    g_ready = true;
    return true;
}

bool LuauBypass::IsReady() { return g_ready; }

bool LuauBypass::Execute(const std::string& script, std::string& err_out) {
    if (!g_ready) { err_out = "not initialised"; return false; }

    lua_State* L = *g_pState;
    if (!L) { err_out = "lua_State is null"; return false; }

    int load_res = g_luaL_loadbuffer(
        L, script.c_str(), script.size(), "executor");
    if (load_res != 0) {
        err_out = "load error code=" + std::to_string(load_res);
        g_lua_settop(L, -2);
        return false;
    }

    int call_res = g_lua_pcall(L, 0, 0, 0);
    if (call_res != 0) {
        err_out = "pcall error code=" + std::to_string(call_res);
        g_lua_settop(L, -2);
        return false;
    }
    return true;
}

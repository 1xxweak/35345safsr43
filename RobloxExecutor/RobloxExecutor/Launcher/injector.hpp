#pragma once
#include <Windows.h>
#include <TlHelp32.h>
#include <filesystem>
#include <string>

namespace Injector {

struct Result { bool success; DWORD error_code; std::wstring message; };

inline DWORD FindProcessId(const std::wstring& name) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe{ .dwSize = sizeof(pe) };
    DWORD pid = 0;
    if (Process32FirstW(snap, &pe))
        do {
            if (_wcsicmp(pe.szExeFile, name.c_str()) == 0)
            { pid = pe.th32ProcessID; break; }
        } while (Process32NextW(snap, &pe));
    CloseHandle(snap);
    return pid;
}

inline bool AlreadyInjected(DWORD pid, const std::wstring& dll_name) {
    HANDLE snap = CreateToolhelp32Snapshot(
        TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snap == INVALID_HANDLE_VALUE) return false;
    MODULEENTRY32W me{ .dwSize = sizeof(me) };
    bool found = false;
    if (Module32FirstW(snap, &me))
        do {
            if (_wcsicmp(me.szModule, dll_name.c_str()) == 0)
            { found = true; break; }
        } while (Module32NextW(snap, &me));
    CloseHandle(snap);
    return found;
}

inline Result Inject(DWORD pid, const std::filesystem::path& dll) {
    if (!std::filesystem::exists(dll))
        return { false, 0, L"DLL file not found" };

    std::wstring abs = std::filesystem::absolute(dll).wstring();
    std::wstring name = dll.filename().wstring();

    if (AlreadyInjected(pid, name))
        return { false, 0, L"Already injected into this process" };

    HANDLE proc = OpenProcess(
        PROCESS_CREATE_THREAD | PROCESS_VM_OPERATION |
        PROCESS_VM_WRITE | PROCESS_VM_READ, FALSE, pid);
    if (!proc) return { false, GetLastError(), L"OpenProcess failed" };

    size_t bytes = (abs.size() + 1) * sizeof(wchar_t);
    void* remote = VirtualAllocEx(proc, nullptr, bytes,
        MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remote) {
        CloseHandle(proc);
        return { false, GetLastError(), L"VirtualAllocEx failed" };
    }

    WriteProcessMemory(proc, remote, abs.c_str(), bytes, nullptr);

    FARPROC ll = GetProcAddress(
        GetModuleHandleW(L"kernel32.dll"), "LoadLibraryW");
    HANDLE t = CreateRemoteThread(proc, nullptr, 0,
        (LPTHREAD_START_ROUTINE)ll, remote, 0, nullptr);
    if (!t) {
        VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
        CloseHandle(proc);
        return { false, GetLastError(), L"CreateRemoteThread failed" };
    }

    WaitForSingleObject(t, 10000);
    DWORD exit_code = 0;
    GetExitCodeThread(t, &exit_code);
    CloseHandle(t);
    VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
    CloseHandle(proc);

    if (!exit_code)
        return { false, 0, L"LoadLibraryW returned NULL in target" };
    return { true, 0, L"Injected successfully" };
}

} // namespace Injector

#include "executor.hpp"
#include <Windows.h>
#include <thread>

static void WorkerThread() {
    Sleep(2000); // let D3D device settle
    Executor::Init();
}

BOOL APIENTRY DllMain(HMODULE hmod, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hmod);
        std::thread(WorkerThread).detach();
    }
    if (reason == DLL_PROCESS_DETACH)
        Executor::Shutdown();
    return TRUE;
}

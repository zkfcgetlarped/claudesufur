// sulfur_rob – DLL entry point
// Inject into Sulfur (GameAssembly.dll present process) via any standard injector.
#include <Windows.h>
#include <MinHook.h>
#include "hooks.hpp"
#include "overlay.hpp"

static DWORD WINAPI MainThread(LPVOID)
{
    char err[256]{};

    // 1. Hook BecomeRobberInputUpdater::Update (needs MH_Initialize first).
    if (!InitHooks(err, sizeof err)) {
        MessageBoxA(nullptr, err, "sulfur_rob – hook init failed", MB_ICONERROR);
        return 1;
    }

    // 2. Hook IDXGISwapChain::Present for ImGui overlay.
    //    MH_Initialize was already called inside InitHooks; Present hook
    //    just calls MH_CreateHook + MH_EnableHook on its own target.
    if (!InitPresent(err, sizeof err)) {
        TeardownHooks();
        MessageBoxA(nullptr, err, "sulfur_rob – present hook failed", MB_ICONERROR);
        return 1;
    }

    return 0;
}

BOOL APIENTRY DllMain(HMODULE hMod, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(hMod);
        CloseHandle(CreateThread(nullptr, 0, MainThread, nullptr, 0, nullptr));
    }
    else if (reason == DLL_PROCESS_DETACH)
    {
        TeardownOverlay();
        TeardownHooks();
        // We intentionally do NOT FreeLibrary ourselves here.
        // MinHook's trampoline code is in memory we allocated; freeing
        // ourselves while the game thread may be mid-trampoline is a crash.
        // Stay resident until process exits.
    }
    return TRUE;
}

#pragma once
#include <Windows.h>
#include <MinHook.h>
#include <cstdint>
#include <atomic>
#include "config.hpp"
#include "memory.hpp"

// ── State shared between hook and overlay ───────────────────
inline std::atomic<bool> g_AutoRob   { false };
inline std::atomic<bool> g_MaxAuth   { false };

// ── Resolved runtime addresses (populated in InitHooks) ─────
inline uintptr_t g_GameAssembly = 0;
inline size_t    g_GameAssemblySize = 0;

// ── Function pointer typedefs ────────────────────────────────
// BecomeRobberInputUpdater::Update(BecomeRobberInputUpdater* this)
using fn_Update = void(__fastcall*)(void*);

// RobberAuthorityModel::set_Points(RobberAuthorityModel* this, int value)
using fn_SetPoints = void(__fastcall*)(void*, int);

// ── Trampoline pointers (original functions) ─────────────────
inline fn_Update    orig_BecomeRobberInputUpdater_Update = nullptr;
inline fn_SetPoints orig_RobAuthorityModel_set_Points    = nullptr;

// ── Helpers to reach fields from managed object pointers ─────

// Given a BecomeRobberInputUpdater* (managed obj ptr),
// return pointer to its _becomeRobberInputModel (InputHoldModel*).
inline void* GetInputHoldModel(void* updater)
{
    if (!updater) return nullptr;
    // Field at offset 0x18 is an object reference (pointer to managed heap object)
    return *reinterpret_cast<void**>(
        reinterpret_cast<uintptr_t>(updater) + OFF_BecomeRobberInputUpdater__becomeRobberInputModel);
}

// Set InputHoldModel._IsActive_k__BackingField (bool at offset 0x14).
inline void ForceInputHoldModelActive(void* holdModel, bool active)
{
    if (!holdModel) return;
    *reinterpret_cast<bool*>(
        reinterpret_cast<uintptr_t>(holdModel) + OFF_InputHoldModel__isActive) = active;
}

// ── Hook: BecomeRobberInputUpdater::Update ───────────────────
// Called every frame by the game's updater loop.
// When g_AutoRob is true we force IsActive=true before the
// original runs, so its internal SendMessage() fires.
void __fastcall hk_BecomeRobberInputUpdater_Update(void* self)
{
    if (g_AutoRob.load(std::memory_order_relaxed))
    {
        void* hold = GetInputHoldModel(self);
        if (hold)
            ForceInputHoldModelActive(hold, true);
    }
    orig_BecomeRobberInputUpdater_Update(self);
}

// ── Helpers for Max Authority ────────────────────────────────
// RobberAuthorityModel._points is a managed PrimitiveData<int>*.
// Its backing _value lives at heap offset OFF_PrimitiveData_int__value (0x18).
// We call the setter (which also updates the Changed event) rather than
// writing the backing field raw, to keep internal state consistent.

// We'll call set_Points through the original pointer; cache it here.
inline fn_SetPoints g_fpSetPoints = nullptr;

inline void SetAuthorityToMax(void* authorityModel)
{
    if (!authorityModel || !g_fpSetPoints) return;

    // Read _maxPoints (int at offset 0x18 on the model object itself).
    int maxPts = *reinterpret_cast<int*>(
        reinterpret_cast<uintptr_t>(authorityModel) + OFF_RobberAuthorityModel__maxPoints);

    // Plausibility check: reject zero or absurdly large values.
    if (maxPts <= 0 || maxPts > 100000) return;

    g_fpSetPoints(authorityModel, maxPts);
}

// ── Init / Teardown ──────────────────────────────────────────
// Returns false and sets errOut on failure.
bool InitHooks(char* errOut, size_t errLen)
{
    // 1. Resolve module.
    HMODULE hMod = GetModuleHandleA("GameAssembly.dll");
    if (!hMod) { snprintf(errOut, errLen, "GameAssembly.dll not found"); return false; }
    g_GameAssembly     = reinterpret_cast<uintptr_t>(hMod);
    g_GameAssemblySize = GetModuleImageSize(g_GameAssembly);

    // 2. Compute runtime VAs from dump VAs.
    auto RT = [](uintptr_t dumpVA) -> uintptr_t {
        return DumpToRuntime(dumpVA, IL2CPP_DUMP_BASE, g_GameAssembly);
    };

    uintptr_t rva_Update    = RT(DUMP_BecomeRobberInputUpdater_Update);
    uintptr_t rva_SetPoints = RT(DUMP_RobAuthorityModel_set_Points_FIXED);

    // 3. Validate both addresses sit inside GameAssembly's image.
    if (!IsInModule(rva_Update, g_GameAssembly, g_GameAssemblySize)) {
        snprintf(errOut, errLen, "BecomeRobberInputUpdater::Update VA 0x%llX outside GameAssembly", rva_Update);
        return false;
    }
    if (!IsInModule(rva_SetPoints, g_GameAssembly, g_GameAssemblySize)) {
        snprintf(errOut, errLen, "RobberAuthorityModel::set_Points VA 0x%llX outside GameAssembly", rva_SetPoints);
        return false;
    }

    // 4. Cache the unhooked set_Points pointer for direct calls.
    g_fpSetPoints = reinterpret_cast<fn_SetPoints>(rva_SetPoints);

    // 5. Init MinHook.
    if (MH_Initialize() != MH_OK) {
        snprintf(errOut, errLen, "MH_Initialize failed");
        return false;
    }

    // 6. Create hook on BecomeRobberInputUpdater::Update.
    if (MH_CreateHook(
            reinterpret_cast<void*>(rva_Update),
            reinterpret_cast<void*>(&hk_BecomeRobberInputUpdater_Update),
            reinterpret_cast<void**>(&orig_BecomeRobberInputUpdater_Update)) != MH_OK)
    {
        snprintf(errOut, errLen, "MH_CreateHook failed for Update");
        MH_Uninitialize();
        return false;
    }

    // 7. Enable all hooks.
    if (MH_EnableHook(MH_ALL_HOOKS) != MH_OK) {
        snprintf(errOut, errLen, "MH_EnableHook failed");
        MH_Uninitialize();
        return false;
    }

    return true;
}

// Call on DLL_PROCESS_DETACH.
// We stay loaded rather than unloading if hooks may still be in-flight;
// MH_DisableHook + MH_RemoveHook + MH_Uninitialize is safe here because
// the game's updater thread is still running but MinHook's trampoline
// keeps the original bytes intact until after disable.
void TeardownHooks()
{
    MH_DisableHook(MH_ALL_HOOKS);
    MH_RemoveHook(MH_ALL_HOOKS);
    MH_Uninitialize();
}

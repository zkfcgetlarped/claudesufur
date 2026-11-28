#pragma once
#include <cstdint>

// ============================================================
//  Sulfur – Rob Run Cheat  |  build: il2cpp.cs dump
//  All dump VAs are from this exact GameAssembly.dll build.
//  runtimeVA = dumpVA - IL2CPP_DUMP_BASE + g_GameAssembly
// ============================================================

// Dump image base (il2cpp standard for x64 Windows builds)
inline constexpr uintptr_t IL2CPP_DUMP_BASE = 0x180000000ULL;

// ── BecomeRobberInputUpdater ─────────────────────────────────
// Source: il2cpp.cs TypeDefIndex 7238
inline constexpr uintptr_t DUMP_BecomeRobberInputUpdater_Update      = 0x180A730B0ULL;
inline constexpr uintptr_t DUMP_BecomeRobberInputUpdater_SendMessage  = 0x180A73000ULL;

// ── InputHoldModel ───────────────────────────────────────────
// Source: il2cpp.cs TypeDefIndex 26939
//   _IsActive_k__BackingField  field offset 0x14
//   IsActive setter VA
inline constexpr uintptr_t DUMP_InputHoldModel_IsActive_set           = 0x1808564E0ULL;
inline constexpr uintptr_t OFF_InputHoldModel__isActive               = 0x14;  // bool, field offset

// ── BecomeRobberInputUpdater fields ──────────────────────────
//   _becomeRobberInputModel  offset 0x18  (InputHoldModel*)
//   _isRequest               offset 0x28  (bool)
inline constexpr uintptr_t OFF_BecomeRobberInputUpdater__becomeRobberInputModel = 0x18;
inline constexpr uintptr_t OFF_BecomeRobberInputUpdater__isRequest               = 0x28;

// ── RobberAuthorityModel ─────────────────────────────────────
// Source: il2cpp.cs TypeDefIndex 3536
//   _points   offset 0x10  (IPrimitiveData<int>* → PrimitiveData<int>)
//   _maxPoints offset 0x18  (int)
inline constexpr uintptr_t DUMP_RobberAuthorityModel_set_Points       = 0x180848E800ULL; // NOTE: recalc below
// Corrected:
inline constexpr uintptr_t DUMP_RobAuthorityModel_set_Points_FIXED    = 0x1848E4800ULL;
inline constexpr uintptr_t DUMP_RobAuthorityModel_get_Level            = 0x1848E4680ULL;
inline constexpr uintptr_t DUMP_RobAuthorityModel_SetStartPoints       = 0x1848E4A90ULL;
inline constexpr uintptr_t OFF_RobberAuthorityModel__points            = 0x10;  // IPrimitiveData<int>*
inline constexpr uintptr_t OFF_RobberAuthorityModel__maxPoints         = 0x18;  // int

// ── BasePrimitiveData<int> backing value ─────────────────────
// BasePrimitiveData<T> (TypeDefIndex 34585):
//   _serializer  → first field (pointer, 0x10 from obj header on heap)
//   _value       → second field
// Generic layout on heap (il2cpp managed object):
//   0x00  vtable*
//   0x08  monitor
//   0x10  _serializer  (ptr)
//   0x18  _value       (T = int → 4 bytes)
//   0x1C  Changed      (delegate ptr)
// So _value for PrimitiveData<int> is at heap offset 0x18
inline constexpr uintptr_t OFF_PrimitiveData_int__value                = 0x18;

// ── BecomeRobberModel ────────────────────────────────────────
// Source: il2cpp.cs TypeDefIndex 4269
//   _ts                      offset 0x10  (IPrimitiveData<long>*)
//   _mutuallyExclusiveProcess offset 0x18
//   _process                 offset 0x20
inline constexpr uintptr_t DUMP_BecomeRobberModel_Start               = 0x1849E3B70ULL;
inline constexpr uintptr_t DUMP_BecomeRobberModel_Stop                = 0x1849E3C40ULL;

// ── BecomeRobberInputUpdater._battleEntitiesModel ───────────
// offset 0x10  (IBattleEntitiesModel*)
inline constexpr uintptr_t OFF_BecomeRobberInputUpdater__battleEntities = 0x10;

// ============================================================
//  Hotkeys (virtual key codes)
// ============================================================
inline constexpr int VK_ROB_TOGGLE  = VK_F5;   // toggle Auto Rob
inline constexpr int VK_AUTH_TOGGLE = VK_F6;   // toggle Max Authority
inline constexpr int VK_MENU_TOGGLE = VK_INSERT; // show/hide ImGui overlay

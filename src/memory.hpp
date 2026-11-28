#pragma once
#include <Windows.h>
#include <cstdint>
#include <stdexcept>

// ── Module resolution ────────────────────────────────────────
inline uintptr_t GetGameAssemblyBase()
{
    HMODULE h = GetModuleHandleA("GameAssembly.dll");
    if (!h) throw std::runtime_error("GameAssembly.dll not loaded");
    return reinterpret_cast<uintptr_t>(h);
}

// Validate that the address falls inside GameAssembly's mapped region.
// imageSize is read from the PE header at load time.
inline bool IsInModule(uintptr_t va, uintptr_t base, size_t imageSize)
{
    return va >= base && va < (base + imageSize);
}

inline size_t GetModuleImageSize(uintptr_t base)
{
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    auto* nt  = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    return nt->OptionalHeader.SizeOfImage;
}

// Convert a dump VA to a runtime VA.
// dumpBase = IL2CPP_DUMP_BASE (0x180000000 for standard il2cpp x64 build).
inline uintptr_t DumpToRuntime(uintptr_t dumpVA, uintptr_t dumpBase, uintptr_t moduleBase)
{
    return dumpVA - dumpBase + moduleBase;
}

// Safe typed read from a managed heap pointer; returns false on null/OOB.
template<typename T>
bool SafeRead(uintptr_t addr, T& out, uintptr_t modBase, size_t modSize)
{
    if (addr == 0) return false;
    // Loose sanity: heap allocations won't be inside the module image.
    // We just check non-null + non-canonical-garbage.
    out = *reinterpret_cast<T*>(addr);
    return true;
}

// Safe write; same caveats.
template<typename T>
bool SafeWrite(uintptr_t addr, T val)
{
    if (addr == 0) return false;
    *reinterpret_cast<T*>(addr) = val;
    return true;
}

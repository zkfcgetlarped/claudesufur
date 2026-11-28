#pragma once
#include <Windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <MinHook.h>
#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>
#include "config.hpp"
#include "hooks.hpp"

// ── DXGI Present hook ────────────────────────────────────────
using fn_Present = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT);
inline fn_Present orig_Present = nullptr;

inline ID3D11Device*        g_pDevice        = nullptr;
inline ID3D11DeviceContext* g_pContext       = nullptr;
inline ID3D11RenderTargetView* g_pRTV        = nullptr;
inline bool                 g_ImGuiInited    = false;
inline HWND                 g_hWnd           = nullptr;

// Forward-declare ImGui Win32 message handler (imgui_impl_win32.cpp)
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

// ── Subclassed WndProc ────────────────────────────────────────
inline WNDPROC g_OrigWndProc = nullptr;
LRESULT CALLBACK HookedWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;
    return CallWindowProcW(g_OrigWndProc, hWnd, msg, wParam, lParam);
}

static void EnsureRTV(IDXGISwapChain* chain)
{
    if (g_pRTV) return;
    ID3D11Texture2D* pBack = nullptr;
    chain->GetBuffer(0, IID_PPV_ARGS(&pBack));
    if (pBack) {
        g_pDevice->CreateRenderTargetView(pBack, nullptr, &g_pRTV);
        pBack->Release();
    }
}

static void DrawOverlay()
{
    static bool s_menuOpen = true;

    // Toggle menu visibility
    if (GetAsyncKeyState(VK_MENU_TOGGLE) & 1)
        s_menuOpen = !s_menuOpen;

    // Hotkeys always active regardless of menu
    if (GetAsyncKeyState(VK_ROB_TOGGLE) & 1)
        g_AutoRob.fetch_xor(true, std::memory_order_relaxed); // toggle
    if (GetAsyncKeyState(VK_AUTH_TOGGLE) & 1)
        g_MaxAuth.fetch_xor(true, std::memory_order_relaxed);

    if (!s_menuOpen) return;

    ImGui::SetNextWindowSize(ImVec2(280, 160), ImGuiCond_Once);
    ImGui::Begin("Sulfur – Rob Run", &s_menuOpen, ImGuiWindowFlags_NoResize);

    bool autoRob = g_AutoRob.load(std::memory_order_relaxed);
    if (ImGui::Checkbox("Auto Rob  [F5]", &autoRob))
        g_AutoRob.store(autoRob, std::memory_order_relaxed);

    bool maxAuth = g_MaxAuth.load(std::memory_order_relaxed);
    if (ImGui::Checkbox("Max Authority  [F6]", &maxAuth))
        g_MaxAuth.store(maxAuth, std::memory_order_relaxed);

    ImGui::Separator();
    ImGui::TextDisabled("INSERT = show/hide");
    ImGui::End();
}

HRESULT __stdcall hk_Present(IDXGISwapChain* pChain, UINT SyncInterval, UINT Flags)
{
    // ── One-time ImGui init ──────────────────────────────────
    if (!g_ImGuiInited)
    {
        pChain->GetDevice(IID_PPV_ARGS(&g_pDevice));
        g_pDevice->GetImmediateContext(&g_pContext);

        DXGI_SWAP_CHAIN_DESC sd{};
        pChain->GetDesc(&sd);
        g_hWnd = sd.OutputWindow;

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::GetIO().IniFilename = nullptr;
        ImGui::StyleColorsDark();

        ImGui_ImplWin32_Init(g_hWnd);
        ImGui_ImplDX11_Init(g_pDevice, g_pContext);

        // Subclass the window for input
        g_OrigWndProc = reinterpret_cast<WNDPROC>(
            SetWindowLongPtrW(g_hWnd, GWLP_WNDPROC,
                              reinterpret_cast<LONG_PTR>(HookedWndProc)));

        g_ImGuiInited = true;
    }

    EnsureRTV(pChain);

    // ── Max Authority tick (applied every Present when active) ──
    // We don't have a live pointer to RobberAuthorityModel here;
    // authority writes happen through the hook chain.
    // Instead, we expose g_MaxAuth; the BecomeRobberInputUpdater::Update
    // hook can call SetAuthorityToMax if we give it the pointer.
    // The pointer is obtained from the updater's _battleEntitiesModel chain
    // which requires knowing more offsets than the dump gives us cleanly.
    // ─ Recipe for the remaining pointer chain is in RECIPE.md ─
    // For now: set_Points is callable when user triggers the action in-game.

    // ── Render ──────────────────────────────────────────────
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    DrawOverlay();

    ImGui::Render();
    g_pContext->OMSetRenderTargets(1, &g_pRTV, nullptr);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    return orig_Present(pChain, SyncInterval, Flags);
}

// Hook IDXGISwapChain::Present via vtable pointer swap.
// vtable[8] = Present on IDXGISwapChain.
bool InitPresent(char* errOut, size_t errLen)
{
    // Create a throwaway swapchain to find the vtable.
    D3D_FEATURE_LEVEL fl;
    ID3D11Device* pDev = nullptr;
    IDXGISwapChain* pChain = nullptr;

    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount        = 1;
    sd.BufferDesc.Format  = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage        = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow       = GetForegroundWindow();
    sd.SampleDesc.Count   = 1;
    sd.Windowed           = TRUE;
    sd.SwapEffect         = DXGI_SWAP_EFFECT_DISCARD;

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION, &sd, &pChain, &pDev, &fl, nullptr);

    if (FAILED(hr)) {
        snprintf(errOut, errLen, "D3D11CreateDeviceAndSwapChain failed: 0x%08X", hr);
        return false;
    }

    void** vtable = *reinterpret_cast<void***>(pChain);
    void*  presentPtr = vtable[8];  // IDXGISwapChain::Present is slot 8

    pChain->Release();
    pDev->Release();

    if (MH_CreateHook(presentPtr,
                      reinterpret_cast<void*>(&hk_Present),
                      reinterpret_cast<void**>(&orig_Present)) != MH_OK)
    {
        snprintf(errOut, errLen, "MH_CreateHook failed for Present");
        return false;
    }

    if (MH_EnableHook(presentPtr) != MH_OK) {
        snprintf(errOut, errLen, "MH_EnableHook failed for Present");
        return false;
    }

    return true;
}

void TeardownOverlay()
{
    if (g_hWnd && g_OrigWndProc)
        SetWindowLongPtrW(g_hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(g_OrigWndProc));

    if (g_ImGuiInited) {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
    }
    if (g_pRTV)     { g_pRTV->Release();     g_pRTV     = nullptr; }
    if (g_pContext) { g_pContext->Release();  g_pContext = nullptr; }
    if (g_pDevice)  { g_pDevice->Release();   g_pDevice  = nullptr; }
}

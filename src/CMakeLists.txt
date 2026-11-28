cmake_minimum_required(VERSION 3.20)
project(sulfur_rob CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Paths – set these to match your environment ──────────────
# MinHook: https://github.com/TsudaKageyu/minhook  (v1.3.3 release)
set(MINHOOK_DIR   "C:/libs/minhook"   CACHE PATH "MinHook root")
# Dear ImGui: https://github.com/ocornut/imgui  (v1.90.x)
set(IMGUI_DIR     "C:/libs/imgui"     CACHE PATH "ImGui root")

# ── MinHook ──────────────────────────────────────────────────
add_library(minhook STATIC
    ${MINHOOK_DIR}/src/buffer.c
    ${MINHOOK_DIR}/src/hook.c
    ${MINHOOK_DIR}/src/trampoline.c
    ${MINHOOK_DIR}/src/hde/hde64.c
)
target_include_directories(minhook PUBLIC ${MINHOOK_DIR}/include)

# ── ImGui (DX11 + Win32 backend) ────────────────────────────
add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_dx11.cpp
    ${IMGUI_DIR}/backends/imgui_impl_win32.cpp
)
target_include_directories(imgui PUBLIC
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)
target_link_libraries(imgui PUBLIC d3d11 dxgi)

# ── sulfur_rob DLL ───────────────────────────────────────────
add_library(sulfur_rob SHARED
    dllmain.cpp
)
target_include_directories(sulfur_rob PRIVATE .)
target_link_libraries(sulfur_rob PRIVATE minhook imgui d3d11 dxgi)

# Suppress CRT DLL dependency so the DLL loads cleanly in-process
target_compile_options(sulfur_rob PRIVATE /MT)

set_target_properties(sulfur_rob PROPERTIES
    OUTPUT_NAME "sulfur_rob"
    SUFFIX ".dll"
)

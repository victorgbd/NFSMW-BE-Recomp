# The UWP executable for Xbox One / Xbox Series in Dev Mode, included by the root CMakeLists.txt with XBE_UWP on.
# Built with Clang against the MSVC headers and the Store CRT (vcvarsall x64 store, build_xbox.bat), linked against
# WindowsApp.lib: what a UWP app may import. uwp/package.ps1 checks the imports and makes the package.

set(UWP ${REPO}/uwp)
FetchContent_Declare(tomlplusplus GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git GIT_TAG v3.4.0 GIT_SHALLOW TRUE)
FetchContent_Declare(imgui GIT_REPOSITORY https://github.com/ocornut/imgui.git GIT_TAG v1.91.0 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(tomlplusplus imgui)

# the SDK's runtime with its Direct3D 12 backend; not its Win32 host (app/), SDL input, render thread, XAudio2 stereo
# output, DirectSound and Direct3D 8, which the game replaces (src/sound, src/d3d) or uwp/ does
file(GLOB RUNTIME_SOURCES ${SDK}/runtime/*/*.cpp)
list(FILTER RUNTIME_SOURCES EXCLUDE REGEX
     "/runtime/app/|/core/input\\.cpp$|/gpu/render_thread\\.cpp$|/audio/xaudio2\\.cpp$|/xdk/(dsound|d3d8)\\.cpp$")
file(GLOB GAME_HOST_SOURCES CONFIGURE_DEPENDS ${GAME}/*/*.cpp)
file(GLOB UWP_SOURCES CONFIGURE_DEPENDS ${UWP}/*.cpp)
# ImGui's DX12 backend with its buffers and font texture made not zeroed, as the 360 port makes all of its own: zeroed
# by the system, the Xbox One's GPU read what the CPU wrote to a new upload buffer as zeros for a while (the launcher's
# frames drawn black)
file(READ ${imgui_SOURCE_DIR}/backends/imgui_impl_dx12.cpp IMGUI_DX12)
string(REPLACE "D3D12_HEAP_FLAG_NONE" "D3D12_HEAP_FLAG_CREATE_NOT_ZEROED" IMGUI_DX12 "${IMGUI_DX12}")
# and made big enough never to grow, written whole when made (uwp/imgui_dx12_uwp.inc)
string(REPLACE "#include <d3dcompiler.h>" "#include <d3dcompiler.h>
#include \"${UWP}/imgui_dx12_uwp.inc\""
       IMGUI_DX12 "${IMGUI_DX12}")
string(REPLACE "TotalVtxCount + 5000;" "TotalVtxCount + 65536;" IMGUI_DX12 "${IMGUI_DX12}")
string(REPLACE "TotalIdxCount + 10000;" "TotalIdxCount + 131072;" IMGUI_DX12 "${IMGUI_DX12}")
string(REPLACE "IID_PPV_ARGS(&fr->VertexBuffer)) < 0)" "IID_PPV_ARGS(&fr->VertexBuffer)) < 0 || !ImGui_UwpTouch(fr->VertexBuffer))"
       IMGUI_DX12 "${IMGUI_DX12}")
string(REPLACE "IID_PPV_ARGS(&fr->IndexBuffer)) < 0)" "IID_PPV_ARGS(&fr->IndexBuffer)) < 0 || !ImGui_UwpTouch(fr->IndexBuffer))"
       IMGUI_DX12 "${IMGUI_DX12}")
# the vertices and indices unmapped with the range written: ImGui passes an empty one ("the CPU wrote nothing"), which a
# PC ignores but a driver that flushes the CPU's caches by it may not (the 360 port's drawer and the game's backend keep
# their upload memory mapped and never say so)
string(REPLACE "fr->VertexBuffer->Unmap(0, &range);"
       "if (!g_imgui_uwp_keep_mapped) { D3D12_RANGE w = { 0, (SIZE_T)((char*)vtx_dst - (char*)vtx_resource) }; fr->VertexBuffer->Unmap(0, &w); }"
       IMGUI_DX12 "${IMGUI_DX12}")
string(REPLACE "fr->IndexBuffer->Unmap(0, &range);"
       "if (!g_imgui_uwp_keep_mapped) { D3D12_RANGE w = { 0, (SIZE_T)((char*)idx_dst - (char*)idx_resource) }; fr->IndexBuffer->Unmap(0, &w); }"
       IMGUI_DX12 "${IMGUI_DX12}")
# the launcher's D3D12 test "sampler": a sampler table in place of the static sampler (uwp/imgui_dx12_uwp.inc)
string(REPLACE "D3D12_ROOT_PARAMETER param[2] = {};"
       "D3D12_ROOT_PARAMETER param[3] = {}; D3D12_DESCRIPTOR_RANGE smpRange = {};
        smpRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER; smpRange.NumDescriptors = 1;
        param[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; param[2].DescriptorTable.NumDescriptorRanges = 1;
        param[2].DescriptorTable.pDescriptorRanges = &smpRange; param[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;"
       IMGUI_DX12 "${IMGUI_DX12}")
string(REPLACE "desc.NumParameters = _countof(param);" "desc.NumParameters = g_imgui_uwp_heap_sampler ? 3 : 2;"
       IMGUI_DX12 "${IMGUI_DX12}")
string(REPLACE "desc.NumStaticSamplers = 1;" "desc.NumStaticSamplers = g_imgui_uwp_heap_sampler ? 0 : 1;"
       IMGUI_DX12 "${IMGUI_DX12}")
string(REPLACE "ctx->SetGraphicsRoot32BitConstants(0, 16, &vertex_constant_buffer, 0);"
       "ctx->SetGraphicsRoot32BitConstants(0, 16, &vertex_constant_buffer, 0);
    ImGui_UwpBindSampler(ctx, bd->pd3dDevice, bd->pd3dSrvDescHeap);"
       IMGUI_DX12 "${IMGUI_DX12}")
string(REPLACE "\"main\", \"vs_5_0\", 0, 0,"
       "\"main\", g_imgui_uwp_sm51 ? \"vs_5_1\" : \"vs_5_0\", g_imgui_uwp_o3 ? D3DCOMPILE_OPTIMIZATION_LEVEL3 : 0u, 0,"
       IMGUI_DX12 "${IMGUI_DX12}")
string(REPLACE "\"main\", \"ps_5_0\", 0, 0,"
       "\"main\", g_imgui_uwp_sm51 ? \"ps_5_1\" : \"ps_5_0\", g_imgui_uwp_o3 ? D3DCOMPILE_OPTIMIZATION_LEVEL3 : 0u, 0,"
       IMGUI_DX12 "${IMGUI_DX12}")
set(IMGUI_DX12_UWP ${CMAKE_CURRENT_BINARY_DIR}/imgui_impl_dx12_uwp.cpp)
set(IMGUI_DX12_OLD "")
if(EXISTS ${IMGUI_DX12_UWP})
    file(READ ${IMGUI_DX12_UWP} IMGUI_DX12_OLD)
endif()
if(NOT IMGUI_DX12_OLD STREQUAL IMGUI_DX12)
    file(WRITE ${IMGUI_DX12_UWP} "${IMGUI_DX12}")
endif()
set_source_files_properties(${IMGUI_DX12_UWP} PROPERTIES INCLUDE_DIRECTORIES ${imgui_SOURCE_DIR}/backends)
set(IMGUI_SOURCES ${imgui_SOURCE_DIR}/imgui.cpp ${imgui_SOURCE_DIR}/imgui_draw.cpp ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp ${IMGUI_DX12_UWP}
    ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp)  # the launcher's (uwp/launcher_uwp.cpp)

add_executable(main WIN32 ${RUNTIME_SOURCES} ${GAME_HOST_SOURCES} ${UWP_SOURCES} ${GEN_SOURCES}
               ${IMGUI_SOURCES} ${CMAKE_CURRENT_BINARY_DIR}/image_sha1.cpp)
set_target_properties(main PROPERTIES OUTPUT_NAME mostwanted)
# uwp/compat before the rest: its SDL3/SDL.h, pthread.h and strings.h stand in for what src/ includes
target_include_directories(main BEFORE PRIVATE ${UWP}/compat)
target_include_directories(main PRIVATE ${UWP} ${GAME} ${SDK}/runtime ${GEN}
                           ${CMAKE_CURRENT_BINARY_DIR})
target_include_directories(main SYSTEM PRIVATE ${imgui_SOURCE_DIR})
target_compile_definitions(main PRIVATE XBE_UWP=1 UNICODE _UNICODE NOMINMAX _CRT_SECURE_NO_WARNINGS
                           _WIN32_WINNT=0x0A00 WINRT_LEAN_AND_MEAN)
set(HOST_SOURCES ${RUNTIME_SOURCES} ${GAME_HOST_SOURCES} ${UWP_SOURCES})
# x86 chars are signed, as the game's code and the runtime were written for
set_source_files_properties(${HOST_SOURCES} PROPERTIES COMPILE_OPTIONS
    "-fno-strict-aliasing;-fsigned-char;-Wno-everything;-include;${UWP}/compat/crt_uwp.h")
set_source_files_properties(${GEN_SOURCES} PROPERTIES COMPILE_OPTIONS "-O2;-w;-fno-strict-aliasing;-fsigned-char")
target_link_libraries(main PRIVATE tomlplusplus::tomlplusplus d3d11 d3d12 dxgi d3dcompiler xaudio2 dxguid WindowsApp)
# a big stack for the title's main thread is the SDK's own threads'; the process's first thread runs the window
target_link_options(main PRIVATE -Wl,/STACK:8388608 -Wl,/MAP:${CMAKE_CURRENT_BINARY_DIR}/mostwanted.map)
option(XBE_VERBOSE_LOG "log info lines in a release build" OFF)
if(XBE_VERBOSE_LOG)
    target_compile_definitions(main PRIVATE XBE_VERBOSE_LOG)
endif()
# ImGui's Win32 defaults (clipboard, IME, ShellExecute) are not in WindowsApp.lib: the console would not load the exe
set_source_files_properties(${imgui_SOURCE_DIR}/imgui.cpp PROPERTIES COMPILE_DEFINITIONS
    "IMGUI_DISABLE_WIN32_DEFAULT_CLIPBOARD_FUNCTIONS;IMGUI_DISABLE_WIN32_DEFAULT_IME_FUNCTIONS;IMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS")

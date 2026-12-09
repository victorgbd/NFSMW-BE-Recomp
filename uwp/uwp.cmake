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
# the Android host's portable parts: the saves' guard, texture packs' index, the focus pause
set(SHARED_HOST_SOURCES ${NATIVE}/saves.cpp ${NATIVE}/texture_packs.cpp ${NATIVE}/game_host.cpp)
file(GLOB UWP_SOURCES CONFIGURE_DEPENDS ${UWP}/*.cpp)
set(IMGUI_SOURCES ${imgui_SOURCE_DIR}/imgui.cpp ${imgui_SOURCE_DIR}/imgui_draw.cpp ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp ${imgui_SOURCE_DIR}/backends/imgui_impl_dx12.cpp)

add_executable(main WIN32 ${RUNTIME_SOURCES} ${GAME_HOST_SOURCES} ${SHARED_HOST_SOURCES} ${UWP_SOURCES} ${GEN_SOURCES}
               ${IMGUI_SOURCES} ${CMAKE_CURRENT_BINARY_DIR}/image_sha1.cpp)
set_target_properties(main PROPERTIES OUTPUT_NAME mostwanted)
# uwp/compat before the rest: its SDL3/SDL.h, pthread.h and strings.h stand in for what src/ includes
target_include_directories(main BEFORE PRIVATE ${UWP}/compat)
target_include_directories(main PRIVATE ${UWP} ${NATIVE} ${GAME} ${SDK}/runtime ${GEN}
                           ${CMAKE_CURRENT_BINARY_DIR})
target_include_directories(main SYSTEM PRIVATE ${imgui_SOURCE_DIR})
target_compile_definitions(main PRIVATE XBE_UWP=1 UNICODE _UNICODE NOMINMAX _CRT_SECURE_NO_WARNINGS
                           _WIN32_WINNT=0x0A00 WINRT_LEAN_AND_MEAN)
set(HOST_SOURCES ${RUNTIME_SOURCES} ${GAME_HOST_SOURCES} ${SHARED_HOST_SOURCES} ${UWP_SOURCES})
# x86 chars are signed, as the game's code and the runtime were written for
set_source_files_properties(${HOST_SOURCES} PROPERTIES COMPILE_OPTIONS
    "-fno-strict-aliasing;-fsigned-char;-Wno-everything;-include;${UWP}/compat/crt_uwp.h")
set_source_files_properties(${GEN_SOURCES} PROPERTIES COMPILE_OPTIONS "-O2;-w;-fno-strict-aliasing;-fsigned-char")
target_link_libraries(main PRIVATE tomlplusplus::tomlplusplus d3d12 dxgi d3dcompiler xaudio2 dxguid WindowsApp)
# a big stack for the title's main thread is the SDK's own threads'; the process's first thread runs the window
target_link_options(main PRIVATE -Wl,/STACK:8388608 -Wl,/MAP:${CMAKE_CURRENT_BINARY_DIR}/mostwanted.map)
option(XBE_VERBOSE_LOG "log info lines in a release build" OFF)
if(XBE_VERBOSE_LOG)
    target_compile_definitions(main PRIVATE XBE_VERBOSE_LOG)
endif()
# ImGui's Win32 defaults (clipboard, IME, ShellExecute) are not in WindowsApp.lib: the console would not load the exe
set_source_files_properties(${imgui_SOURCE_DIR}/imgui.cpp PROPERTIES COMPILE_DEFINITIONS
    "IMGUI_DISABLE_WIN32_DEFAULT_CLIPBOARD_FUNCTIONS;IMGUI_DISABLE_WIN32_DEFAULT_IME_FUNCTIONS;IMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS")

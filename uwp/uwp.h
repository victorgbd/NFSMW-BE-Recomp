#pragma once
// What the UWP host's parts share (Xbox One / Xbox Series in Dev Mode, and a Windows PC for testing). The parts:
//   main_uwp.cpp      CoreApplication entry, the CoreWindow and its events, folders, settings, the boot
//   launcher_uwp.cpp  the ImGui launcher before the game: where the game is, graphics, saves
//   input_uwp.cpp     controllers through Windows.Gaming.Input, and the CONTROLLER page's bindings
//   audio_uwp.cpp     the mixer's 5.1 through XAudio2
//   ui_uwp.cpp        ImGui's input: the window's keys and the first controller
//   files_uwp.cpp     opening files outside the app's folders: USB drives through StorageFile handles
//   overlay_uwp.cpp   the performance overlay (FPS, frame times, CPU and GPU load), View + X or F2
//   stubs_uwp.cpp     what a console has no use for (touch controls, tilt, video encoding, My Music for now)
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

struct IUnknown;

namespace uwp {

// the CoreWindow, as the IUnknown DXGI's CreateSwapChainForCoreWindow takes
IUnknown* CoreWindowUnknown();
// UI thread: hands the window's events over; returns false once the app is closing
bool PumpEvents();
// the app's own writable folder (LocalState): settings, saves, logs, shader cache, an extracted game
const std::filesystem::path& LocalState();
// the package's folder, read only
const std::filesystem::path& InstallDir();
// the device family is Windows.Xbox
bool IsXbox();
// SHADER PRELOADING (on by default here): gpu/d3d12.cpp makes earlier runs' pipelines at the start
bool ShaderPreload();
// the screen's (the window's) size in pixels, any thread
void ScreenPixels(uint32_t& w, uint32_t& h);
// the output's: the launcher's RESOLUTION (Settings width/height), else the screen's; the game's swap chain is this
// size, shown whole on the screen
void WindowPixels(uint32_t& w, uint32_t& h);
// the display's refresh rate, 60 when unknown
float RefreshRate();
// the app was suspended or hidden: false; any thread
bool Visible();

// ---- controllers (input_uwp.cpp), any thread
struct RawPad {
    bool connected = false;
    // as Windows.Gaming.Input's GamepadButtons
    uint32_t buttons = 0;
    float lx = 0, ly = 0, rx = 0, ry = 0;  // -1 to 1, y up
    float lt = 0, rt = 0;                  // 0 to 1
};
enum PadButton : uint32_t {
    kMenu = 0x1,
    kView = 0x2,
    kA = 0x4,
    kB = 0x8,
    kX = 0x10,
    kY = 0x20,
    kDpadUp = 0x40,
    kDpadDown = 0x80,
    kDpadLeft = 0x100,
    kDpadRight = 0x200,
    kLeftShoulder = 0x400,
    kRightShoulder = 0x800,
    kLeftThumb = 0x1000,
    kRightThumb = 0x2000,
};
RawPad ReadPad(int port);
// the keyboard's held keys (input_uwp.cpp), set from the window's key events; port 0's pad takes them in game
void KeyEvent(uint32_t virtual_key, bool down);
void ClearKeys();
bool KeyHeld(uint32_t virtual_key);
// the first controller with anything pressed, else the first connected one
RawPad ReadAnyPad();

// ---- files outside the app's folders (files_uwp.cpp)
// a file found through a StorageFolder (a USB drive on Xbox): remembered so it can be opened by its path later
void RememberStorageFile(const std::filesystem::path& path, void* storage_file_abi);
// a file handle for reading, overlapped when asked: a remembered StorageFile's, else CreateFileFromAppW's;
// INVALID_HANDLE_VALUE as nullptr-like -1 when it cannot be opened
void* OpenForRead(const std::filesystem::path& path, bool overlapped);

// ---- the launcher (launcher_uwp.cpp), UI thread
struct LaunchChoice {
    std::filesystem::path game;  // a folder with default.xbe and NFS, or a disc image
    bool is_image = false;
};
// shows the launcher until the player starts the game; false when the app is closing. The choice of a previous
// run starts at once unless a button is held in the first second (or it is no longer there)
bool RunLauncher(LaunchChoice& choice);

// ---- ImGui (ui_uwp.cpp)
void UiKeyEvent(uint32_t virtual_key, bool down);  // UI thread, under app::UiLock
void UiCharEvent(uint32_t code);                    // UI thread, under app::UiLock
// the panel's shortcut on a controller: both sticks clicked; true once per press (input_uwp.cpp uses it)
bool PanelChord(const RawPad& pad);

// ---- the performance overlay (overlay_uwp.cpp)
void StartProfiler();        // profiler_uwp.cpp: with a file profile in LocalState
void DrawOverlay();          // render thread, in the game's ImGui frame
void ToggleOverlay();        // View + X, F2: the FPS COUNTER setting, saved
bool OverlayChord(const RawPad& pad);  // View + X: true once per press

// UTF-8 / UTF-16
std::string Utf8(const std::wstring& w);
std::wstring Wide(const std::string& s);

}  // namespace uwp

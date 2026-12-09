// What the shared game code asks of a host that a console has no use for, or that this port does not have yet:
// the touch controls and tilt steering (a phone's), the performance overlay's sensors, the update check (a Dev Mode
// package is built from source), video encoding and photos (no encoder yet), My Music (no decoder yet), and the few SDL
// calls of src/ (uwp/compat/SDL3/SDL.h).
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.System.h>

#include <SDL3/SDL.h>
#include <imgui.h>

#include <cmath>

#include "common/music.h"
#include "common/video.h"
#include "core/log.h"
#include "kernel/kernel.h"
#include "uwp.h"

namespace touch {
uint32_t ControlsOpacity() { return 0; }
void StepOpacity(int) {}
uint32_t ControlsSize() { return 100; }
void StepSize(int) {}
const char* StickModeName() { return "-"; }
void StepStickMode(int) {}
const char* SteeringName() { return "-"; }
void StepSteering(int) {}
bool TiltSteering() { return false; }
void EditLayout() {}
void LoadArt() { ImGui::GetIO().Fonts->Build(); }
bool Shown() { return false; }
void PadUsed() {}
}  // namespace touch

namespace gyro {
uint32_t TiltAngle() { return 0; }
void StepTiltAngle(int) {}
float Steer() { return 0; }
}  // namespace gyro

namespace host {

void CheckForUpdates() {}

// the process's share of the CPU between samples; the rest the console does not tell an app
namespace {
float g_cpu = -1;
}
void SamplePerf() {
    static ULONGLONG last_wall = 0, last_busy = 0;
    FILETIME c, e, k, u;
    if (!GetProcessTimes(GetCurrentProcess(), &c, &e, &k, &u)) return;
    ULONGLONG busy = (ULARGE_INTEGER{{k.dwLowDateTime, k.dwHighDateTime}}.QuadPart +
                      ULARGE_INTEGER{{u.dwLowDateTime, u.dwHighDateTime}}.QuadPart);
    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    ULONGLONG wall = ULARGE_INTEGER{{now.dwLowDateTime, now.dwHighDateTime}}.QuadPart;
    if (last_wall && wall > last_wall) {
        SYSTEM_INFO si{};
        GetNativeSystemInfo(&si);
        g_cpu = float(double(busy - last_busy) / double(wall - last_wall) / si.dwNumberOfProcessors * 100.0);
    }
    last_wall = wall;
    last_busy = busy;
}
float CpuLoad() { return g_cpu; }
float GpuLoad() { return -1; }
float CpuTemp() { return -1; }
float GpuTemp() { return -1; }
float BatteryTemp() { return -1; }

}  // namespace host

namespace video {
bool Available() { return false; }
bool Start(uint32_t, uint32_t, uint32_t, std::vector<int16_t>, uint32_t) { return false; }
bool StartLive(uint32_t, uint32_t, uint32_t) { return false; }
bool Capturing() { return false; }
bool Stopping() { return false; }
void Size(uint32_t& w, uint32_t& h) { w = h = 0; }
void SizeFor(uint32_t height, float aspect, uint32_t& w, uint32_t& h) {
    h = height & ~1u;
    w = uint32_t(std::lround(height * aspect)) & ~1u;
}
int64_t Stamp() { return 0; }
void Frame(const uint8_t*, uint32_t, uint32_t, int64_t) {}
void Audio(const float*, uint32_t, uint32_t) {}
double Seconds() { return 0; }
void Stop() {}
void Finish() {}
bool Busy() { return false; }
std::string Result() { return "!"; }
void TakePhoto(float) {}
bool PhotoWanted(float&) { return false; }
void Photo(const uint8_t*, uint32_t, uint32_t) {}
bool PhotoBusy() { return false; }
std::string PhotoResult() { return "!"; }
}  // namespace video

namespace music {
void Start(const std::string&) {}
bool HasSongs() { return false; }
std::vector<Entry> List() { return {}; }
int Current() { return -1; }
int Source() { return kEaTrax; }
bool Shuffle() { return false; }
void SetSource(int) {}
void SetShuffle(bool) {}
void SetMode(size_t, uint8_t) {}
void Move(size_t, int) {}
void PlayNow(size_t) {}
void Next() {}
void SetContext(bool, bool, float) {}
bool TakeStarted(Song*) { return false; }
void Mix(float*, uint32_t) {}
}  // namespace music

// ---- uwp/compat/SDL3/SDL.h
bool SDL_OpenURL(const char* url) {
    try {
        winrt::Windows::System::Launcher::LaunchUriAsync(winrt::Windows::Foundation::Uri(winrt::to_hstring(url)));
        return true;
    } catch (...) {
        return false;
    }
}

SDL_DisplayID SDL_GetPrimaryDisplay() { return 1; }
SDL_DisplayID SDL_GetDisplayForWindow(SDL_Window*) { return 1; }

const SDL_DisplayMode* SDL_GetCurrentDisplayMode(SDL_DisplayID) {
    static SDL_DisplayMode m{};
    uint32_t w, h;
    uwp::ScreenPixels(w, h);
    m.displayID = 1;
    m.w = int(w);
    m.h = int(h);
    m.pixel_density = 1;
    m.refresh_rate = uwp::RefreshRate();
    return &m;
}

// the main menu's EXIT: as a PC's quit, the log flushed and the process ended
bool SDL_PushEvent(SDL_Event* e) {
    if (e && e->type == SDL_EVENT_QUIT) {
        LOGR("app: exit from the game's menu");
        logx::Flush();
        TerminateProcess(GetCurrentProcess(), 0);
    }
    return true;
}

// The UWP host for Xbox One / Xbox Series in Dev Mode (and a Windows PC, for testing the same package): the
// CoreApplication entry, the CoreWindow and its events, the folders and settings, then the launcher and the boot. The
// game is described by app::kGame (src/common/game_info.cpp); the renderer is the SDK's Direct3D 12 backend
// (sdk/runtime/gpu/d3d12.cpp) on the window's swap chain.
//
// Everything the game writes goes into the package's LocalState: settings (mostwanted.toml), saves (hdd), logs, the
// shader cache, mods (mods/), and the game itself when it is copied there (game/). The Device Portal's file explorer
// reaches that folder on a console.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <winrt/Windows.ApplicationModel.Core.h>
#include <winrt/Windows.ApplicationModel.Activation.h>
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Display.h>
#include <winrt/Windows.Graphics.Display.Core.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.System.h>
#include <winrt/Windows.System.Profile.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.UI.ViewManagement.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <mutex>
#include <sstream>
#include <thread>

#include <imgui.h>
#include <toml++/toml.hpp>

#include "app/app.h"
#include "build_info.h"
#include "common/aspect.h"
#include "common/menu.h"
#include "common/music.h"
#include "common/options.h"
#include "common/texture_packs.h"
#include "common/translations.h"
#include "core/input.h"
#include "core/log.h"
#include "host.h"
#include "image_symbols.h"
#include "kernel/crypto.h"
#include "kernel/disc.h"
#include "kernel/kernel.h"
#include "uwp.h"

extern const char kImageSha1[];

namespace wac = winrt::Windows::ApplicationModel::Core;
namespace waa = winrt::Windows::ApplicationModel::Activation;
namespace wf = winrt::Windows::Foundation;
namespace wgd = winrt::Windows::Graphics::Display;
namespace wuc = winrt::Windows::UI::Core;
namespace wuv = winrt::Windows::UI::ViewManagement;

namespace {

wuc::CoreWindow g_window{nullptr};
std::atomic<bool> g_closing{false};
std::atomic<bool> g_visible{true};
std::mutex g_visible_lock;
std::condition_variable g_visible_cv;
std::atomic<uint32_t> g_pixel_w{1920}, g_pixel_h{1080};
std::atomic<float> g_refresh{60};
std::filesystem::path g_local, g_install;
bool g_xbox = false;

void SetVisible(bool on) {
    if (g_visible == on) return;
    {
        std::lock_guard lock(g_visible_lock);
        g_visible = on;
    }
    g_visible_cv.notify_all();
    LOGR("app: %s", on ? "in front" : "in the background");
}

// UI thread: the window's size in pixels, its DIPs times the view's scale (200% on a console's 1080p)
void UpdateSizes() {
    if (!g_window) return;
    wf::Rect b = g_window.Bounds();
    double scale = 1.0;
    try {
        scale = wgd::DisplayInformation::GetForCurrentView().RawPixelsPerViewPixel();
    } catch (...) {
    }
    // worked out whole before it is published: a renderer reading a half written size made its swap chain again
    uint32_t w = std::max<uint32_t>(1, uint32_t(std::lround(b.Width * scale)));
    uint32_t h = std::max<uint32_t>(1, uint32_t(std::lround(b.Height * scale)));
    // the view's pixels only, as the 360 port's: HdmiDisplayInformation is left alone (a suspect in the One's black flashes)
    if (w != g_pixel_w || h != g_pixel_h)
        LOGR("app: window %ux%u (view %.0fx%.0f at %.2f) -> %ux%u", g_pixel_w.load(), g_pixel_h.load(), b.Width,
             b.Height, scale, w, h);
    g_pixel_w = w;
    g_pixel_h = h;
}

// the guest stack of a crash on a guest thread goes to the log; the exception then goes on to the system
LONG CALLBACK OnException(EXCEPTION_POINTERS* e) {
    auto* r = e->ExceptionRecord;
    if (r->ExceptionCode != EXCEPTION_ACCESS_VIOLATION && r->ExceptionCode != EXCEPTION_ILLEGAL_INSTRUCTION &&
        r->ExceptionCode != EXCEPTION_STACK_OVERFLOW && r->ExceptionCode != EXCEPTION_INT_DIVIDE_BY_ZERO)
        return EXCEPTION_CONTINUE_SEARCH;
    static std::atomic<bool> once{false};
    if (once.exchange(true)) return EXCEPTION_CONTINUE_SEARCH;
    if (kernel::Thread* t = kernel::Current(); t && t->ctx) {
        LOGE("exception %08lX at %p on guest thread %X", r->ExceptionCode, r->ExceptionAddress, t->id);
        if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->NumberParameters >= 2) {
            uint64_t va = r->ExceptionInformation[1], g = uint64_t(reinterpret_cast<uintptr_t>(kernel::g_base));
            LOGE("  %s %llX, guest %08llX", r->ExceptionInformation[0] ? "write" : "read", (unsigned long long)va,
                 (unsigned long long)(va - g));
        }
        kernel::LogGuestStack(*t->ctx, 256);
    } else {
        LOGE("exception %08lX at %p", r->ExceptionCode, r->ExceptionAddress);
    }
    logx::Flush();
    return EXCEPTION_CONTINUE_SEARCH;
}

}  // namespace

// ---- uwp.h
namespace uwp {

IUnknown* CoreWindowUnknown() { return reinterpret_cast<IUnknown*>(winrt::get_abi(g_window)); }
const std::filesystem::path& LocalState() { return g_local; }
const std::filesystem::path& InstallDir() { return g_install; }
bool IsXbox() { return g_xbox; }
bool ShaderPreload() { return game::Opt().shader_preload; }
void ScreenPixels(uint32_t& w, uint32_t& h) {
    w = g_pixel_w;
    h = g_pixel_h;
}
void WindowPixels(uint32_t& w, uint32_t& h) {
    app::Mode m = app::Output();
    w = m.width;
    h = m.height;
}
float RefreshRate() { return g_refresh; }
bool Visible() { return g_visible; }

bool PumpEvents() {
    if (g_window) g_window.Dispatcher().ProcessEvents(wuc::CoreProcessEventsOption::ProcessAllIfPresent);
    return !g_closing;
}

std::string Utf8(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(size_t(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}

std::wstring Wide(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0);
    std::wstring w(size_t(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), n);
    return w;
}

}  // namespace uwp

// ---- host.h, for the parts shared with Android (game_host.cpp, saves.cpp)
namespace host {

SDL_Window* Window() { return nullptr; }
bool Foreground() { return g_visible; }
uint32_t SurfaceEpoch() { return 0; }
void WaitForeground() {
    std::unique_lock lock(g_visible_lock);
    g_visible_cv.wait(lock, [] { return g_visible.load() || g_closing.load(); });
}
void WindowPixels(int& w, int& h) {
    app::Mode m = app::Output();
    w = int(m.width);
    h = int(m.height);
}

}  // namespace host

// ---- app.h
namespace app {

namespace {

constexpr int kDefaults = kSettingsVersion;
std::filesystem::path File() { return ExeDir() / kGame.settings; }

toml::table Table() {
    const Settings& s = Get();
    toml::table t{{"width", int64_t(s.width)},
                  {"height", int64_t(s.height)},
                  {"render_percent", int64_t(s.render_percent)},
                  {"fps_cap", int64_t(s.fps_cap)},
                  {"vsync", s.vsync},
                  {"anisotropic_filtering", int64_t(s.aniso)},
                  {"upscaling", int64_t(s.upscale)},
                  {"fsr_sharpness", double(s.fsr_sharpness)},
                  {"join_ip", s.join_ip},
                  {"defaults", int64_t(kDefaults)}};
    for (const Option& o : kGame.options) {
        if (o.flag) t.insert(o.key, *o.flag);
        else t.insert(o.key, int64_t(*o.value));
    }
    if (kGame.save) kGame.save(&t);
    return t;
}

}  // namespace

// a console starts at the TV's resolution, 60 fps with vsync; the Xbox One's GPU gets a lighter picture
Settings DefaultSettings() {
    Settings s;
    s.display_mode = DisplayMode::Fullscreen;
    s.fps_cap = 60;
    s.vsync = true;
    s.render_percent = 100;
    return s;
}

Settings& Get() {
    static Settings s = DefaultSettings();
    return s;
}

void Load() {
    Settings& s = Get();
    toml::table t;
    try {
        t = toml::parse_file(File().string());
    } catch (...) {
        return;
    }
    s.width = t["width"].value_or(s.width);
    s.height = t["height"].value_or(s.height);
    if (s.width < 640 || s.height < 480 || s.width > 7680 || s.height > 4320) s.width = s.height = 0;
    s.render_percent = std::clamp<uint32_t>(t["render_percent"].value_or(s.render_percent), 25, 200);
    s.fps_cap = t["fps_cap"].value_or(s.fps_cap);
    s.vsync = t["vsync"].value_or(s.vsync);
    s.aniso = t["anisotropic_filtering"].value_or(s.aniso);
    s.upscale = std::min<uint32_t>(t["upscaling"].value_or(s.upscale), 2);
    s.fsr_sharpness = std::clamp(float(t["fsr_sharpness"].value_or(double(s.fsr_sharpness))), 0.0f, 2.0f);
    s.join_ip = t["join_ip"].value_or(s.join_ip);
    for (const Option& o : kGame.options) {
        if (o.flag) *o.flag = t[o.key].value_or(*o.flag);
        else *o.value = t[o.key].value_or(*o.value);
    }
    if (kGame.load) kGame.load(&t);
}

void Save() {
    std::ofstream f(File());
    f << Table() << "\n";
}

void LogSettings() {
    std::ostringstream text;
    text << Table();
    std::istringstream lines(text.str());
    LOGR("Settings:");
    for (std::string line; std::getline(lines, line);)
        if (!line.empty()) LOGR("  %s", line.c_str());
}

void LogSystem() {
    std::time_t now = std::time(nullptr);
    char date[32] = {};
    std::strftime(date, sizeof(date), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
    LOGR("%ls (%s), %s, build %s, UWP", kGame.title, IMAGE_XBE, date, BUILD_COMMIT);
    LOGR("LocalState: %s", uwp::LocalState().string().c_str());
    try {
        auto v = winrt::Windows::System::Profile::AnalyticsInfo::VersionInfo();
        uint64_t n = std::stoull(winrt::to_string(v.DeviceFamilyVersion()));
        LOGR("OS: %s %llu.%llu.%llu.%llu", winrt::to_string(v.DeviceFamily()).c_str(), (unsigned long long)(n >> 48),
             (unsigned long long)((n >> 32) & 0xFFFF), (unsigned long long)((n >> 16) & 0xFFFF),
             (unsigned long long)(n & 0xFFFF));
        LOGR("Memory: app limit %.0f MB", double(winrt::Windows::System::MemoryManager::AppMemoryUsageLimit()) / 1048576.0);
    } catch (...) {
    }
    SYSTEM_INFO si{};
    GetNativeSystemInfo(&si);
    LOGR("CPU: %lu threads", si.dwNumberOfProcessors);
    LOGR("Display: %ux%u, %.0f Hz; output %ux%u", g_pixel_w.load(), g_pixel_h.load(), double(g_refresh.load()),
         Output().width, Output().height);
    LogSettings();
}

void ApplyDisplay() {}  // the window is the whole screen, always
// the output is the launcher's RESOLUTION when one is chosen (the swap chain's size, shown whole on the screen with
// bars where the shapes differ), else the screen's
Mode Desktop() { return {g_pixel_w, g_pixel_h}; }
Mode Output() {
    const Settings& s = Get();
    if (s.width && s.height) return {s.width, s.height};
    return {g_pixel_w, g_pixel_h};
}

bool Widescreen() { return game::Aspect() >= 1.5f; }

float RenderScale(uint32_t guest_height) {
    float h = Output().height * (Get().render_percent / 100.0f);
    if (game::Opt().anti_aliasing == game::kAaSsaa) h *= 2.0f;  // the presenter averages it back down
    return guest_height ? std::max(h / guest_height, 0.1f) : 1.0f;
}

// the SDK and the game put what they write beside the executable; in a package that is LocalState
std::filesystem::path ExeDir() { return uwp::LocalState(); }
int Instance() { return 0; }
void* Window() { return uwp::CoreWindowUnknown(); }

bool OpenSplash() { return false; }
void SplashFirstFrame() {}
void CloseSplash() {}
void OpenGameWindow(bool) {}
bool StartHandover() { return false; }
bool HandingOver() { return false; }
void FinishHandover() {}

std::recursive_mutex& UiLock() {
    static std::recursive_mutex m;
    return m;
}

std::atomic<uint64_t> g_pace_ns{0};

void Pace() {
    using clock = std::chrono::steady_clock;
    static clock::time_point next = clock::now();
    uint32_t cap = Get().fps_cap;
    auto now = clock::now();
    if (!cap) {
        next = now;
        return;
    }
    auto period = std::chrono::nanoseconds(1000000000ull / cap);
    next += period;
    if (next < now - period) next = now;
    while (clock::now() + std::chrono::milliseconds(2) < next) Sleep(1);
    while (clock::now() < next) std::this_thread::yield();
    g_pace_ns += uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(clock::now() - now).count());
}

namespace {

std::string Sha1(const std::vector<uint8_t>& data) {
    alignas(8) uint8_t ctx[128];
    uint8_t digest[20];
    crypto::ShaInit(ctx);
    crypto::ShaUpdate(ctx, data.data(), data.size());
    crypto::ShaFinal(ctx, digest);
    std::string hex;
    for (uint8_t b : digest) {
        hex += "0123456789abcdef"[b >> 4];
        hex += "0123456789abcdef"[b & 15];
    }
    return hex;
}

uwp::LaunchChoice g_choice;

}  // namespace

// the launcher's choice: a folder with the extracted game (only LocalState's can be read file by file) or a disc image
// (anywhere, a USB drive's through its StorageFile)
bool FindGame(GameFiles& game) {
    std::vector<uint8_t> xbe;
    if (g_choice.is_image) {
        auto disc = std::make_unique<kernel::Disc>();
        std::string error;
        if (!disc->Open(g_choice.game, error)) {
            LOGE("game: %s: %s", g_choice.game.string().c_str(), error.c_str());
            return false;
        }
        if (!disc->Load(IMAGE_XBE, xbe)) {
            LOGE("game: %s has no %s", g_choice.game.string().c_str(), IMAGE_XBE);
            return false;
        }
        std::string sha = Sha1(xbe);
        LOGR("Game: %s in %s, sha1 %s%s", IMAGE_XBE, g_choice.game.string().c_str(), sha.c_str(),
             sha == kImageSha1 ? "" : ", another release");
        // the image's folder is D:'s fallback for loose files; nothing is read from it while the image is mounted
        game = {uwp::LocalState(), std::move(xbe)};
        kernel::MountDisc(std::move(disc));
        return true;
    }
    std::ifstream f(g_choice.game / IMAGE_XBE, std::ios::binary);
    if (!f) {
        LOGE("game: no %s in %s", IMAGE_XBE, g_choice.game.string().c_str());
        return false;
    }
    xbe.assign(std::istreambuf_iterator<char>(f), {});
    std::string sha = Sha1(xbe);
    LOGR("Game: %s in %s, sha1 %s%s", IMAGE_XBE, g_choice.game.string().c_str(), sha.c_str(),
         sha == kImageSha1 ? "" : ", another release");
    game = {g_choice.game, std::move(xbe)};
    return true;
}

}  // namespace app

namespace saves {
void Guard(const std::filesystem::path& hdd);
}

namespace {

void InitGameUi() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
    io.BackendPlatformName = "uwp";
}

void Boot() {
    if (const char* flag = "perf"; std::filesystem::exists(app::ExeDir() / flag))
        _putenv_s("XBE_PERF", "1");  // the CRT's copy, which diag::Perf's getenv reads (SetEnvironmentVariable's is not)
    std::error_code ec;
    std::filesystem::create_directories(app::ExeDir() / "logs", ec);
    logx::Init((app::ExeDir() / "logs").string(), app::kGame.log);
    LOGR("app: log %s", logx::Path().c_str());
    uwp::StartProfiler();
    game::Opt().fps_position = 1;  // the performance overlay at the top left, as the 360 port's, until set
    game::Opt().shader_preload = true;  // pipelines made at the start: the One's driver is slow to make them in a race
    app::Load();
    if (app::kGame.init) app::kGame.init();
    app::LogSystem();

    if (!uwp::RunLauncher(app::g_choice)) return;  // closing
    app::Save();

    app::GameFiles game;
    if (!app::FindGame(game)) {
        LOGE("app: the game could not be read");
        logx::Flush();
        // back to the launcher once more with the reason in the log; a second failure ends the app
        if (!uwp::RunLauncher(app::g_choice) || !app::FindGame(game)) return;
    }

    InitGameUi();
    input::Init();
    std::filesystem::path hdd = app::ExeDir() / "hdd";
    std::filesystem::create_directories(hdd, ec);
    LOGR("app: saves in %s", hdd.string().c_str());
    saves::Guard(hdd);
    std::filesystem::path mods = app::ExeDir() / "mods";
    if (std::filesystem::is_directory(mods, ec)) {
        kernel::SetDiscOverlay(mods.string());
        LOGR("app: mods in %s", mods.string().c_str());
        texpacks::Load((mods / "textures").string());
    }
    music::Start((app::ExeDir() / "music").string());
    if (!kernel::Boot(std::move(game.xbe), IMAGE_XBE, game.dir.string(), hdd.string())) {
        LOGE("app: the game failed to start");
        logx::Flush();
        return;
    }
    // the game runs on its own threads; this one hands the window's events over until the app closes
    g_window.Dispatcher().ProcessEvents(wuc::CoreProcessEventsOption::ProcessUntilQuit);
}

struct App : winrt::implements<App, wac::IFrameworkViewSource, wac::IFrameworkView> {
    wac::IFrameworkView CreateView() { return *this; }

    void Initialize(const wac::CoreApplicationView& view) {
        view.Activated([](const wac::CoreApplicationView&, const waa::IActivatedEventArgs&) {
            wuc::CoreWindow::GetForCurrentThread().Activate();
        });
        wac::CoreApplication::Suspending([](const wf::IInspectable&, const winrt::Windows::ApplicationModel::SuspendingEventArgs&) {
            // the console takes the app's memory as it is: the settings are written and the game waits
            app::Save();
            logx::Flush();
            SetVisible(false);
        });
        wac::CoreApplication::Resuming([](const wf::IInspectable&, const wf::IInspectable&) { SetVisible(true); });
    }

    void SetWindow(const wuc::CoreWindow& window) {
        g_window = window;
        try {
            auto view = wuv::ApplicationView::GetForCurrentView();
            // the whole screen, not the TV safe area the system would keep the app inside on a console
            view.SetDesiredBoundsMode(wuv::ApplicationViewBoundsMode::UseCoreWindow);
            if (!g_xbox) view.TryEnterFullScreenMode();
        } catch (...) {
        }
        // B on a console is the system's back, which would close the app: the launcher and the game take it
        wuc::SystemNavigationManager::GetForCurrentView().BackRequested(
            [](const wf::IInspectable&, const wuc::BackRequestedEventArgs& e) { e.Handled(true); });
        window.SizeChanged([](const wuc::CoreWindow&, const wuc::WindowSizeChangedEventArgs&) { UpdateSizes(); });
        // for the log: a console's guide or overlays take the focus without hiding the window
        window.Activated([](const wuc::CoreWindow&, const wuc::WindowActivatedEventArgs& e) {
            static const char* states[] = {"code activated", "deactivated", "pointer activated"};
            int s = int(e.WindowActivationState());
            LOGR("app: window %s", s >= 0 && s < 3 ? states[s] : "?");
        });
        window.VisibilityChanged(
            [](const wuc::CoreWindow&, const wuc::VisibilityChangedEventArgs& e) {
                if (!e.Visible()) uwp::ClearKeys();  // a key let go elsewhere never comes back up
                SetVisible(e.Visible());
            });
        window.Closed([](const wuc::CoreWindow&, const wuc::CoreWindowEventArgs&) {
            g_closing = true;
            g_visible_cv.notify_all();
        });
        window.KeyDown([](const wuc::CoreWindow&, const wuc::KeyEventArgs& e) {
            uwp::KeyEvent(uint32_t(e.VirtualKey()), true);
            std::lock_guard lock(app::UiLock());
            uwp::UiKeyEvent(uint32_t(e.VirtualKey()), true);
        });
        window.KeyUp([](const wuc::CoreWindow&, const wuc::KeyEventArgs& e) {
            uwp::KeyEvent(uint32_t(e.VirtualKey()), false);
            std::lock_guard lock(app::UiLock());
            uwp::UiKeyEvent(uint32_t(e.VirtualKey()), false);
        });
        // F10 and Alt are system keys: they come as accelerator keys, never as KeyDown / KeyUp
        window.Dispatcher().AcceleratorKeyActivated(
            [](const wuc::CoreDispatcher&, const wuc::AcceleratorKeyEventArgs& e) {
                auto type = e.EventType();
                bool down = type == wuc::CoreAcceleratorKeyEventType::SystemKeyDown;
                if (!down && type != wuc::CoreAcceleratorKeyEventType::SystemKeyUp) return;
                uint32_t vk = uint32_t(e.VirtualKey());
                uwp::KeyEvent(vk, down);
                std::lock_guard lock(app::UiLock());
                uwp::UiKeyEvent(vk, down);
                e.Handled(true);
            });
        window.CharacterReceived([](const wuc::CoreWindow&, const wuc::CharacterReceivedEventArgs& e) {
            std::lock_guard lock(app::UiLock());
            uwp::UiCharEvent(e.KeyCode());
        });
        UpdateSizes();
    }

    void Load(const winrt::hstring&) {}

    void Run() {
        g_window.Activate();
        Boot();
        app::Save();
        logx::Flush();
        // the guest's threads are not wound down one by one: the process ends with them
        TerminateProcess(GetCurrentProcess(), 0);
    }

    void Uninitialize() {}
};

}  // namespace

int __stdcall wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    winrt::init_apartment();
    AddVectoredExceptionHandler(0, OnException);
    g_local = std::filesystem::path(std::wstring(winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path()));
    g_install = std::filesystem::path(std::wstring(winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path()));
    try {
        g_xbox = winrt::Windows::System::Profile::AnalyticsInfo::VersionInfo().DeviceFamily() == L"Windows.Xbox";
    } catch (...) {
    }
    wac::CoreApplication::Run(winrt::make<App>());
    return 0;
}

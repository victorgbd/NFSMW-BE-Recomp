// The performance overlay, as the Xbox 360 port's (NFSMW-Recompiled, nativo/app/src/nfsmw_marcador_fps.cpp): a small
// box in a corner with the frame rate coloured against the cap, the frame time, the worst frame and the 1% low of the
// last second, a frame time graph with the cap's line, and under it the CPU's load (the process's, and its three
// busiest threads in % of one core: one near 100% is what holds the frame rate) and the GPU's (its busy time from
// timestamps, sdk/runtime/gpu/d3d12.cpp). It stands in for src/common/menu.cpp's counter on the same settings: FPS
// COUNTER turns it on (View + X or F2 too), FPS COUNTER POSITION places it, the CPU and GPU part follows fps_usage.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <tlhelp32.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <string>
#include <unordered_map>
#include <vector>

#include <imgui.h>

#include "app/app.h"
#include "core/diag.h"
#include "core/log.h"
#include "common/options.h"
#include "uwp.h"

namespace app {
extern std::atomic<uint64_t> g_pace_ns;  // main_uwp.cpp's Pace: time it held the title back
}

namespace gpu {
uint64_t GpuBusyNs();  // sdk/runtime/gpu/d3d12.cpp
}

namespace uwp {

int Language();  // launcher_uwp.cpp: the launcher's language, its Lang (0 English, 1 Spanish...)

namespace {

using Clock = std::chrono::steady_clock;

constexpr int kRing = 256;    // frame times kept
constexpr int kGraph = 120;   // frames on the graph
constexpr double kStatsEveryMs = 500;

struct Stats {
    double fps = 0, avg_ms = 0, max_ms = 0, low_fps = 0;
};

struct Thread {
    std::string name;
    float percent = 0;
};

struct Load {
    bool cpu_valid = false, gpu_valid = false;
    float cpu = 0, cores_used = 0, gpu = 0, gpu_ms = 0;
    uint32_t cores = 0;
    std::vector<Thread> threads;
};

// render thread only
Clock::time_point g_times[kRing];
uint64_t g_frames = 0;
Clock::time_point g_last_stats;
Stats g_stats;
Load g_load;
std::array<float, kGraph> g_graph{};

// the cap the colours are measured against: the frame rate cap, or the display's refresh rate
double Target() {
    uint32_t cap = app::Get().fps_cap;
    if (cap >= 10) return double(cap);
    float hz = RefreshRate();
    return hz >= 24 ? double(hz) : 60.0;
}

double Ms(Clock::time_point a, Clock::time_point b) { return std::chrono::duration<double, std::milli>(b - a).count(); }

void MeasureFrames(Clock::time_point now) {
    uint64_t n = g_frames;
    Stats s;
    if (n >= 2 && Ms(g_times[(n - 1) % kRing], now) < 1000) {
        // the newest frames whose gaps add up to a second
        double sum = 0, worst = 0;
        int count = 0;
        std::vector<double> gaps;
        for (uint64_t i = n - 1; i >= 1 && n - i < kRing; i--) {
            double gap = Ms(g_times[(i - 1) % kRing], g_times[i % kRing]);
            if (gap <= 0 || gap > 5000) break;
            gaps.push_back(gap);
            if (sum < 1000) {
                sum += gap;
                worst = std::max(worst, gap);
                count++;
            }
        }
        if (count) {
            s.fps = count * 1000.0 / sum;
            s.avg_ms = sum / count;
            s.max_ms = worst;
            // the slowest 1%, at least one frame, of what is held
            std::sort(gaps.begin(), gaps.end(), std::greater<>());
            size_t slow = std::max<size_t>(1, gaps.size() / 100);
            double mean = 0;
            for (size_t i = 0; i < slow; i++) mean += gaps[i];
            mean /= double(slow);
            s.low_fps = mean > 0 ? 1000.0 / mean : 0;
        }
    }
    g_stats = s;
}

uint64_t FileTime(const FILETIME& f) { return ULARGE_INTEGER{{f.dwLowDateTime, f.dwHighDateTime}}.QuadPart; }

void MeasureLoad(double wall_ms) {
    static uint64_t last_process = 0;
    static uint64_t last_gpu = 0;
    static uint64_t last_frames = 0;
    static std::unordered_map<DWORD, uint64_t> last_threads;
    static bool primed = false;
    Load l;
    SYSTEM_INFO si{};
    GetNativeSystemInfo(&si);
    l.cores = std::max<DWORD>(1, si.dwNumberOfProcessors);
    double wall_100ns = wall_ms * 10000.0;

    FILETIME c, e, k, u;
    uint64_t process = 0;
    if (GetProcessTimes(GetCurrentProcess(), &c, &e, &k, &u)) process = FileTime(k) + FileTime(u);
    if (primed && process >= last_process && wall_100ns > 0) {
        l.cores_used = float(double(process - last_process) / wall_100ns);
        l.cpu = std::min(100.0f, l.cores_used / float(l.cores) * 100.0f);
        l.cpu_valid = true;
    }
    last_process = process;

    // each thread of the process, its time since the last look
    std::unordered_map<DWORD, uint64_t> now_threads;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap != INVALID_HANDLE_VALUE) {
        THREADENTRY32 te{};
        te.dwSize = sizeof(te);
        DWORD self = GetCurrentProcessId();
        std::vector<Thread> all;
        for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te)) {
            if (te.th32OwnerProcessID != self) continue;
            HANDLE h = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, te.th32ThreadID);
            if (!h) continue;
            if (GetThreadTimes(h, &c, &e, &k, &u)) {
                uint64_t busy = FileTime(k) + FileTime(u);
                now_threads[te.th32ThreadID] = busy;
                auto it = last_threads.find(te.th32ThreadID);
                if (primed && it != last_threads.end() && busy >= it->second && wall_100ns > 0) {
                    Thread t;
                    t.percent = float(double(busy - it->second) / wall_100ns * 100.0);
                    PWSTR name = nullptr;
                    if (SUCCEEDED(GetThreadDescription(h, &name)) && name && name[0]) t.name = Utf8(name);
                    if (name) LocalFree(name);
                    if (t.name.empty()) t.name = "#" + std::to_string(te.th32ThreadID);
                    all.push_back(std::move(t));
                }
            }
            CloseHandle(h);
        }
        CloseHandle(snap);
        std::sort(all.begin(), all.end(), [](const Thread& a, const Thread& b) { return a.percent > b.percent; });
        if (all.size() > 3) all.resize(3);
        l.threads = std::move(all);
    }
    last_threads = std::move(now_threads);

    uint64_t gpu = gpu::GpuBusyNs();
    if (primed && gpu > last_gpu && wall_ms > 0) {
        double busy_ms = double(gpu - last_gpu) / 1e6;
        l.gpu = float(std::min(100.0, busy_ms / wall_ms * 100.0));
        uint64_t frames = g_frames - last_frames;
        l.gpu_ms = frames ? float(busy_ms / double(frames)) : 0;
        l.gpu_valid = true;
    }
    last_gpu = gpu;
    last_frames = g_frames;
    primed = true;
    g_load = std::move(l);
}

// XBE_PERF (a file perf in LocalState): every thread's share of a core over the last 2 s, the busiest first, in the
// log; the overlay shows the top three only, and only while it is on
void LogThreads() {
    static Clock::time_point last = Clock::now();
    static std::unordered_map<DWORD, uint64_t> before;
    Clock::time_point now = Clock::now();
    double wall_ms = Ms(last, now);
    if (wall_ms < 2000) return;
    last = now;
    double wall_100ns = wall_ms * 10000.0;
    std::unordered_map<DWORD, uint64_t> after;
    std::vector<Thread> all;
    FILETIME c, e, k, u;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE) return;
    THREADENTRY32 te{};
    te.dwSize = sizeof(te);
    DWORD self = GetCurrentProcessId();
    double total = 0;
    for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te)) {
        if (te.th32OwnerProcessID != self) continue;
        HANDLE h = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, te.th32ThreadID);
        if (!h) continue;
        if (GetThreadTimes(h, &c, &e, &k, &u)) {
            uint64_t busy = FileTime(k) + FileTime(u);
            after[te.th32ThreadID] = busy;
            auto it = before.find(te.th32ThreadID);
            if (it != before.end() && busy >= it->second) {
                Thread t;
                t.percent = float(double(busy - it->second) / wall_100ns * 100.0);
                total += t.percent;
                PWSTR name = nullptr;
                if (SUCCEEDED(GetThreadDescription(h, &name)) && name && name[0]) t.name = Utf8(name);
                if (name) LocalFree(name);
                if (t.name.empty()) t.name = "#" + std::to_string(te.th32ThreadID);
                if (t.percent >= 1.0f) all.push_back(std::move(t));
            }
        }
        CloseHandle(h);
    }
    CloseHandle(snap);
    bool primed = !before.empty();
    before = std::move(after);
    if (!primed) return;
    std::sort(all.begin(), all.end(), [](const Thread& a, const Thread& b) { return a.percent > b.percent; });
    std::string line;
    char buf[96];
    for (size_t i = 0; i < all.size() && i < 10; i++) {
        snprintf(buf, sizeof(buf), "%s%s %.0f%%", i ? ", " : "", all[i].name.c_str(), all[i].percent);
        line += buf;
    }
    uint64_t pace = app::g_pace_ns.exchange(0);
    LOGR("perf: threads (%.0f%% of a core in all): %s | frame cap waited %.1f ms a second", total, line.c_str(),
         pace / 1e6 / (wall_ms / 1000.0));
}

ImVec4 RateColour(double fps, double target) {
    if (fps >= target * 0.95) return ImVec4(0.45f, 0.95f, 0.45f, 1.0f);
    if (fps >= target * 0.75) return ImVec4(1.0f, 0.85f, 0.3f, 1.0f);
    return ImVec4(1.0f, 0.4f, 0.35f, 1.0f);
}

ImVec4 LoadColour(float p) {
    if (p < 70) return ImVec4(0.45f, 0.95f, 0.45f, 1.0f);
    if (p < 90) return ImVec4(1.0f, 0.85f, 0.3f, 1.0f);
    return ImVec4(1.0f, 0.4f, 0.35f, 1.0f);
}

// the font at a size in pixels, through the window's scale (ImGui 1.91 has one size a font)
void FontPx(float px) {
    ImGuiIO& io = ImGui::GetIO();
    ImFont* f = ImGui::GetFont();
    float base = f ? f->FontSize * io.FontGlobalScale : 13.0f;
    ImGui::SetWindowFontScale(base > 0 ? px / base : 1.0f);
}

// src/common/menu.cpp's FpsPosition
enum : uint32_t { kTop, kTopLeft, kTopRight, kBottomLeft, kBottom, kBottomRight };

std::atomic<bool> g_chord_held{false};

}  // namespace

bool OverlayChord(const RawPad& pad) {
    bool both = (pad.buttons & (kView | kX)) == (kView | kX);
    bool fire = both && !g_chord_held.load();
    g_chord_held = both;
    return fire;
}

void ToggleOverlay() {
    game::Options& o = game::Opt();
    o.fps_counter = !o.fps_counter;
    app::Save();
}

void DrawOverlay() {
    Clock::time_point now = Clock::now();
    g_times[g_frames % kRing] = now;
    g_frames++;
    if (g_frames >= 2) {
        std::rotate(g_graph.begin(), g_graph.begin() + 1, g_graph.end());
        g_graph.back() = float(Ms(g_times[(g_frames - 2) % kRing], now));
    }
    double since = Ms(g_last_stats, now);
    if (since >= kStatsEveryMs) {
        MeasureFrames(now);
        const game::Options& o = game::Opt();
        if (o.fps_counter && o.fps_usage) MeasureLoad(since);
        g_last_stats = now;
    }
    if (diag::Perf()) LogThreads();

    const game::Options& o = game::Opt();
    if (!o.fps_counter) return;
    // in the launcher's language, ASCII: the game's font has only Latin-1 (Japanese, Korean and Chinese get English)
    enum { kLow, kCores, kCpuMeasuring, kPerFrame, kGpuMeasuring };
    static const char* const kText[7][5] = {
        {"max %.1f ms   1%% low %.0f fps", "%.1f of %u cores", "CPU: measuring", "%.1f ms/frame", "GPU: measuring"},
        {"max %.1f ms   1%% bajo %.0f fps", "%.1f de %u nucleos", "CPU: midiendo", "%.1f ms/fotograma",
         "GPU: midiendo"},
        {"max %.1f ms   1%% baixo %.0f fps", "%.1f de %u nucleos", "CPU: medindo", "%.1f ms/quadro", "GPU: medindo"},
        {"max %.1f ms   1%% minimo %.0f fps", "%.1f di %u core", "CPU: misurazione", "%.1f ms/fotogramma",
         "GPU: misurazione"},
        {"max %.1f ms   1%% Tief %.0f fps", "%.1f von %u Kernen", "CPU: wird gemessen", "%.1f ms/Bild",
         "GPU: wird gemessen"},
        {"max %.1f ms   1%% bas %.0f fps", "%.1f sur %u coeurs", "CPU: mesure", "%.1f ms/image", "GPU: mesure"},
        {"max %.1f ms   1%% min. %.0f fps", "%.1f z %u rdzeni", "CPU: pomiar", "%.1f ms/klatka", "GPU: pomiar"},
    };
    int lang = Language();
    const char* const* tx = kText[lang >= 0 && lang < 7 ? lang : 0];
    ImGuiIO& io = ImGui::GetIO();
    const float scale = std::clamp(io.DisplaySize.y / 1080.0f, 0.6f, 2.0f);
    // 3% in from the edge: some TVs crop the picture's edges (overscan)
    const float margin = 0.03f * io.DisplaySize.y;
    ImVec2 pos(margin, margin), pivot(0, 0);
    switch (o.fps_position) {
        case kTop: pos = ImVec2(io.DisplaySize.x * 0.5f, margin), pivot = ImVec2(0.5f, 0); break;
        case kTopRight: pos = ImVec2(io.DisplaySize.x - margin, margin), pivot = ImVec2(1, 0); break;
        case kBottomLeft: pos = ImVec2(margin, io.DisplaySize.y - margin), pivot = ImVec2(0, 1); break;
        case kBottom: pos = ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y - margin), pivot = ImVec2(0.5f, 1); break;
        case kBottomRight: pos = ImVec2(io.DisplaySize.x - margin, io.DisplaySize.y - margin), pivot = ImVec2(1, 1); break;
        default: break;
    }
    ImGui::SetNextWindowPos(pos, ImGuiCond_Always, pivot);
    ImGui::SetNextWindowBgAlpha(0.55f);
    constexpr ImGuiWindowFlags kFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
                                        ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove |
                                        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize |
                                        ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoBringToFrontOnFocus;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f * scale, 6.0f * scale));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 4.0f * scale);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_PlotLines, ImVec4(0.78f, 0.83f, 0.30f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0, 0, 0.35f));
    if (ImGui::Begin("##fps_overlay", nullptr, kFlags)) {
        const double target = Target();
        const Stats& s = g_stats;
        FontPx(24.0f * scale);
        ImGui::TextColored(RateColour(s.fps, target), "%.0f fps", s.fps);
        ImGui::SameLine();
        ImGui::Text("%.1f ms", s.avg_ms);
        FontPx(18.0f * scale);
        ImGui::TextDisabled(tx[kLow], s.max_ms,
                            s.low_fps);
        float top = float(2000.0 / target);
        for (float v : g_graph) top = std::max(top, v);
        ImGui::PlotLines("##ft", g_graph.data(), kGraph, 0, nullptr, 0.0f, top, ImVec2(220.0f * scale, 40.0f * scale));
        // the cap's frame time
        ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        float y = b.y - (b.y - a.y) * float(1000.0 / target) / top;
        ImGui::GetWindowDrawList()->AddLine(ImVec2(a.x, y), ImVec2(b.x, y), IM_COL32(255, 255, 255, 70));
        if (o.fps_usage) {
            const Load& l = g_load;
            ImGui::Spacing();
            FontPx(20.0f * scale);
            if (l.cpu_valid) {
                ImGui::TextColored(LoadColour(l.cpu), "CPU %.0f %%", l.cpu);
                ImGui::SameLine();
                ImGui::TextDisabled(tx[kCores], l.cores_used, l.cores);
            } else {
                ImGui::TextDisabled("%s", tx[kCpuMeasuring]);
            }
            FontPx(18.0f * scale);
            for (const Thread& t : l.threads) {
                ImGui::TextColored(LoadColour(t.percent), "%3.0f %%", t.percent);
                ImGui::SameLine();
                ImGui::TextDisabled("%.28s", t.name.c_str());
            }
            FontPx(20.0f * scale);
            if (l.gpu_valid) {
                ImGui::TextColored(LoadColour(l.gpu), "GPU %.0f %%", l.gpu);
                ImGui::SameLine();
                ImGui::TextDisabled(tx[kPerFrame], l.gpu_ms);
            } else {
                ImGui::TextDisabled("%s", tx[kGpuMeasuring]);
            }
        }
    }
    ImGui::End();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(3);
}

}  // namespace uwp

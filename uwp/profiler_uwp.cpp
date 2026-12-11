// A sampling profiler for the console, where no other is at hand: with a file profile in LocalState (its text the
// threads' names, comma separated; empty: "render,guest 14"), a thread stops each named thread about every
// millisecond, walks its stack and lets it go. Every 20 s the stacks seen are written to LocalState\logs\profile.txt,
// counted by stack, each frame as module index and offset; tools/profile.py names them from the linker map.
// The stacks are walked while the thread is stopped, so nothing is allocated then: the stopped thread may hold the
// heap's lock. Modules are named after it is let go.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <tlhelp32.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "core/log.h"
#include "uwp.h"

namespace uwp {

namespace {

constexpr int kDepth = 32;
constexpr double kWindowSeconds = 20.0;

struct Sample {
    uint8_t thread;
    uint8_t depth;
    uint64_t pc[kDepth];
};

struct Target {
    std::string name;
    HANDLE handle = nullptr;
    DWORD id = 0;
    uint64_t samples = 0;
};

std::string Utf8(const wchar_t* w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
    std::string s(size_t(std::max(n, 1)) - 1, '\0');
    if (n > 1) WideCharToMultiByte(CP_UTF8, 0, w, -1, s.data(), n, nullptr, nullptr);
    return s;
}

// the threads of this process named as asked, opened to be stopped and read
void FindTargets(std::vector<Target>& targets) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE) return;
    THREADENTRY32 te{};
    te.dwSize = sizeof(te);
    DWORD self = GetCurrentProcessId();
    for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te)) {
        if (te.th32OwnerProcessID != self || te.th32ThreadID == GetCurrentThreadId()) continue;
        HANDLE h = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_LIMITED_INFORMATION, FALSE,
                              te.th32ThreadID);
        if (!h) continue;
        PWSTR wname = nullptr;
        std::string name;
        if (SUCCEEDED(GetThreadDescription(h, &wname)) && wname) name = Utf8(wname);
        if (wname) LocalFree(wname);
        bool kept = false;
        for (Target& t : targets) {
            if (!t.handle && name == t.name) {
                t.handle = h;
                t.id = te.th32ThreadID;
                kept = true;
                LOGR("profile: sampling %s (thread %lu)", name.c_str(), (unsigned long)te.th32ThreadID);
                break;
            }
        }
        if (!kept) CloseHandle(h);
    }
    CloseHandle(snap);
}

// the thread's stack, from its stopped context; no allocation
int Walk(HANDLE h, uint64_t* pc) {
    CONTEXT ctx{};
    ctx.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
    if (!GetThreadContext(h, &ctx)) return 0;
    int n = 0;
    for (; n < kDepth && ctx.Rip; n++) {
        pc[n] = ctx.Rip;
        DWORD64 base = 0;
        PRUNTIME_FUNCTION fe = RtlLookupFunctionEntry(ctx.Rip, &base, nullptr);
        if (fe) {
            PVOID data = nullptr;
            DWORD64 frame = 0;
            RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, ctx.Rip, fe, &ctx, &data, &frame, nullptr);
        } else {
            // a leaf with no unwind data: its return address is on top
            if (!ctx.Rsp) break;
            ctx.Rip = *reinterpret_cast<const DWORD64*>(ctx.Rsp);
            ctx.Rsp += 8;
        }
    }
    return n;
}

void Dump(const std::vector<Target>& targets, const std::vector<Sample>& samples, double seconds) {
    // modules by address, each address resolved once (after the threads are going again)
    struct Module {
        std::string name;
        uint64_t base;
    };
    std::vector<Module> modules;
    std::unordered_map<uint64_t, std::pair<int, uint32_t>> where;
    std::map<HMODULE, int> index;
    auto resolve = [&](uint64_t a) -> std::pair<int, uint32_t> {
        auto it = where.find(a);
        if (it != where.end()) return it->second;
        HMODULE m = nullptr;
        std::pair<int, uint32_t> r{-1, 0};
        if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               reinterpret_cast<LPCWSTR>(a), &m) &&
            m) {
            auto mi = index.find(m);
            if (mi == index.end()) {
                wchar_t path[MAX_PATH] = {};
                GetModuleFileNameW(m, path, MAX_PATH);
                std::string name = Utf8(path);
                if (size_t slash = name.find_last_of("\\/"); slash != std::string::npos) name = name.substr(slash + 1);
                mi = index.emplace(m, int(modules.size())).first;
                modules.push_back({name, uint64_t(m)});
            }
            r = {mi->second, uint32_t(a - uint64_t(m))};
        }
        where.emplace(a, r);
        return r;
    };
    std::map<std::string, uint64_t> stacks;
    for (const Sample& s : samples) {
        std::string key = std::to_string(s.thread);
        char buf[32];
        for (int i = 0; i < s.depth; i++) {
            auto [m, off] = resolve(s.pc[i]);
            snprintf(buf, sizeof(buf), " %d:%X", m, off);
            key += buf;
        }
        stacks[key]++;
    }
    std::filesystem::path out = uwp::LocalState() / "logs" / "profile.txt";
    std::filesystem::path tmp = out;
    tmp += ".tmp";
    {
        std::ofstream f(tmp, std::ios::trunc);
        f << "seconds " << seconds << "\n";
        for (size_t i = 0; i < targets.size(); i++) f << "thread " << i << " " << targets[i].name << "\n";
        for (size_t i = 0; i < modules.size(); i++)
            f << "module " << i << " " << modules[i].name << " " << std::hex << modules[i].base << std::dec << "\n";
        for (const auto& [k, n] : stacks) f << "stack " << n << " " << k << "\n";
    }
    std::error_code ec;
    std::filesystem::rename(tmp, out, ec);
    LOGR("profile: %zu samples, %zu stacks in %.1f s written", samples.size(), stacks.size(), seconds);
}

void Run(std::vector<Target> targets) {
    std::vector<Sample> samples;
    samples.reserve(size_t(kWindowSeconds * 1000 * targets.size() * 1.2));
    auto window = std::chrono::steady_clock::now();
    for (int looks = 0;; looks++) {
        // threads that are not up yet are looked for again now and then
        bool missing = false;
        for (const Target& t : targets) missing |= !t.handle;
        if (missing && looks % 2000 == 0) FindTargets(targets);
        for (size_t i = 0; i < targets.size(); i++) {
            Target& t = targets[i];
            if (!t.handle) continue;
            if (samples.size() == samples.capacity()) break;
            if (SuspendThread(t.handle) == DWORD(-1)) continue;
            Sample& s = samples.emplace_back();
            s.thread = uint8_t(i);
            s.depth = uint8_t(Walk(t.handle, s.pc));
            ResumeThread(t.handle);
            if (!s.depth) samples.pop_back();
        }
        Sleep(1);
        double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - window).count();
        if (el >= kWindowSeconds) {
            if (!samples.empty()) Dump(targets, samples, el);
            samples.clear();
            window = std::chrono::steady_clock::now();
        }
    }
}

}  // namespace

void StartProfiler() {
    std::error_code ec;
    std::filesystem::path flag = uwp::LocalState() / "profile";
    if (!std::filesystem::exists(flag, ec)) return;
    std::string text;
    {
        std::ifstream f(flag);
        std::getline(f, text);
    }
    if (text.empty()) text = "render,guest 14";
    std::vector<Target> targets;
    size_t at = 0;
    while (at <= text.size() && targets.size() < 8) {
        size_t comma = text.find(',', at);
        std::string name = text.substr(at, comma == std::string::npos ? std::string::npos : comma - at);
        while (!name.empty() && (name.back() == '\r' || name.back() == ' ')) name.pop_back();
        while (!name.empty() && name.front() == ' ') name.erase(name.begin());
        if (!name.empty()) targets.push_back({name});
        if (comma == std::string::npos) break;
        at = comma + 1;
    }
    LOGR("profile: on, %zu threads", targets.size());
    std::thread(Run, std::move(targets)).detach();
}

}  // namespace uwp

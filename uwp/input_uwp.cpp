// Controllers through Windows.Gaming.Input: on a console every pad is a Gamepad, and a PC's Xbox and most other
// controllers are too. A pad keeps the lowest free port from when it is first seen until it goes. The CONTROLLER
// page's bindings (common/pad_binds.h): an input of the pad, bound to an action, presses that action alone.
//
// The keyboard's bindings (common/mouse_keyboard.h) are not offered on a console: its page lists nothing.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Gaming.Input.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>

#include "app/app.h"
#include "common/menu.h"
#include "common/options.h"
#include "common/pad_binds.h"
#include "core/input.h"
#include "core/log.h"
#include "uwp.h"

namespace wgi = winrt::Windows::Gaming::Input;

namespace uwp {

namespace {

std::mutex g_lock;
wgi::Gamepad g_pads[4] = {nullptr, nullptr, nullptr, nullptr};
bool g_subscribed = false;

void Place(const wgi::Gamepad& pad) {
    for (auto& p : g_pads)
        if (p == pad) return;
    for (int i = 0; i < 4; i++)
        if (!g_pads[i]) {
            g_pads[i] = pad;
            LOGI("input: controller %d connected", i + 1);
            return;
        }
}

void Subscribe() {
    if (g_subscribed) return;
    g_subscribed = true;
    wgi::Gamepad::GamepadAdded([](const auto&, const wgi::Gamepad& pad) {
        std::lock_guard lock(g_lock);
        Place(pad);
    });
    wgi::Gamepad::GamepadRemoved([](const auto&, const wgi::Gamepad& pad) {
        std::lock_guard lock(g_lock);
        for (int i = 0; i < 4; i++)
            if (g_pads[i] == pad) {
                g_pads[i] = nullptr;
                LOGI("input: controller %d disconnected", i + 1);
            }
    });
    // the pads already there are listed once the events are hooked: Gamepads() is empty until then
    for (const auto& pad : wgi::Gamepad::Gamepads()) Place(pad);
}

RawPad Convert(const wgi::GamepadReading& r) {
    RawPad p;
    p.connected = true;
    p.buttons = uint32_t(r.Buttons);
    p.lx = float(r.LeftThumbstickX);
    p.ly = float(r.LeftThumbstickY);
    p.rx = float(r.RightThumbstickX);
    p.ry = float(r.RightThumbstickY);
    p.lt = float(r.LeftTrigger);
    p.rt = float(r.RightTrigger);
    return p;
}

}  // namespace

RawPad ReadPad(int port) {
    std::lock_guard lock(g_lock);
    Subscribe();
    if (port < 0 || port >= 4 || !g_pads[port]) return {};
    try {
        return Convert(g_pads[port].GetCurrentReading());
    } catch (...) {
        return {};
    }
}

RawPad ReadAnyPad() {
    RawPad first;
    for (int i = 0; i < 4; i++) {
        RawPad p = ReadPad(i);
        if (!p.connected) continue;
        if (p.buttons || std::fabs(p.lx) > 0.3f || std::fabs(p.ly) > 0.3f || p.lt > 0.3f || p.rt > 0.3f) return p;
        if (!first.connected) first = p;
    }
    return first;
}

// the keyboard's keys held now, by virtual key: the window's thread sets them, the game's pad read takes them
std::atomic<bool> g_keys[256];

void KeyEvent(uint32_t vk, bool down) {
    if (vk < 256) g_keys[vk].store(down, std::memory_order_relaxed);
}

void ClearKeys() {
    for (auto& k : g_keys) k.store(false, std::memory_order_relaxed);
}

bool KeyHeld(uint32_t vk) { return vk < 256 && g_keys[vk].load(std::memory_order_relaxed); }

bool PanelChord(const RawPad& pad) {
    static bool held = false;
    bool both = (pad.buttons & (kLeftThumb | kRightThumb)) == (kLeftThumb | kRightThumb);
    bool fire = both && !held;
    held = both;
    return fire;
}

}  // namespace uwp

namespace input {

namespace {

// codes as Android's (upstream's native/input.cpp): 0-7 analog A B X Y black white LT RT, 8-15 the button bits (dpad up down
// left right, start, back, thumbs), 16-19 the left stick up down left right, 20-23 the right's
constexpr int kFirstBit = 8;
constexpr int kFirstStick = 16;
constexpr int kCodes = 24;
// the pad's own input each code is read from; the bumpers are the game's White (LB) / Black (RB), the triggers its LT / RT
constexpr const char* kCodeNames[kCodes] = {
    "A", "B", "X", "Y", "RB", "LB", "LT", "RT", "DPAD UP", "DPAD DOWN", "DPAD LEFT", "DPAD RIGHT", "MENU", "VIEW",
    "LS", "RS", "LEFT STICK UP", "LEFT STICK DOWN", "LEFT STICK LEFT", "LEFT STICK RIGHT", "RIGHT STICK UP",
    "RIGHT STICK DOWN", "RIGHT STICK LEFT", "RIGHT STICK RIGHT"};

struct PadTarget {
    Action action;
    int code;
};
constexpr PadTarget kPadActions[] = {
    {{"button_a", "A", "A"}, 0},
    {{"button_b", "B", "B"}, 1},
    {{"button_x", "X", "X"}, 2},
    {{"button_y", "Y", "Y"}, 3},
    {{"button_black", "BLACK", "RB"}, 4},
    {{"button_white", "WHITE", "LB"}, 5},
    {{"trigger_left", "LEFT TRIGGER", "LT"}, 6},
    {{"trigger_right", "RIGHT TRIGGER", "RT"}, 7},
    {{"dpad_up", "DPAD UP", "DPAD UP"}, 8},
    {{"dpad_down", "DPAD DOWN", "DPAD DOWN"}, 9},
    {{"dpad_left", "DPAD LEFT", "DPAD LEFT"}, 10},
    {{"dpad_right", "DPAD RIGHT", "DPAD RIGHT"}, 11},
    {{"start", "START", "MENU"}, 12},
    {{"back", "BACK", "VIEW"}, 13},
    {{"thumb_left", "LEFT THUMB", "LS"}, 14},
    {{"thumb_right", "RIGHT THUMB", "RS"}, 15},
    {{"move_up", "LEFT STICK UP", "LEFT STICK UP"}, 16},
    {{"move_down", "LEFT STICK DOWN", "LEFT STICK DOWN"}, 17},
    {{"move_left", "LEFT STICK LEFT", "LEFT STICK LEFT"}, 18},
    {{"move_right", "LEFT STICK RIGHT", "LEFT STICK RIGHT"}, 19},
    {{"look_up", "RIGHT STICK UP", "RIGHT STICK UP"}, 20},
    {{"look_down", "RIGHT STICK DOWN", "RIGHT STICK DOWN"}, 21},
    {{"look_left", "RIGHT STICK LEFT", "RIGHT STICK LEFT"}, 22},
    {{"look_right", "RIGHT STICK RIGHT", "RIGHT STICK RIGHT"}, 23},
};
constexpr size_t kPadCount = std::size(kPadActions);

// a binding: the pad's input by code, saved as "pad <code>"; -2 unbound, -1 the default
std::mutex g_bind_lock;
std::array<int, kPadCount> g_binds = [] {
    std::array<int, kPadCount> a{};
    a.fill(-1);
    return a;
}();
std::atomic<bool> g_menu_mode{true};

int Parse(const std::string& text) {
    if (text == "unbound") return -2;
    int code = -1;
    if (std::sscanf(text.c_str(), "pad %d", &code) == 1 && code >= 0 && code < kCodes) return code;
    return -1;
}

std::string Text(int code) { return code == -2 ? "unbound" : code >= 0 ? "pad " + std::to_string(code) : ""; }

// how far each code is pressed on this reading, 0 to 1
std::array<float, kCodes> Presses(const uwp::RawPad& r) {
    std::array<float, kCodes> v{};
    auto on = [&](uint32_t b) { return (r.buttons & b) ? 1.0f : 0.0f; };
    v[0] = on(uwp::kA);
    v[1] = on(uwp::kB);
    v[2] = on(uwp::kX);
    v[3] = on(uwp::kY);
    v[4] = on(uwp::kRightShoulder);
    v[5] = on(uwp::kLeftShoulder);
    v[6] = r.lt;
    v[7] = r.rt;
    v[8] = on(uwp::kDpadUp);
    v[9] = on(uwp::kDpadDown);
    v[10] = on(uwp::kDpadLeft);
    v[11] = on(uwp::kDpadRight);
    v[12] = on(uwp::kMenu);
    v[13] = on(uwp::kView);
    v[14] = on(uwp::kLeftThumb);
    v[15] = on(uwp::kRightThumb);
    v[16] = std::max(r.ly, 0.0f);
    v[17] = std::max(-r.ly, 0.0f);
    v[18] = std::max(-r.lx, 0.0f);
    v[19] = std::max(r.lx, 0.0f);
    v[20] = std::max(r.ry, 0.0f);
    v[21] = std::max(-r.ry, 0.0f);
    v[22] = std::max(-r.rx, 0.0f);
    v[23] = std::max(r.rx, 0.0f);
    return v;
}

// the pad's report from how far each code is pressed: each action takes its source's press
Pad Build(const std::array<float, kCodes>& v, const std::array<int, kPadCount>& binds) {
    Pad p;
    p.connected = true;
    float dirs[8] = {};
    // an input bound elsewhere no longer presses its own action
    std::array<bool, kCodes> claimed{};
    for (size_t a = 0; a < kPadCount; a++)
        if (binds[a] >= 0 && binds[a] != kPadActions[a].code) claimed[size_t(binds[a])] = true;
    for (size_t a = 0; a < kPadCount; a++) {
        int code = kPadActions[a].code;
        int src = binds[a] == -1 ? (claimed[size_t(code)] ? -2 : code) : binds[a];
        float value = src >= 0 ? v[size_t(src)] : 0.0f;
        if (value <= 0) continue;
        if (code < kFirstBit) p.analog[code] = std::max(p.analog[code], uint8_t(std::min(value, 1.0f) * 255.0f));
        else if (code < kFirstStick) p.buttons |= uint16_t((value >= 0.5f) << (code - kFirstBit));
        else dirs[code - kFirstStick] = std::max(dirs[code - kFirstStick], std::min(value, 1.0f));
    }
    auto axis = [](float v) { return int16_t(std::clamp(v * 32767.0f, -32768.0f, 32767.0f)); };
    p.ly = axis(dirs[0] - dirs[1]);
    p.lx = axis(dirs[3] - dirs[2]);
    p.ry = axis(dirs[4] - dirs[5]);
    p.rx = axis(dirs[7] - dirs[6]);
    return p;
}

}  // namespace

void StartRemotePad();
void Init() {
    (void)uwp::ReadPad(0);
    StartRemotePad();
}

Pad Poll(int port) {
    uwp::RawPad r = uwp::ReadPad(port);
    Pad p;
    if (r.connected) {
        // both sticks clicked: the settings panel (F10 on a PC), not a press for the game
        if (port == 0 && uwp::PanelChord(r)) app::ToggleMenu();
        // View + X: the performance overlay, as the 360 port's; neither press reaches the game while both are held
        if (port == 0 && uwp::OverlayChord(r)) uwp::ToggleOverlay();
        if ((r.buttons & (uwp::kView | uwp::kX)) == (uwp::kView | uwp::kX)) r.buttons &= ~(uwp::kView | uwp::kX);
        std::array<int, kPadCount> binds;
        if (g_menu_mode) {
            binds.fill(-1);
        } else {
            std::lock_guard lock(g_bind_lock);
            binds = g_binds;
        }
        p = Build(Presses(r), binds);
    }
    if (app::kGame.pad) app::kGame.pad(port, p);
    return p;
}

void Rumble(int port, uint16_t left, uint16_t right) {
    if (app::kGame.rumble) app::kGame.rumble(port, left, right);
    std::lock_guard lock(uwp::g_lock);
    if (port < 0 || port >= 4 || !uwp::g_pads[port]) return;
    wgi::GamepadVibration v{};
    v.LeftMotor = left / 65535.0;
    v.RightMotor = right / 65535.0;
    try {
        uwp::g_pads[port].Vibration(v);
    } catch (...) {
    }
}

// ---- the CONTROLLER page
void SetPadMenuMode(bool menu) { g_menu_mode = menu; }

const Action* PadActions(size_t* count) {
    static const auto list = [] {
        std::array<Action, kPadCount> a{};
        for (size_t i = 0; i < kPadCount; i++) a[i] = kPadActions[i].action;
        return a;
    }();
    *count = kPadCount;
    return list.data();
}

std::string PadBinding(size_t action) {
    if (action >= kPadCount) return {};
    std::lock_guard lock(g_bind_lock);
    int b = g_binds[action];
    return b == -2 ? "UNBOUND" : b >= 0 ? kCodeNames[b] : "";
}

void PadBind(size_t action, const std::string& source) {
    if (action >= kPadCount) return;
    int code = source.empty() ? -1 : Parse(source);
    if (!source.empty() && code == -1) return;
    {
        std::lock_guard lock(g_bind_lock);
        // the input leaves any other action it pressed
        if (code >= 0)
            for (size_t a = 0; a < kPadCount; a++)
                if (a != action && (g_binds[a] == code || (g_binds[a] == -1 && kPadActions[a].code == code)))
                    g_binds[a] = -2;
        g_binds[action] = code;
        auto& saved = game::Opt().pad;
        for (size_t a = 0; a < kPadCount; a++) {
            if (g_binds[a] != -1) saved[kPadActions[a].action.id] = Text(g_binds[a]);
            else saved.erase(kPadActions[a].action.id);
        }
    }
    app::Save();
}

void ResetPadBindings() {
    game::Opt().pad.clear();
    LoadPadBindings();
    app::Save();
}

void LoadPadBindings() {
    std::lock_guard lock(g_bind_lock);
    const auto& saved = game::Opt().pad;
    for (size_t i = 0; i < kPadCount; i++) {
        auto it = saved.find(kPadActions[i].action.id);
        g_binds[i] = it != saved.end() ? Parse(it->second) : -1;
    }
}

std::string PressedPadInput() {
    for (int port = 0; port < 4; port++) {
        uwp::RawPad r = uwp::ReadPad(port);
        if (!r.connected) continue;
        auto v = Presses(r);
        for (int code = 0; code < kCodes; code++)
            if (v[size_t(code)] > (code >= kFirstStick ? 0.6f : 0.5f)) return Text(code);
    }
    return {};
}

// ---- the keyboard (common/mouse_keyboard.h): fixed keys onto port 0's pad, for a PC or a USB keyboard on the console;
// no bindings page. Arrows the dpad (menus), WASD driving (W gas, S brake, A/D steer), IJKL the right stick.
namespace {

struct KeyButton {
    uint32_t vk;
    int analog;       // index into Pad::analog, -1 for a digital button
    uint16_t button;  // Pad::buttons bit
};
// A B X Y black white LT RT; dpad up down left right, start, back, left thumb, right thumb
constexpr KeyButton kKeyButtons[] = {
    {0x0D, 0, 0},       // Enter: A
    {0x20, 0, 0},       // Space: A (the e-brake)
    {0x1B, 1, 0},       // Escape: B (back)
    {0x08, 1, 0},       // Backspace: B
    {0x10, 1, 0},       // Shift: B (nitrous)
    {'X', 2, 0},        // X: X (speedbreaker)
    {'C', 3, 0},        // C: Y (look back)
    {'E', 4, 0},        // E: Black (RB)
    {'Q', 5, 0},        // Q: White (LB)
    {'S', 6, 0},        // S: LT (brake)
    {'W', 7, 0},        // W: RT (gas)
    {0x26, -1, 0x01},   // arrows: the dpad
    {0x28, -1, 0x02},
    {0x25, -1, 0x04},
    {0x27, -1, 0x08},
    {'P', -1, 0x10},    // P: Start (pause)
    {0x09, -1, 0x20},   // Tab: Back
    {'V', -1, 0x40},    // V: left thumb
    {'B', -1, 0x80},    // B: right thumb
};

int16_t Axis(uint32_t minus, uint32_t plus) {
    return int16_t((uwp::KeyHeld(plus) ? 32767 : 0) - (uwp::KeyHeld(minus) ? 32767 : 0));
}

}  // namespace

// ---- the remote pad, for testing on a console no one is holding: with a file pad_remote in LocalState at boot, a
// thread takes the lines of LocalState\pad_cmd (put there through the Device Portal) as steps for port 0's pad, one
// after another, and deletes the file:
//   A B X Y WHITE BLACK LT RT UP DOWN LEFT RIGHT START BACK LS RS   a tap (120 ms pressed, 280 ms released)
//   HOLD <inputs> <ms>     inputs held, comma separated: names as above, or LX/LY/RX/RY=<-1..1>
//   WAIT <ms>
//   CLEAR                  the steps not done yet dropped
namespace {

struct RemoteStep {
    uint16_t buttons = 0;
    uint8_t analog[8] = {};
    int16_t lx = 0, ly = 0, rx = 0, ry = 0;
    int ms = 0;
    std::string text;
};

std::mutex g_remote_lock;
std::deque<RemoteStep> g_remote;
std::chrono::steady_clock::time_point g_remote_until{};
RemoteStep g_remote_now;
bool g_remote_active = false;

bool RemoteInput(const std::string& name, RemoteStep& st) {
    static const char* const kAnalog[8] = {"A", "B", "X", "Y", "BLACK", "WHITE", "LT", "RT"};
    static const char* const kButtons[8] = {"UP", "DOWN", "LEFT", "RIGHT", "START", "BACK", "LS", "RS"};
    for (int i = 0; i < 8; i++) {
        if (name == kAnalog[i]) {
            st.analog[i] = 255;
            return true;
        }
        if (name == kButtons[i]) {
            st.buttons |= uint16_t(1u << i);
            return true;
        }
    }
    size_t eq = name.find('=');
    if (eq == std::string::npos) return false;
    float v = std::clamp(std::strtof(name.c_str() + eq + 1, nullptr), -1.0f, 1.0f);
    int16_t a = int16_t(std::lround(v * 32767.0f));
    std::string axis = name.substr(0, eq);
    if (axis == "LX") st.lx = a;
    else if (axis == "LY") st.ly = a;
    else if (axis == "RX") st.rx = a;
    else if (axis == "RY") st.ry = a;
    else return false;
    return true;
}

void RemoteLine(std::string line) {
    for (char& c : line) c = char(toupper((unsigned char)c));
    std::istringstream in(line);
    std::string verb;
    if (!(in >> verb)) return;
    std::lock_guard lock(g_remote_lock);
    if (verb == "CLEAR") {
        g_remote.clear();
        return;
    }
    RemoteStep st;
    st.text = line;
    if (verb == "WAIT") {
        in >> st.ms;
        g_remote.push_back(st);
        return;
    }
    if (verb == "HOLD") {
        std::string inputs;
        in >> inputs >> st.ms;
        std::istringstream list(inputs);
        for (std::string one; std::getline(list, one, ',');)
            if (!RemoteInput(one, st)) LOGR("pad: remote: what is %s?", one.c_str());
        g_remote.push_back(st);
        return;
    }
    if (!RemoteInput(verb, st)) {
        LOGR("pad: remote: what is %s?", verb.c_str());
        return;
    }
    st.ms = 120;
    g_remote.push_back(st);
    RemoteStep gap;
    gap.ms = 280;
    g_remote.push_back(gap);
}

void RemoteThread() {
    std::filesystem::path cmd = uwp::LocalState() / "pad_cmd";
    for (;;) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        std::error_code ec;
        if (!std::filesystem::exists(cmd, ec)) continue;
        std::string all;
        {
            std::ifstream f(cmd, std::ios::binary);
            all.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        }
        std::filesystem::remove(cmd, ec);
        LOGR("pad: remote: %zu bytes of steps", all.size());
        std::istringstream lines(all);
        for (std::string line; std::getline(lines, line);) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            RemoteLine(line);
        }
    }
}

// the step in force now, onto the pad
void RemotePad(Pad& pad) {
    std::lock_guard lock(g_remote_lock);
    auto now = std::chrono::steady_clock::now();
    while (now >= g_remote_until) {
        if (g_remote.empty()) {
            g_remote_now = {};
            return;
        }
        g_remote_now = g_remote.front();
        g_remote.pop_front();
        g_remote_until = now + std::chrono::milliseconds(g_remote_now.ms);
        if (!g_remote_now.text.empty()) LOGR("pad: remote: %s", g_remote_now.text.c_str());
    }
    const RemoteStep& st = g_remote_now;
    pad.buttons |= st.buttons;
    for (int i = 0; i < 8; i++) pad.analog[i] = std::max(pad.analog[i], st.analog[i]);
    if (st.lx) pad.lx = st.lx;
    if (st.ly) pad.ly = st.ly;
    if (st.rx) pad.rx = st.rx;
    if (st.ry) pad.ry = st.ry;
}

}  // namespace

void StartRemotePad() {
    std::error_code ec;
    if (!std::filesystem::exists(uwp::LocalState() / "pad_remote", ec)) return;
    g_remote_active = true;
    LOGR("pad: remote pad on (LocalState\\pad_cmd)");
    std::thread(RemoteThread).detach();
}

void ReleaseCursor() { uwp::ClearKeys(); }
void Keyboard(Pad& pad) {
    if (g_remote_active) RemotePad(pad);
    for (const KeyButton& k : kKeyButtons) {
        if (!uwp::KeyHeld(k.vk)) continue;
        if (k.analog >= 0)
            pad.analog[k.analog] = 255;
        else
            pad.buttons |= k.button;
    }
    if (int16_t x = Axis('A', 'D')) pad.lx = x;
    if (int16_t x = Axis('J', 'L')) pad.rx = x;
    if (int16_t y = Axis('K', 'I')) pad.ry = y;
}
const Action* Actions(size_t* count) {
    *count = 0;
    static const Action none{"", "", ""};
    return &none;
}
std::string Binding(size_t) { return {}; }
void Bind(size_t, int, int) {}
void ResetBindings() {}
void LoadBindings() {}
int PressedKey() { return 0; }
bool PanelKey(int vk) { return vk == 0x79; }  // F10, a keyboard plugged into a PC
bool TouchActive() { return false; }
void SeenPad(const Pad&) {}
bool KeyboardActive() { return false; }

}  // namespace input

// ImGui's input on UWP: the window's keys (a keyboard on a PC, or a console's) come from the UI thread under
// app::UiLock; the first controller steps through the settings panel, read each frame on the render thread. And the
// game's body font for the panel, as on Android (upstream's native/ui.cpp).
#include <chrono>
#include <cmath>
#include <iterator>
#include <vector>

#include <imgui.h>

#include "app/app.h"
#include "common/game_font.h"
#include "common/menu.h"
#include "host.h"
#include "uwp.h"

namespace uwp {

namespace {

ImGuiKey KeyOf(uint32_t vk) {
    switch (vk) {
        case 0x09: return ImGuiKey_Tab;
        case 0x25: return ImGuiKey_LeftArrow;
        case 0x27: return ImGuiKey_RightArrow;
        case 0x26: return ImGuiKey_UpArrow;
        case 0x28: return ImGuiKey_DownArrow;
        case 0x21: return ImGuiKey_PageUp;
        case 0x22: return ImGuiKey_PageDown;
        case 0x24: return ImGuiKey_Home;
        case 0x23: return ImGuiKey_End;
        case 0x2E: return ImGuiKey_Delete;
        case 0x08: return ImGuiKey_Backspace;
        case 0x20: return ImGuiKey_Space;
        case 0x0D: return ImGuiKey_Enter;
        case 0x1B: return ImGuiKey_Escape;
        case 0xA2: return ImGuiKey_LeftCtrl;
        case 0xA3: return ImGuiKey_RightCtrl;
        case 0xA0: return ImGuiKey_LeftShift;
        case 0xA1: return ImGuiKey_RightShift;
        default: return ImGuiKey_None;
    }
}

}  // namespace

void UiKeyEvent(uint32_t vk, bool down) {
    if (!ImGui::GetCurrentContext()) return;
    // the console's pad also arrives here as GamepadA..., which the controller's own read covers
    if (vk >= 0xC3 && vk <= 0xDA) return;
    if (down && vk == 0x79 && app::kGame.ui) {  // F10: the settings panel
        app::ToggleMenu();
        return;
    }
    if (down && vk == 0x71) {  // F2: the performance overlay
        ToggleOverlay();
        return;
    }
    if (ImGuiKey k = KeyOf(vk); k != ImGuiKey_None) ImGui::GetIO().AddKeyEvent(k, down);
}

void UiCharEvent(uint32_t code) {
    if (!ImGui::GetCurrentContext() || code < 0x20) return;
    ImGui::GetIO().AddInputCharacter(code);
}

// the controller onto ImGui's gamepad keys; LB / RB also as Page Up / Down, B also as Escape (the launcher's tabs and
// its way back)
void FeedPad(ImGuiIO& io, bool hold_off) {
    RawPad pad = ReadAnyPad();
    io.BackendFlags &= ~ImGuiBackendFlags_HasGamepad;
    if (!pad.connected) return;
    io.BackendFlags |= ImGuiBackendFlags_HasGamepad;
    struct Map {
        ImGuiKey key;
        uint32_t button;
    };
    constexpr Map kMap[] = {
        {ImGuiKey_GamepadStart, kMenu},          {ImGuiKey_GamepadBack, kView},
        {ImGuiKey_GamepadFaceDown, kA},          {ImGuiKey_GamepadFaceRight, kB},
        {ImGuiKey_GamepadFaceLeft, kX},          {ImGuiKey_GamepadFaceUp, kY},
        {ImGuiKey_GamepadDpadLeft, kDpadLeft},   {ImGuiKey_GamepadDpadRight, kDpadRight},
        {ImGuiKey_GamepadDpadUp, kDpadUp},       {ImGuiKey_GamepadDpadDown, kDpadDown},
        {ImGuiKey_GamepadL1, kLeftShoulder},     {ImGuiKey_GamepadR1, kRightShoulder},
        {ImGuiKey_PageUp, kLeftShoulder},        {ImGuiKey_PageDown, kRightShoulder},
        {ImGuiKey_Escape, kB},
    };
    for (const Map& m : kMap) io.AddKeyEvent(m.key, !hold_off && (pad.buttons & m.button));
    auto stick = [&](ImGuiKey neg, ImGuiKey pos, float v) {
        if (hold_off) v = 0;
        io.AddKeyAnalogEvent(neg, v < -0.3f, v < -0.3f ? -v : 0);
        io.AddKeyAnalogEvent(pos, v > 0.3f, v > 0.3f ? v : 0);
    };
    stick(ImGuiKey_GamepadLStickLeft, ImGuiKey_GamepadLStickRight, pad.lx);
    stick(ImGuiKey_GamepadLStickDown, ImGuiKey_GamepadLStickUp, pad.ly);
    io.AddKeyAnalogEvent(ImGuiKey_GamepadL2, !hold_off && pad.lt > 0.3f, hold_off ? 0 : pad.lt);
    io.AddKeyAnalogEvent(ImGuiKey_GamepadR2, !hold_off && pad.rt > 0.3f, hold_off ? 0 : pad.rt);
}

// the launcher's controller, as the 360 port's (its SDK turns the pad into keys for ImGui's keyboard navigation): the
// D-pad and the left stick are the arrows, A Space, B Escape, LB / RB Page Up / Down, and nothing else. Only changes
// are sent, so a keyboard's own presses of the same keys are not undone every frame
void FeedPadAsKeys(ImGuiIO& io, bool hold_off) {
    RawPad pad = ReadAnyPad();
    io.BackendFlags &= ~ImGuiBackendFlags_HasGamepad;
    // the stick with some hysteresis, so a thumb resting near the line does not repeat
    static bool stick[4] = {};  // left, right, up, down
    auto axis = [&](bool& held, float v) { held = held ? v > 0.35f : v > 0.5f; };
    axis(stick[0], pad.connected ? -pad.lx : 0);
    axis(stick[1], pad.connected ? pad.lx : 0);
    axis(stick[2], pad.connected ? pad.ly : 0);
    axis(stick[3], pad.connected ? -pad.ly : 0);
    uint32_t b = pad.connected && !hold_off ? pad.buttons : 0;
    bool s = !hold_off;
    const bool now[] = {(b & kDpadLeft) || (s && stick[0]), (b & kDpadRight) || (s && stick[1]),
                        (b & kDpadUp) || (s && stick[2]),   (b & kDpadDown) || (s && stick[3]),
                        (b & kA) != 0, (b & kB) != 0, (b & kLeftShoulder) != 0, (b & kRightShoulder) != 0};
    constexpr ImGuiKey kKeys[] = {ImGuiKey_LeftArrow, ImGuiKey_RightArrow, ImGuiKey_UpArrow, ImGuiKey_DownArrow,
                                  ImGuiKey_Space,     ImGuiKey_Escape,     ImGuiKey_PageUp,  ImGuiKey_PageDown};
    static bool was[std::size(kKeys)] = {};
    for (size_t i = 0; i < std::size(kKeys); i++) {
        if (now[i] == was[i]) continue;
        was[i] = now[i];
        io.AddKeyEvent(kKeys[i], now[i]);
    }
}

}  // namespace uwp

namespace ui {

void NewFrame(float width, float height) {
    ImGuiIO& io = ImGui::GetIO();
    using clock = std::chrono::steady_clock;
    static clock::time_point last = clock::now();
    auto now = clock::now();
    float dt = std::chrono::duration<float>(now - last).count();
    last = now;
    io.DeltaTime = dt > 0 ? dt : 1.0f / 60;
    io.DisplaySize = ImVec2(width, height);
    io.DisplayFramebufferScale = ImVec2(1, 1);
    // a controller binding (the CONTROLLER page) takes the presses, and those held as it ended wait for release
    static bool held_off = false;
    uwp::RawPad pad = uwp::ReadAnyPad();
    bool any = pad.buttons || std::fabs(pad.lx) > 0.3f || std::fabs(pad.ly) > 0.3f;
    if (app::Capturing()) held_off = true;
    else if (!any) held_off = false;
    uwp::FeedPad(io, held_off);
}

bool ApplyGameFont() {
    game::FontImage font;
    if (!game::TakeFont(font) || font.glyphs.empty() || font.line_height <= 0) return false;
    ImFontAtlas* atlas = ImGui::GetIO().Fonts;
    atlas->Clear();
    ImFontConfig config;
    config.SizePixels = float(font.line_height);
    ImFont* base = atlas->AddFontDefault(&config);
    std::vector<int> rects;
    rects.reserve(font.glyphs.size());
    for (const game::FontGlyph& g : font.glyphs)
        rects.push_back(atlas->AddCustomRectFontGlyph(base, ImWchar(g.code), g.w, g.h, float(g.advance),
                                                      ImVec2(float(g.x_off), float(g.y_off))));
    atlas->Build();
    unsigned char* pixels;
    int width, height;
    atlas->GetTexDataAsRGBA32(&pixels, &width, &height);
    for (size_t i = 0; i < font.glyphs.size(); i++) {
        const game::FontGlyph& g = font.glyphs[i];
        const ImFontAtlasCustomRect* r = atlas->GetCustomRectByIndex(rects[i]);
        if (!r) continue;
        for (int y = 0; y < g.h; y++)
            for (int x = 0; x < g.w; x++) {
                unsigned char* p = pixels + (size_t(r->Y + y) * width + r->X + x) * 4;
                p[0] = p[1] = p[2] = 255;
                p[3] = g.alpha[size_t(y) * g.w + x];
            }
    }
    return true;
}

}  // namespace ui

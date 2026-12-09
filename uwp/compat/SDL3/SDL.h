#pragma once
// The few SDL calls the game's own sources make (src/common/menu.cpp: open a link, the display's refresh rate;
// src/game/options_menu.cpp: the main menu's EXIT), answered by the UWP host (uwp/sdl_shim.cpp). SDL3 has no UWP
// backend, so nothing else of SDL is here; keeping src/ as upstream has it lets upstream changes come in as they are.
#include <cstdint>

struct SDL_Window;
using SDL_DisplayID = uint32_t;
struct SDL_DisplayMode {
    SDL_DisplayID displayID;
    uint32_t format;
    int w, h;
    float pixel_density;
    float refresh_rate;
};
enum : uint32_t { SDL_EVENT_QUIT = 0x100 };
union SDL_Event {
    uint32_t type;
    uint8_t padding[128];
};

bool SDL_OpenURL(const char* url);
SDL_DisplayID SDL_GetPrimaryDisplay();
SDL_DisplayID SDL_GetDisplayForWindow(SDL_Window* window);
const SDL_DisplayMode* SDL_GetCurrentDisplayMode(SDL_DisplayID display);
bool SDL_PushEvent(SDL_Event* event);

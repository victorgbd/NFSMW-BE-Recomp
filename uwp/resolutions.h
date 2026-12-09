#pragma once
// The output resolutions the Xbox port offers (Settings width/height, 0 the screen's): the TV's and monitors' common
// sizes, then the ultrawide and curved monitors'. The launcher's Graphics tab and the game's RESOLUTION row
// (src/common/menu.cpp, XBOX OPTIONS > GRAPHICS) step through the same list, and the same for the upscale's.
#include <cstdint>
#include <iterator>

namespace uwp {

struct Resolution {
    uint32_t w, h;
    const char* shape;  // its aspect ratio
    const char* note;   // the launcher's longer name
};

inline constexpr Resolution kResolutions[] = {
    {1280, 720, "16:9", "16:9  720p"},
    {1600, 900, "16:9", "16:9  900p"},
    {1920, 1080, "16:9", "16:9  1080p Full HD"},
    {2560, 1440, "16:9", "16:9  1440p QHD"},
    {3840, 2160, "16:9", "16:9  2160p 4K UHD"},
    {1680, 1050, "16:10", "16:10"},
    {1920, 1200, "16:10", "16:10"},
    {2560, 1600, "16:10", "16:10"},
    {2560, 1080, "21:9", "21:9"},
    {3440, 1440, "21:9", "21:9"},
    {3840, 1600, "21:9", "21:9"},
    {5120, 2160, "21:9", "21:9  5K2K"},
    {3840, 1080, "32:9", "32:9"},
    {5120, 1440, "32:9", "32:9"},
};
inline constexpr int kResolutionCount = int(std::size(kResolutions));

// Settings upscale: how the frame is enlarged to the screen (gpu/d3d12.cpp FsrFrame); the game's row names
inline constexpr const char* kUpscaleNames[] = {"BILINEAR", "AMD FSR 1.0", "SHARPEN ONLY"};
inline constexpr int kUpscaleCount = int(std::size(kUpscaleNames));

// Settings fsr_sharpness: RCAS's sharpness taken off in stops, the 360 port's launcher's steps (0.2 its default)
struct Sharpness {
    float stops;
    const char* name;  // the game's row
};
inline constexpr Sharpness kSharpness[] = {{0.0f, "MAX"}, {0.2f, "HIGH"}, {0.5f, "MEDIUM"}, {1.0f, "LOW"}};
inline constexpr int kSharpnessCount = int(std::size(kSharpness));
// the step nearest a stored value
inline int SharpnessIndex(float stops) {
    int best = 1;
    for (int i = 0; i < kSharpnessCount; i++) {
        float d = kSharpness[i].stops - stops, b = kSharpness[best].stops - stops;
        if (d * d < b * b) best = i;
    }
    return best;
}

}  // namespace uwp

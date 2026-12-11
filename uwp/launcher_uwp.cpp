// The launcher before the game, laid out as the Xbox 360 port's UWP launcher (NFSMW-Recompiled,
// nativo/app/src/nfsmw_lanzador_uwp.cpp): one full screen window over a darkened backdrop (Assets\fondo_lanzador.png or
// LocalState\fondo_lanzador.png first; the Assets one is the 360 port's, gitignored as game art); a header with the icon, the title,
// the version and the language; a GAME panel with the chosen game, its check, PLAY, Browse... and "start straight away"
// with a three second count; three tabs as buttons (Choose game, Graphics, Saves; LB / RB); a help line at the foot.
// The tabs are buttons, not an ImGui tab bar: on UWP a tab's press did not take there, the buttons (which act on
// release) did.
//
// Choose game is a file browser: the app's folder (LocalState), USB drives (through their StorageFolders: a console
// reaches them no other way) and on a PC the drive letters (with the file system permission). An .iso is checked as it
// is chosen (the xbe's SHA-1 against this build's), a folder with default.xbe beside NFS is offered as the extracted
// game. Graphics has the output resolution (common TV and monitor sizes, ultrawide and curved ones too), the frame cap
// and the performance overlay (uwp/overlay_uwp.cpp). Saves makes and restores .zip backups of the saves, on the console
// (LocalState\copias) or a USB drive (its NFSMW Black Edition folder).
//
// The launcher draws through a small renderer of its own on the window's swap chain, released before the game's backend
// (sdk/runtime/gpu/d3d12.cpp) makes its own on the same window: Direct3D 11, as the original Xbox ports that run on the
// One draw (BtVS_recomp; gen1recomp through ANGLE), or the Direct3D 12 one it had first (black frames and a hung GPU on
// the One), kept for later and chosen by a file LocalState\launcher_d3d12.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d11.h>
#include <d3d12.h>
#include <d3dcompiler.h>
#include <dxgi1_6.h>
#include <fileapifromapp.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Storage.AccessCache.h>
#include <winrt/Windows.Storage.FileProperties.h>
#include <winrt/Windows.Storage.Pickers.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.Storage.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cwctype>
#include <ctime>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include <imgui.h>
#include <backends/imgui_impl_dx11.h>
#include <backends/imgui_impl_dx12.h>
#include <toml++/toml.hpp>

#include "app/app.h"
#include "common/options.h"
#include "core/log.h"
#include "image_symbols.h"
#include "kernel/crypto.h"
#include "kernel/disc.h"
#include "resolutions.h"
#include "uwp.h"

extern const char kImageSha1[];

using Microsoft::WRL::ComPtr;
namespace fs = std::filesystem;
namespace ws = winrt::Windows::Storage;
namespace wf = winrt::Windows::Foundation;

namespace uwp {
void FeedPadAsKeys(ImGuiIO& io, bool hold_off);  // ui_uwp.cpp
}
extern bool g_imgui_uwp_keep_mapped, g_imgui_uwp_heap_sampler, g_imgui_uwp_sm51, g_imgui_uwp_o3;  // uwp/imgui_dx12_uwp.inc
void ImGui_UwpReleaseSampler();

namespace {

// ---------------------------------------------------------------- texts, in launcher_texts.inc
enum Text {
    kTitle,
    kSubtitle,
    kLanguage,
    kLangAuto,
    kGame,
    kNoGame,
    kChecking,
    kPlay,
    kBrowse,
    kDirect,
    kStartingIn,
    kInfoNotFound,
    kInfoFolder,
    kInfoFolderOther,
    kInfoNoXbe,
    kInfoImage,
    kInfoImageOther,
    kInfoNotImage,
    kTabGame,
    kTabGraphics,
    kTabSaves,
    kFooter,
    kDrives,
    kUp,
    kChooseDrive,
    kUseFolder,
    kReading,
    kEmpty,
    kTagDrive,
    kTagFolder,
    kAppFolder,
    kDriveLetter,
    kNoRead,
    kNoPermission,
    kNoPicker,
    kResolution,
    kResolutionHelp,
    kAuto,
    kFpsCap,
    kFpsCapHelp,
    kUnlimited,
    kVsync,
    kVsyncHelp,
    kAniso,
    kAnisoHelp,
    kAsGame,
    kFpsCounter,
    kFpsCounterHelp,
    kCpuGpu,
    kCpuGpuHelp,
    kPosition,
    kPosTop,
    kPosTopLeft,
    kPosTopRight,
    kPosBottomLeft,
    kPosBottom,
    kPosBottomRight,
    kYes,
    kNo,
    kMore,
    kSecSaves,
    kNoSaves,
    kSavesSummary,
    kProfiles1,
    kProfilesN,
    kSavesWhere,
    kSecBackups,
    kCopyUsb,
    kCopyConsole,
    kRestore,
    kBackupsNote,
    kWorking,
    kRestoreAsk,
    kRestoreDetail,
    kYesRestore,
    kCancel,
    kPickBackup,
    kPickDest,
    kLookingBackups,
    kLookingUsb,
    kNoBackups,
    kNoUsb,
    kZipBad,
    kZipCompressed,
    kZipDamaged,
    kZipIntruder,
    kZipEmpty,
    kNoSafety,
    kNoWrite,
    kNoReadFile,
    kRestored,
    kMadeConsole,
    kMadeUsb,
    kNoSavesToCopy,
    kUsbFailed,
    kConsole,
    kProfilesFew,
    kUpscale,
    kUpscaleHelp,
    kBilinear,
    kSharpenOnly,
    kFsrSharpness,
    kFsrSharpnessHelp,
    kSharpMax,
    kSharpHigh,
    kSharpMedium,
    kSharpLow,
    kTextCount
};

// the 360 port's ten, in its selector's order but English first
enum Lang { kEn, kEs, kPt, kIt, kDe, kFr, kPl, kJa, kKo, kZh, kLangCount };
const char* const kLangCodes[kLangCount] = {"en", "es", "pt", "it", "de", "fr", "pl", "ja", "ko", "zh-TW"};
const char* const kLangNames[kLangCount] = {"English", "Español", "Português (Brasil)", "Italiano", "Deutsch",
                                            "Français", "Polski", "日本語", "한국어", "繁體中文"};
bool IsCjk(int lang) { return lang == kJa || lang == kKo || lang == kZh; }

#include "launcher_texts.inc"

// a Lang; the setting: "" the console's, else one of kLangCodes
std::atomic<int> g_lang{kEn};
std::string g_lang_setting;
bool g_cjk_font_missing = false;  // the system has no face for it: English instead (the setting stays)
const char* T(Text t) { return kTexts[t][g_lang.load()]; }

std::string Format(const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    return buf;
}

// a language tag (es-MX, zh-Hant-TW) as one of ours, or -1; simplified Chinese is not one
int LangOfTag(std::wstring tag) {
    for (wchar_t& c : tag) c = wchar_t(towlower(c));
    auto starts = [&](const wchar_t* p) {
        size_t n = wcslen(p);
        return tag.compare(0, n, p) == 0 && (tag.size() == n || tag[n] == L'-' || tag[n] == L'_');
    };
    if (starts(L"zh"))
        return tag.find(L"hant") != std::wstring::npos || tag.find(L"-tw") != std::wstring::npos ||
                       tag.find(L"-hk") != std::wstring::npos || tag.find(L"-mo") != std::wstring::npos
                   ? kZh
                   : -1;
    for (int i = 0; i < kLangCount; i++) {
        std::wstring code(kLangCodes[i], kLangCodes[i] + std::strlen(kLangCodes[i]));
        if (starts(code.c_str())) return i;
    }
    return -1;
}

// the first of the console's display languages that is ours, else English
int SystemLanguage() {
    ULONG count = 0, size = 0;
    if (GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, nullptr, &size) && size) {
        std::vector<wchar_t> buf(size);
        if (GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, buf.data(), &size))
            for (const wchar_t* p = buf.data(); *p; p += wcslen(p) + 1)
                if (int l = LangOfTag(p); l >= 0) return l;
    }
    wchar_t name[LOCALE_NAME_MAX_LENGTH] = {};
    if (GetUserDefaultLocaleName(name, LOCALE_NAME_MAX_LENGTH))
        if (int l = LangOfTag(name); l >= 0) return l;
    return kEn;
}

int ChosenLanguage() {
    for (int i = 0; i < kLangCount; i++)
        if (g_lang_setting == kLangCodes[i]) return i;
    return SystemLanguage();
}

void ApplyLanguage() {
    int l = ChosenLanguage();
    g_lang = IsCjk(l) && g_cjk_font_missing ? kEn : l;
}

bool DecimalComma() {
    int l = g_lang;
    return l == kEs || l == kPt || l == kIt || l == kDe || l == kFr || l == kPl;
}

// "1 profile", "3 profiles": Polish has a form for 2 to 4
const char* ProfilesText(uint32_t n) {
    if (n == 1) return T(kProfiles1);
    if (g_lang == kPl && n % 10 >= 2 && n % 10 <= 4 && (n % 100 < 12 || n % 100 > 14)) return T(kProfilesFew);
    return T(kProfilesN);
}

std::string SizeText(uint64_t bytes) {
    std::string s;
    if (bytes < 1024 * 1024) s = Format("%llu KB", (unsigned long long)((bytes + 1023) / 1024));
    else if (bytes < 1024ull * 1024 * 1024) s = Format("%.1f MB", double(bytes) / 1048576.0);
    else s = Format("%.2f GB", double(bytes) / 1073741824.0);
    if (DecimalComma()) std::replace(s.begin(), s.end(), '.', ',');
    return s;
}

std::string DateText(std::time_t t) {
    if (!t) return "-";
    std::tm tm{};
    localtime_s(&tm, &t);
    char buf[32];
    static const char* const kDates[kLangCount] = {"%Y-%m-%d %H:%M", "%d/%m/%Y %H:%M", "%d/%m/%Y %H:%M",
                                                   "%d/%m/%Y %H:%M", "%d.%m.%Y %H:%M", "%d/%m/%Y %H:%M",
                                                   "%d.%m.%Y %H:%M", "%Y/%m/%d %H:%M", "%Y.%m.%d %H:%M",
                                                   "%Y/%m/%d %H:%M"};
    std::strftime(buf, sizeof(buf), kDates[g_lang.load()], &tm);
    return buf;
}

std::string Stamp() {
    std::time_t now = std::time(nullptr);
    std::tm tm{};
    localtime_s(&tm, &now);
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d_%H-%M-%S", &tm);
    return buf;
}

std::time_t FromWinRt(const wf::DateTime& d) { return winrt::clock::to_time_t(d); }

// ---------------------------------------------------------------- colours, as the 360 launcher's
const ImVec4 kAccent(0.78f, 0.83f, 0.30f, 1.0f);
const ImVec4 kAccentLight(0.88f, 0.92f, 0.40f, 1.0f);
const ImVec4 kAccentDark(0.62f, 0.67f, 0.20f, 1.0f);
const ImVec4 kTextOnAccent(0.06f, 0.06f, 0.03f, 1.0f);
const ImVec4 kPanel(0.035f, 0.04f, 0.025f, 0.80f);
const ImVec4 kGood(0.55f, 0.90f, 0.45f, 1.0f);
const ImVec4 kBad(1.0f, 0.52f, 0.40f, 1.0f);
const ImVec4 kWarn(1.0f, 0.85f, 0.35f, 1.0f);

// ---------------------------------------------------------------- files outside std::filesystem's reach
std::vector<uint8_t> ReadAll(const std::wstring& path) {
    std::vector<uint8_t> out;
    HANDLE h = CreateFileFromAppW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return out;
    LARGE_INTEGER size{};
    if (GetFileSizeEx(h, &size) && size.QuadPart > 0 && size.QuadPart < (256ll << 20)) {
        out.resize(size_t(size.QuadPart));
        DWORD got = 0;
        if (!ReadFile(h, out.data(), DWORD(out.size()), &got, nullptr) || got != out.size()) out.clear();
    }
    CloseHandle(h);
    return out;
}

// a PNG (or any image WIC reads) as RGBA
bool DecodeImage(const std::vector<uint8_t>& bytes, std::vector<uint8_t>& rgba, uint32_t& w, uint32_t& h) {
    if (bytes.empty()) return false;
    static const GUID kClsidWic = {0xcacaf262, 0x9370, 0x4615, {0xa1, 0x3b, 0x9f, 0x55, 0x39, 0xda, 0x4c, 0x0a}};
    static const GUID kRgba = {0xf5c7ad2d, 0x6a8d, 0x43dd, {0xa7, 0xa8, 0xa2, 0x99, 0x35, 0x26, 0x1a, 0xe9}};
    ComPtr<IWICImagingFactory> wic;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter> conv;
    if (FAILED(CoCreateInstance(kClsidWic, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic))) ||
        FAILED(wic->CreateStream(&stream)) ||
        FAILED(stream->InitializeFromMemory(const_cast<BYTE*>(bytes.data()), DWORD(bytes.size()))) ||
        FAILED(wic->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &decoder)) ||
        FAILED(decoder->GetFrame(0, &frame)) || FAILED(wic->CreateFormatConverter(&conv)) ||
        FAILED(conv->Initialize(frame.Get(), kRgba, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) ||
        FAILED(conv->GetSize(&w, &h)) || !w || !h || w > 8192 || h > 8192)
        return false;
    rgba.resize(size_t(w) * h * 4);
    return SUCCEEDED(conv->CopyPixels(nullptr, w * 4, UINT(rgba.size()), rgba.data()));
}

// ---------------------------------------------------------------- the renderers
// what the launcher asks of one
class Renderer {
public:
    static constexpr int kSlots = 3;  // the font atlas, the backdrop, the icon

    virtual ~Renderer() = default;
    virtual bool Init() = 0;
    // an RGBA image into slot 1 or 2, as ImGui's texture id; 0 when it could not be made
    virtual ImTextureID Texture(int slot, const std::vector<uint8_t>& rgba, uint32_t w, uint32_t h) = 0;
    virtual void NewFrame() = 0;
    virtual void Render() = 0;
    // the GPU done with everything sent, before the font atlas's texture goes
    virtual void Idle() = 0;
    virtual void InvalidateFonts() = 0;  // the font texture made again at the next NewFrame
    // every GPU object let go, the swap chain last, so the game's backend can take the window
    virtual void Shutdown() = 0;
    uint32_t Width() const { return w_; }
    uint32_t Height() const { return h_; }

protected:
    // for the log: how fast it draws, the first half minute
    void CountFrame(uint32_t w, uint32_t h) {
        using clock = std::chrono::steady_clock;
        auto now = clock::now();
        if (!second_.time_since_epoch().count()) second_ = now;
        frames_++;
        if (double el = std::chrono::duration<double>(now - second_).count(); el >= 2.0) {
            if (reports_++ < 15) LOGR("launcher: %.1f frames/s, %ux%u", frames_ / el, w, h);
            frames_ = 0;
            second_ = now;
        }
    }

    uint32_t w_ = 0, h_ = 0;
    int bad_presents_ = 0;

private:
    uint32_t frames_ = 0;
    int reports_ = 0;
    std::chrono::steady_clock::time_point second_{};
};

// Direct3D 11: dynamic buffers and textures made with their data, which the driver keeps in step with the GPU itself
class Renderer11 final : public Renderer {
public:
    bool Init() override {
        const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};
        D3D_FEATURE_LEVEL got{};
        HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                                       levels, UINT(std::size(levels)), D3D11_SDK_VERSION, &dev_, &got, &ctx_);
        if (FAILED(hr)) {
            LOGE("launcher: no Direct3D 11 device (%08lX)", (unsigned long)hr);
            return false;
        }
        ComPtr<IDXGIDevice1> dd;
        ComPtr<IDXGIAdapter> ad;
        ComPtr<IDXGIFactory2> factory;
        if (FAILED(dev_.As(&dd)) || FAILED(dd->GetAdapter(&ad)) || FAILED(ad->GetParent(IID_PPV_ARGS(&factory)))) {
            LOGE("launcher: no DXGI factory");
            return false;
        }
        uwp::ScreenPixels(w_, h_);
        DXGI_SWAP_CHAIN_DESC1 sd{};
        sd.Width = w_;
        sd.Height = h_;
        sd.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        sd.SampleDesc.Count = 1;
        sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.BufferCount = 2;
        sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        sd.Scaling = DXGI_SCALING_STRETCH;
        sd.AlphaMode = DXGI_ALPHA_MODE_IGNORE;  // the frame's alpha is not the window's
        hr = factory->CreateSwapChainForCoreWindow(dev_.Get(), uwp::CoreWindowUnknown(), &sd, nullptr, &swap_);
        if (FAILED(hr)) {
            LOGE("launcher: no swap chain (%08lX)", (unsigned long)hr);
            return false;
        }
        View();
        if (!ImGui_ImplDX11_Init(dev_.Get(), ctx_.Get())) return false;
        imgui_ = true;
        LOGR("launcher: Direct3D 11, feature level %X, %ux%u", unsigned(got), w_, h_);
        return true;
    }

    ImTextureID Texture(int slot, const std::vector<uint8_t>& rgba, uint32_t w, uint32_t h) override {
        if (!dev_ || slot < 1 || slot >= kSlots || rgba.size() < size_t(w) * h * 4) return ImTextureID(0);
        D3D11_TEXTURE2D_DESC td{};
        td.Width = w;
        td.Height = h;
        td.MipLevels = 1;
        td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_IMMUTABLE;
        td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA data{rgba.data(), w * 4, 0};
        ComPtr<ID3D11Texture2D> tex;
        if (FAILED(dev_->CreateTexture2D(&td, &data, &tex))) return ImTextureID(0);
        srv_[slot].Reset();
        if (FAILED(dev_->CreateShaderResourceView(tex.Get(), nullptr, &srv_[slot]))) return ImTextureID(0);
        return (ImTextureID)srv_[slot].Get();
    }

    void NewFrame() override { ImGui_ImplDX11_NewFrame(); }
    void InvalidateFonts() override { ImGui_ImplDX11_InvalidateDeviceObjects(); }
    void Idle() override {
        if (ctx_) ctx_->Flush();
    }

    void Render() override {
        Resize();
        if (!rtv_) return;
        const float black[4] = {0, 0, 0, 1};
        ctx_->OMSetRenderTargets(1, rtv_.GetAddressOf(), nullptr);
        ctx_->ClearRenderTargetView(rtv_.Get(), black);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        HRESULT hr = swap_->Present(1, 0);
        if (hr != S_OK && bad_presents_++ < 8)
            LOGR("launcher: Present %08lX (device %08lX)", (unsigned long)hr, (unsigned long)dev_->GetDeviceRemovedReason());
        CountFrame(w_, h_);
    }

    void Shutdown() override {
        if (!dev_) return;
        if (imgui_) ImGui_ImplDX11_Shutdown();
        imgui_ = false;
        for (auto& s : srv_) s.Reset();
        rtv_.Reset();
        // let go now, not at the driver's leisure: the game's Direct3D 12 swap chain takes the same window next
        if (ctx_) {
            ctx_->ClearState();
            ctx_->Flush();
        }
        swap_.Reset();
        ctx_.Reset();
        dev_.Reset();
    }

private:
    void View() {
        ComPtr<ID3D11Texture2D> bb;
        if (SUCCEEDED(swap_->GetBuffer(0, IID_PPV_ARGS(&bb)))) dev_->CreateRenderTargetView(bb.Get(), nullptr, &rtv_);
    }

    // a PC's window can change size; a console's cannot
    void Resize() {
        uint32_t w, h;
        uwp::ScreenPixels(w, h);
        if (w == w_ && h == h_) return;
        ctx_->OMSetRenderTargets(0, nullptr, nullptr);
        rtv_.Reset();
        if (SUCCEEDED(swap_->ResizeBuffers(0, w, h, DXGI_FORMAT_UNKNOWN, 0))) {
            w_ = w;
            h_ = h;
        }
        View();
    }

    ComPtr<ID3D11Device> dev_;
    ComPtr<ID3D11DeviceContext> ctx_;
    ComPtr<IDXGISwapChain1> swap_;
    ComPtr<ID3D11RenderTargetView> rtv_;
    ComPtr<ID3D11ShaderResourceView> srv_[kSlots];
    bool imgui_ = false;
};

// Direct3D 12, the launcher's first renderer: on the Xbox One it drew black frames and the GPU hung (kept for later)
#include "xenia/xe_drawer.inc"

class Renderer12 final : public Renderer {
public:
    static constexpr int kFrames = 3;  // as the 360 port's presenter

    // the launcher's renderer: ImGui drawn by the 360 port's drawer (uwp/xenia/xe_drawer.inc). ImGui's own DX12 backend
    // drew about 32 frames of every 256 black on the One and is kept for tests, words in LocalState\launcher_d3d12
    // (`diag`, the file there, also reads rows of every frame back to log black ones): "imgui" takes that backend, and
    // with it "mapped" keeps its buffers mapped, "sync" waits for the GPU after every frame, "ring" keeps the descriptors
    // in a CPU heap and copies them each frame to the back buffer's own part of the shader visible heap, "warm",
    // "jitter", "sampler", "sm51", "o3"; none of those cleared the black frames
    Renderer12(const std::string& tests, bool diag)
        : sync_(tests.find("sync") != std::string::npos), ring_(tests.find("ring") != std::string::npos),
          warm_(tests.find("warm") != std::string::npos), jitter_(tests.find("jitter") != std::string::npos),
          xenia_(tests.find("imgui") == std::string::npos), diag_(diag) {
        g_imgui_uwp_keep_mapped = tests.find("mapped") != std::string::npos;
        g_imgui_uwp_heap_sampler = tests.find("sampler") != std::string::npos;
        g_imgui_uwp_sm51 = tests.find("sm51") != std::string::npos;
        g_imgui_uwp_o3 = tests.find("o3") != std::string::npos;
        LOGR("launcher: Direct3D 12, %s%s%s%s%s%s%s%s%s%s", xenia_ ? "the 360 port's drawer" : "ImGui's DX12 backend",
             diag_ ? ", frames read back" : "", g_imgui_uwp_keep_mapped ? " mapped" : "", sync_ ? " sync" : "",
             ring_ ? " ring" : "", warm_ ? " warm" : "", jitter_ ? " jitter" : "", g_imgui_uwp_heap_sampler ? " sampler" : "",
             g_imgui_uwp_sm51 ? " sm51" : "", g_imgui_uwp_o3 ? " o3" : "");
    }
    ~Renderer12() override {
        g_imgui_uwp_keep_mapped = g_imgui_uwp_heap_sampler = g_imgui_uwp_sm51 = g_imgui_uwp_o3 = false;
    }

    bool Init() override {
        if (FAILED(CreateDXGIFactory2(0, IID_PPV_ARGS(&factory_)))) return false;
        if (FAILED(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev_)))) return false;
        D3D12_COMMAND_QUEUE_DESC qd{};
        qd.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
        // high priority, as the 360 port's queue; at normal (the suspect) the One's GPU read the upload heap as zeros
        // for half a second every two (frames drawn black) and hung
        qd.Priority = D3D12_COMMAND_QUEUE_PRIORITY_HIGH;
        if (FAILED(dev_->CreateCommandQueue(&qd, IID_PPV_ARGS(&queue_)))) {
            qd.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
            if (FAILED(dev_->CreateCommandQueue(&qd, IID_PPV_ARGS(&queue_)))) return false;
        }
        LOGR("launcher: command queue at %s priority", qd.Priority ? "high" : "normal");
        // the heaps the CPU writes or reads made not zeroed, as the 360 port makes its own
        D3D12_FEATURE_DATA_D3D12_OPTIONS7 o7{};
        if (SUCCEEDED(dev_->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS7, &o7, sizeof(o7))))
            no_zero_ = D3D12_HEAP_FLAG_CREATE_NOT_ZEROED;
        LOGR("launcher: upload heaps %s", no_zero_ ? "not zeroed" : "zeroed (no OPTIONS7)");
        uwp::ScreenPixels(w_, h_);
        DXGI_SWAP_CHAIN_DESC1 sd{};
        sd.Width = w_;
        sd.Height = h_;
        sd.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        sd.SampleDesc.Count = 1;
        sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.BufferCount = kFrames;
        sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        sd.Scaling = DXGI_SCALING_STRETCH;
        // the frame's alpha is not the window's: left unspecified, the console composed it over the window's
        // background, the splash colour showing through and flickering as the alpha changed
        sd.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
        ComPtr<IDXGISwapChain1> sc1;
        HRESULT hr = factory_->CreateSwapChainForCoreWindow(queue_.Get(), uwp::CoreWindowUnknown(), &sd, nullptr, &sc1);
        if (FAILED(hr)) {
            LOGE("launcher: no swap chain (%08lX)", (unsigned long)hr);
            return false;
        }
        sc1.As(&swap_);
        D3D12_DESCRIPTOR_HEAP_DESC rd{D3D12_DESCRIPTOR_HEAP_TYPE_RTV, kFrames, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0};
        dev_->CreateDescriptorHeap(&rd, IID_PPV_ARGS(&rtv_));
        rtv_inc_ = dev_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
        D3D12_DESCRIPTOR_HEAP_DESC hd{D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, UINT(kSlots * (ring_ ? kFrames : 1)),
                                      D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0};
        dev_->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&srv_));
        if (ring_) {
            D3D12_DESCRIPTOR_HEAP_DESC cd{D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, kSlots, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0};
            dev_->CreateDescriptorHeap(&cd, IID_PPV_ARGS(&cpu_));
        }
        srv_inc_ = dev_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        for (auto& a : alloc_) dev_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&a));
        dev_->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc_[0].Get(), nullptr, IID_PPV_ARGS(&cl_));
        cl_->Close();
        dev_->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence_));
        event_ = CreateEventExW(nullptr, nullptr, 0, EVENT_ALL_ACCESS);
        Views();
        if (xenia_) {
            ImGui::GetIO().BackendRendererName = "xenia_immediate_drawer_d3d12";
            ImGui::GetIO().BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset;
            return xe_.Init(dev_.Get(), kFrames, no_zero_);
        }
        // the font's view where the images' go; its texture id, as theirs, names the slot in the first part
        ImGui_ImplDX12_Init(dev_.Get(), kFrames, DXGI_FORMAT_B8G8R8A8_UNORM, srv_.Get(), SlotCpu(0),
                            srv_->GetGPUDescriptorHandleForHeapStart());
        return true;
    }

    // the device objects made here, not inside NewFrame, to log whether the shaders compiled (a test's shader model)
    void NewFrame() override {
        if (xenia_) {
            // the font atlas as rex's ImGuiDrawer makes it: linear, repeat
            if (!xe_.HasTexture(0)) {
                ImGuiIO& io = ImGui::GetIO();
                unsigned char* px = nullptr;
                int fw = 0, fh = 0;
                io.Fonts->GetTexDataAsRGBA32(&px, &fw, &fh);
                io.Fonts->SetTexID(xe_.SetTexture(0, uint32_t(fw), uint32_t(fh), px, XeDrawer::kLinearRepeat));
                LOGR("launcher: xenia drawer font atlas %dx%d", fw, fh);
            }
            return;
        }
        if (!objects_) {
            objects_ = true;
            LOGR("launcher: Direct3D 12 device objects %s", ImGui_ImplDX12_CreateDeviceObjects() ? "made" : "FAILED");
        }
        ImGui_ImplDX12_NewFrame();
    }
    void InvalidateFonts() override {
        if (xenia_) {
            xe_.DropTexture(0);
            return;
        }
        ImGui_ImplDX12_InvalidateDeviceObjects();
        objects_ = false;
    }

    // into descriptor slot 1 or 2
    ImTextureID Texture(int slot, const std::vector<uint8_t>& rgba, uint32_t w, uint32_t h) override {
        if (!dev_ || slot < 1 || slot >= kSlots || rgba.size() < size_t(w) * h * 4) return ImTextureID(0);
        if (xenia_) return xe_.SetTexture(slot, w, h, rgba.data(), XeDrawer::kLinearClamp);
        D3D12_HEAP_PROPERTIES dp{D3D12_HEAP_TYPE_DEFAULT};
        D3D12_RESOURCE_DESC td{};
        td.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        td.Width = w;
        td.Height = h;
        td.DepthOrArraySize = 1;
        td.MipLevels = 1;
        td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        td.SampleDesc.Count = 1;
        ComPtr<ID3D12Resource> tex, up;
        if (FAILED(dev_->CreateCommittedResource(&dp, NoZero(dp), &td, D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                                 IID_PPV_ARGS(&tex))))
            return ImTextureID(0);
        UINT64 pitch = (UINT64(w) * 4 + D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1) & ~UINT64(D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1);
        D3D12_HEAP_PROPERTIES upp{D3D12_HEAP_TYPE_UPLOAD};
        D3D12_RESOURCE_DESC bd{};
        bd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        bd.Width = pitch * h;
        bd.Height = 1;
        bd.DepthOrArraySize = 1;
        bd.MipLevels = 1;
        bd.SampleDesc.Count = 1;
        bd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        void* p = nullptr;
        if (FAILED(dev_->CreateCommittedResource(&upp, NoZero(upp), &bd, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                                                 IID_PPV_ARGS(&up))) ||
            FAILED(up->Map(0, nullptr, &p)))
            return ImTextureID(0);
        for (uint32_t y = 0; y < h; y++) memcpy(static_cast<uint8_t*>(p) + y * pitch, &rgba[size_t(y) * w * 4], size_t(w) * 4);
        up->Unmap(0, nullptr);
        Wait(value_);
        alloc_[0]->Reset();
        cl_->Reset(alloc_[0].Get(), nullptr);
        D3D12_TEXTURE_COPY_LOCATION dst{tex.Get(), D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX};
        dst.SubresourceIndex = 0;
        D3D12_TEXTURE_COPY_LOCATION src{up.Get(), D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT};
        src.PlacedFootprint.Footprint = {DXGI_FORMAT_R8G8B8A8_UNORM, w, h, 1, UINT(pitch)};
        cl_->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
        Barrier(tex.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        cl_->Close();
        ID3D12CommandList* lists[] = {cl_.Get()};
        queue_->ExecuteCommandLists(1, lists);
        queue_->Signal(fence_.Get(), ++value_);
        Wait(value_);
        D3D12_SHADER_RESOURCE_VIEW_DESC sv{};
        sv.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        sv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        sv.Texture2D.MipLevels = 1;
        dev_->CreateShaderResourceView(tex.Get(), &sv, SlotCpu(slot));
        textures_[slot] = tex;
        D3D12_GPU_DESCRIPTOR_HANDLE gpu = srv_->GetGPUDescriptorHandleForHeapStart();
        gpu.ptr += UINT64(slot) * srv_inc_;
        return (ImTextureID)(uintptr_t)gpu.ptr;
    }

    void Render() override {
        Resize();
        uint32_t i = swap_->GetCurrentBackBufferIndex();
        Wait(frame_fence_[i]);
        if (diag_) CheckReadback(i);
        alloc_[i]->Reset();
        cl_->Reset(alloc_[i].Get(), nullptr);
        Barrier(bb_[i].Get(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
        D3D12_CPU_DESCRIPTOR_HANDLE rt = rtv_->GetCPUDescriptorHandleForHeapStart();
        rt.ptr += size_t(i) * rtv_inc_;
        const float black[4] = {0, 0, 0, 1};
        cl_->ClearRenderTargetView(rt, black, 0, nullptr);
        cl_->OMSetRenderTargets(1, &rt, FALSE, nullptr);
        if (!xenia_) {
            ID3D12DescriptorHeap* heaps[] = {srv_.Get()};
            cl_->SetDescriptorHeaps(1, heaps);
            NoteTextures();
            if (ring_) RingDescriptors(i);
        }
        // "jitter": the projection's root constants a thousandth of a pixel apart every other frame, so no two frames in
        // a row hand the driver the same values
        if (jitter_)
            if (ImDrawData* dd = ImGui::GetDrawData()) dd->DisplayPos.x = (rb_frames_ & 1) ? 0.001f : 0.0f;
        if (xenia_)
            xe_.Render(ImGui::GetDrawData(), cl_.Get(), i, w_, h_);
        else
            ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), cl_.Get());
        if (diag_) {
            Barrier(bb_[i].Get(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
            CopyRows(i);
            Barrier(bb_[i].Get(), D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_PRESENT);
        } else {
            Barrier(bb_[i].Get(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
            rb_frames_++;
        }
        cl_->Close();
        ID3D12CommandList* lists[] = {cl_.Get()};
        queue_->ExecuteCommandLists(1, lists);
        // a sync interval of 1: the 360 port's (none, tearing allowed) left the black flashes as they were, and in the
        // game it hung the One's GPU at a present
        // "warm": the first 300 frames drawn and read back but not presented (the same back buffer, one at a time)
        bool hold = diag_ && warm_ && rb_frames_ <= 300;
        HRESULT hr = hold ? S_OK : swap_->Present(1, 0);
        queue_->Signal(fence_.Get(), ++value_);
        frame_fence_[i] = value_;
        if (sync_ || hold) Wait(value_);
        if (hold) CheckReadback(i);
        // for the log: the console showed its splash colour between the launcher's frames
        if (hr != S_OK && bad_presents_++ < 8)
            LOGR("launcher: Present %08lX (device %08lX)", (unsigned long)hr, (unsigned long)dev_->GetDeviceRemovedReason());
        using clock = std::chrono::steady_clock;
        auto now = clock::now();
        if (!second_.time_since_epoch().count()) second_ = now;
        frames_++;
        if (double el = std::chrono::duration<double>(now - second_).count(); el >= 2.0) {
            if (reports_++ < 15) {
                DXGI_QUERY_VIDEO_MEMORY_INFO loc{}, sys{};
                ComPtr<IDXGIAdapter> a;
                ComPtr<IDXGIAdapter3> a3;
                if (SUCCEEDED(factory_->EnumAdapterByLuid(dev_->GetAdapterLuid(), IID_PPV_ARGS(&a))) &&
                    SUCCEEDED(a.As(&a3))) {
                    a3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &loc);
                    a3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL, &sys);
                }
                LOGR("launcher: %.1f frames/s, %ux%u; video memory %llu of %llu MB, system %llu of %llu MB",
                     frames_ / el, w_, h_, (unsigned long long)(loc.CurrentUsage >> 20),
                     (unsigned long long)(loc.Budget >> 20), (unsigned long long)(sys.CurrentUsage >> 20),
                     (unsigned long long)(sys.Budget >> 20));
            }
            frames_ = 0;
            second_ = now;
        }
    }

    // the One's black flashes: which descriptor slot each draw reads, logged the first time one is read (an image's or
    // the font atlas's) and when a draw reads none of the three
    void NoteTextures() {
        ImDrawData* dd = ImGui::GetDrawData();
        if (!dd) return;
        uint64_t base = srv_->GetGPUDescriptorHandleForHeapStart().ptr;
        int cmds = 0;
        for (int n = 0; n < dd->CmdListsCount; n++) {
            for (const ImDrawCmd& c : dd->CmdLists[n]->CmdBuffer) {
                if (c.UserCallback) {
                    if (tex_logs_ < 40) {
                        tex_logs_++;
                        LOGR("launcher: frame %llu: a draw callback", (unsigned long long)(rb_frames_ + 1));
                    }
                    continue;
                }
                cmds++;
                uint64_t id = uint64_t(c.GetTexID());
                int slot = id >= base && srv_inc_ ? int((id - base) / srv_inc_) : -1;
                bool bad = slot < 0 || slot >= kSlots || (id - base) % srv_inc_;
                if ((bad || !(seen_slots_ & (1u << slot))) && tex_logs_ < 40) {
                    tex_logs_++;
                    LOGR("launcher: frame %llu: list %d reads %s %llX (%u elements)", (unsigned long long)(rb_frames_ + 1),
                         n, bad ? "NO SLOT" : "slot", bad ? (unsigned long long)id : (unsigned long long)slot,
                         c.ElemCount);
                }
                if (!bad) seen_slots_ |= 1u << slot;
            }
        }
        // what the CPU hands the GPU about the black frames: the vertices' reach and their colours' alpha
        uint64_t f = rb_frames_ + 1;
        if ((f <= 35 || (f >= 250 && f <= 290)) && vtx_logs_ < 90) {
            vtx_logs_++;
            float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
            uint32_t amax = 0, amin = 255;
            for (int n = 0; n < dd->CmdListsCount; n++)
                for (const ImDrawVert& v : dd->CmdLists[n]->VtxBuffer) {
                    x0 = std::min(x0, v.pos.x), x1 = std::max(x1, v.pos.x);
                    y0 = std::min(y0, v.pos.y), y1 = std::max(y1, v.pos.y);
                    amax = std::max<uint32_t>(amax, v.col >> 24), amin = std::min<uint32_t>(amin, v.col >> 24);
                }
            // the draws' clip rectangles: the backend skips a draw whose rectangle is empty
            int empty = 0;
            float cw = 0, ch = 0;
            for (int n = 0; n < dd->CmdListsCount; n++)
                for (const ImDrawCmd& c : dd->CmdLists[n]->CmdBuffer) {
                    float w = c.ClipRect.z - c.ClipRect.x, h = c.ClipRect.w - c.ClipRect.y;
                    if (w <= 0 || h <= 0) empty++;
                    cw = std::max(cw, w), ch = std::max(ch, h);
                }
            LOGR("launcher: frame %llu data: display %.0fx%.0f at %.0f,%.0f scale %.1f; vertices x %.0f..%.0f y %.0f..%.0f, "
                 "alpha %u..%u; %d draws, %d clipped away, largest clip %.0fx%.0f",
                 (unsigned long long)f, dd->DisplaySize.x, dd->DisplaySize.y, dd->DisplayPos.x, dd->DisplayPos.y,
                 dd->FramebufferScale.x, x0, x1, y0, y1, amin, amax, cmds, empty, cw, ch);
        }
        if (cmds != last_cmds_ && tex_logs_ < 40 && rb_frames_ < 400) {
            tex_logs_++;
            LOGR("launcher: frame %llu: %d draws in %d lists (%d vertices)", (unsigned long long)(rb_frames_ + 1), cmds,
                 dd->CmdListsCount, dd->TotalVtxCount);
        }
        last_cmds_ = cmds;
    }
    D3D12_CPU_DESCRIPTOR_HANDLE SlotCpu(int slot) const {
        D3D12_CPU_DESCRIPTOR_HANDLE h = (ring_ ? cpu_ : srv_)->GetCPUDescriptorHandleForHeapStart();
        h.ptr += size_t(slot) * srv_inc_;
        return h;
    }
    // the views copied to back buffer i's part of the heap, and the draws pointed at them
    void RingDescriptors(uint32_t i) {
        D3D12_CPU_DESCRIPTOR_HANDLE dst = srv_->GetCPUDescriptorHandleForHeapStart();
        dst.ptr += size_t(i) * kSlots * srv_inc_;
        dev_->CopyDescriptorsSimple(kSlots, dst, cpu_->GetCPUDescriptorHandleForHeapStart(),
                                    D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        ImDrawData* dd = ImGui::GetDrawData();
        if (!dd) return;
        uint64_t base = srv_->GetGPUDescriptorHandleForHeapStart().ptr;
        for (int n = 0; n < dd->CmdListsCount; n++)
            for (ImDrawCmd& c : dd->CmdLists[n]->CmdBuffer) {
                uint64_t id = uint64_t(c.TextureId);
                if (id < base || id >= base + uint64_t(kSlots) * srv_inc_) continue;
                c.TextureId = ImTextureID(id + uint64_t(i) * kSlots * srv_inc_);
            }
    }

    uint32_t seen_slots_ = 0;
    int tex_logs_ = 0, last_cmds_ = -1, vtx_logs_ = 0;

    // the One's black flashes: rows of every presented frame read back, so the log tells a black frame the
    // launcher made from a picture the console or the TV blanked
    static constexpr int kRows = 7;
    uint32_t RowPitch() const { return (w_ * 4 + 255) & ~255u; }
    void CopyRows(uint32_t i) {
        uint64_t size = uint64_t(RowPitch()) * kRows;
        if (!rb_[i] || rb_size_[i] != size) {
            rb_[i].Reset();
            D3D12_HEAP_PROPERTIES hp{D3D12_HEAP_TYPE_READBACK};
            D3D12_RESOURCE_DESC bd{};
            bd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
            bd.Width = size;
            bd.Height = bd.DepthOrArraySize = bd.MipLevels = 1;
            bd.SampleDesc.Count = 1;
            bd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
            if (FAILED(dev_->CreateCommittedResource(&hp, NoZero(hp), &bd, D3D12_RESOURCE_STATE_COPY_DEST,
                                                     nullptr, IID_PPV_ARGS(&rb_[i]))))
                return;
            rb_size_[i] = size;
        }
        for (int r = 0; r < kRows; r++) {
            UINT y = UINT(uint64_t(h_) * (r + 1) / (kRows + 1));
            D3D12_TEXTURE_COPY_LOCATION dst{};
            dst.pResource = rb_[i].Get();
            dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
            dst.PlacedFootprint.Offset = uint64_t(RowPitch()) * r;
            dst.PlacedFootprint.Footprint = {DXGI_FORMAT_B8G8R8A8_UNORM, w_, 1, 1, RowPitch()};
            D3D12_TEXTURE_COPY_LOCATION src{};
            src.pResource = bb_[i].Get();
            src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
            D3D12_BOX box{0, y, 0, w_, y + 1, 1};
            cl_->CopyTextureRegion(&dst, 0, 0, 0, &src, &box);
        }
        ImDrawData* dd = ImGui::GetDrawData();
        rb_lists_[i] = dd ? dd->CmdListsCount : -1;
        rb_vtx_[i] = dd ? dd->TotalVtxCount : -1;
        rb_frame_[i] = ++rb_frames_;
        rb_pending_[i] = true;
    }
    void CheckReadback(uint32_t i) {
        if (!rb_pending_[i] || !rb_[i]) return;
        rb_pending_[i] = false;
        uint8_t* p = nullptr;
        D3D12_RANGE rr{0, SIZE_T(rb_size_[i])};
        if (FAILED(rb_[i]->Map(0, &rr, reinterpret_cast<void**>(&p)))) return;
        uint64_t sum = 0, n = 0;
        uint32_t brightest = 0, alpha_min = 255, alpha_max = 0;
        for (int r = 0; r < kRows; r++)
            for (uint32_t x = 0; x < w_; x += 4) {
                const uint8_t* px = p + size_t(RowPitch()) * r + size_t(x) * 4;
                uint32_t v = std::max({px[0], px[1], px[2]});
                sum += v;
                n++;
                brightest = std::max(brightest, v);
                alpha_min = std::min<uint32_t>(alpha_min, px[3]);
                alpha_max = std::max<uint32_t>(alpha_max, px[3]);
            }
        D3D12_RANGE none{0, 0};
        rb_[i]->Unmap(0, &none);
        double mean = n ? double(sum) / double(n) : 0;
        bool black = brightest < 8;
        auto now = std::chrono::steady_clock::now();
        if (rb_frame_[i] % 600 == 1 && rb_logs_ < 200) {
            rb_logs_++;
            LOGR("launcher: frame %llu read back: mean %.1f, brightest %u (%d lists, %d vertices)",
                 (unsigned long long)rb_frame_[i], mean, brightest, rb_lists_[i], rb_vtx_[i]);
        }
        if (black != rb_black_ && rb_logs_ < 200) {
            rb_logs_++;
            double ms = std::chrono::duration<double, std::milli>(now - rb_since_).count();
            if (black)
                LOGR("launcher: frame %llu presented BLACK (mean %.1f, alpha %u to %u; %d lists, %d vertices), after %.0f ms "
                     "of picture",
                     (unsigned long long)rb_frame_[i], mean, alpha_min, alpha_max, rb_lists_[i], rb_vtx_[i], ms);
            else
                LOGR("launcher: frame %llu has its picture again (mean %.1f, alpha %u to %u), after %.0f ms black",
                     (unsigned long long)rb_frame_[i], mean, alpha_min, alpha_max, ms);
            rb_black_ = black;
            rb_since_ = now;
        }
    }

    void Idle() override { Wait(value_); }

    void Shutdown() override {
        if (!dev_) return;
        Wait(value_);
        if (xenia_) {
            xe_.Shutdown();
            ImGui::GetIO().BackendRendererName = nullptr;
            ImGui::GetIO().BackendFlags &= ~ImGuiBackendFlags_RendererHasVtxOffset;
        } else {
            ImGui_ImplDX12_Shutdown();
        }
        ImGui_UwpReleaseSampler();
        for (auto& t : textures_) t.Reset();
        for (auto& r : rb_) r.Reset();
        for (auto& b : bb_) b.Reset();
        swap_.Reset();
        cl_.Reset();
        for (auto& a : alloc_) a.Reset();
        rtv_.Reset();
        srv_.Reset();
        cpu_.Reset();
        fence_.Reset();
        queue_.Reset();
        dev_.Reset();
        factory_.Reset();
        if (event_) CloseHandle(event_);
        event_ = nullptr;
    }

private:
    void Views() {
        D3D12_CPU_DESCRIPTOR_HANDLE h = rtv_->GetCPUDescriptorHandleForHeapStart();
        for (int i = 0; i < kFrames; i++) {
            swap_->GetBuffer(i, IID_PPV_ARGS(&bb_[i]));
            dev_->CreateRenderTargetView(bb_[i].Get(), nullptr, h);
            h.ptr += rtv_inc_;
        }
    }

    // a PC's window can change size; a console's cannot
    void Resize() {
        uint32_t w, h;
        uwp::ScreenPixels(w, h);
        if (w == w_ && h == h_) return;
        bool log = resize_logs_++ < 10;
        if (log) LOGR("launcher: swap chain %ux%u -> %ux%u", w_, h_, w, h);
        Wait(value_);
        for (auto& b : bb_) b.Reset();
        if (HRESULT hr = swap_->ResizeBuffers(kFrames, w, h, DXGI_FORMAT_B8G8R8A8_UNORM, 0); FAILED(hr)) {
            if (log) LOGR("launcher: ResizeBuffers %08lX", (unsigned long)hr);
            Views();  // the old buffers again: drawing on with none was the GPU's undoing
            return;
        }
        w_ = w;
        h_ = h;
        Views();
    }

    void Wait(uint64_t v) {
        if (!v || fence_->GetCompletedValue() >= v) return;
        fence_->SetEventOnCompletion(v, event_);
        WaitForSingleObject(event_, INFINITE);
    }

    D3D12_HEAP_FLAGS NoZero(const D3D12_HEAP_PROPERTIES& h) const {
        return h.Type == D3D12_HEAP_TYPE_UPLOAD || h.Type == D3D12_HEAP_TYPE_READBACK ? no_zero_ : D3D12_HEAP_FLAG_NONE;
    }
    void Barrier(ID3D12Resource* r, D3D12_RESOURCE_STATES from, D3D12_RESOURCE_STATES to) {
        D3D12_RESOURCE_BARRIER b{};
        b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        b.Transition.pResource = r;
        b.Transition.StateBefore = from;
        b.Transition.StateAfter = to;
        b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        cl_->ResourceBarrier(1, &b);
    }

    ComPtr<IDXGIFactory4> factory_;
    ComPtr<ID3D12Device> dev_;
    ComPtr<ID3D12CommandQueue> queue_;
    ComPtr<IDXGISwapChain3> swap_;
    ComPtr<ID3D12DescriptorHeap> rtv_, srv_, cpu_;
    ComPtr<ID3D12CommandAllocator> alloc_[kFrames];
    ComPtr<ID3D12GraphicsCommandList> cl_;
    ComPtr<ID3D12Resource> bb_[kFrames];
    ComPtr<ID3D12Resource> textures_[kSlots];
    ComPtr<ID3D12Fence> fence_;
    int reports_ = 0, resize_logs_ = 0;
    D3D12_HEAP_FLAGS no_zero_ = D3D12_HEAP_FLAG_NONE;
    ComPtr<ID3D12Resource> rb_[kFrames];
    uint64_t rb_size_[kFrames] = {}, rb_frame_[kFrames] = {}, rb_frames_ = 0;
    int rb_lists_[kFrames] = {}, rb_vtx_[kFrames] = {}, rb_logs_ = 0;
    bool rb_pending_[kFrames] = {}, rb_black_ = false;
    std::chrono::steady_clock::time_point rb_since_ = std::chrono::steady_clock::now();
    uint32_t frames_ = 0;
    std::chrono::steady_clock::time_point second_{};
    HANDLE event_ = nullptr;
    uint64_t value_ = 0, frame_fence_[kFrames] = {};
    uint32_t rtv_inc_ = 0, srv_inc_ = 0;
    bool objects_ = false;
    bool sync_ = false, ring_ = false, warm_ = false, jitter_ = false, xenia_ = true, diag_ = false;
    XeDrawer xe_;
};

// the words of LocalState\launcher_d3d12, for the tests that are the launcher's own ("stay": no count to the game)
std::string g_launcher_tests;

// Direct3D 12 with the 360 port's drawer; Direct3D 11 when a file launcher_d3d11 is in LocalState, or when 12 does not
// start (Run): an app, not a game, in Dev Home gets no D3D12 device
std::unique_ptr<Renderer> MakeRenderer() {
    std::error_code ec;
    if (fs::exists(uwp::LocalState() / "launcher_d3d11", ec)) {
        LOGR("launcher: Direct3D 11 (LocalState\\launcher_d3d11)");
        return std::make_unique<Renderer11>();
    }
    fs::path flag = uwp::LocalState() / "launcher_d3d12";
    bool tests_file = fs::exists(flag, ec);
    if (tests_file) {
        std::ifstream f(flag);
        g_launcher_tests.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        LOGR("launcher: tests (LocalState\\launcher_d3d12): %s", g_launcher_tests.c_str());
    }
    return std::make_unique<Renderer12>(g_launcher_tests, tests_file);
}

// ---------------------------------------------------------------- the game check
enum class Check { None, Checking, Good, Other, Bad, NoAccess };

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

Check CheckImage(const fs::path& path, uint64_t& size) {
    size = 0;
    HANDLE h = HANDLE(uwp::OpenForRead(path, false));
    if (h == INVALID_HANDLE_VALUE || !h) return Check::NoAccess;
    LARGE_INTEGER s{};
    if (GetFileSizeEx(h, &s)) size = uint64_t(s.QuadPart);
    CloseHandle(h);
    kernel::Disc disc;
    std::string error;
    std::vector<uint8_t> xbe;
    if (!disc.Open(path, error)) {
        LOGW("launcher: %s: %s", path.string().c_str(), error.c_str());
        return Check::Bad;
    }
    if (!disc.Load(IMAGE_XBE, xbe)) return Check::Bad;
    return Sha1(xbe) == kImageSha1 ? Check::Good : Check::Other;
}

Check CheckFolder(const fs::path& dir) {
    std::vector<uint8_t> xbe = ReadAll((dir / IMAGE_XBE).wstring());
    if (xbe.empty()) {
        std::error_code ec;
        return fs::exists(dir, ec) ? Check::Bad : Check::NoAccess;
    }
    WIN32_FILE_ATTRIBUTE_DATA a{};
    bool nfs = GetFileAttributesExFromAppW((dir / L"NFS").c_str(), GetFileExInfoStandard, &a) &&
               (a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY);
    if (!nfs) return Check::Bad;
    return Sha1(xbe) == kImageSha1 ? Check::Good : Check::Other;
}

bool EndsWith(std::wstring name, const wchar_t* ext) {
    for (auto& c : name) c = wchar_t(towlower(c));
    size_t n = wcslen(ext);
    return name.size() >= n && name.compare(name.size() - n, n, ext) == 0;
}

// ---------------------------------------------------------------- saves: stored .zip files
const uint32_t* CrcTable() {
    static uint32_t t[256];
    static bool made = false;
    if (!made) {
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t c = i;
            for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            t[i] = c;
        }
        made = true;
    }
    return t;
}

uint32_t Crc32(const uint8_t* p, size_t n) {
    const uint32_t* t = CrcTable();
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++) c = t[(c ^ p[i]) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

void Put16(std::vector<uint8_t>& v, uint32_t x) {
    v.push_back(uint8_t(x));
    v.push_back(uint8_t(x >> 8));
}
void Put32(std::vector<uint8_t>& v, uint32_t x) {
    Put16(v, x & 0xFFFF);
    Put16(v, x >> 16);
}
uint32_t Get16(const uint8_t* p) { return uint32_t(p[0]) | uint32_t(p[1]) << 8; }
uint32_t Get32(const uint8_t* p) { return Get16(p) | Get16(p + 2) << 16; }

struct ZipFile {
    std::string name;  // forward slashes
    std::vector<uint8_t> data;
};

std::vector<uint8_t> MakeZip(const std::vector<ZipFile>& files) {
    std::vector<uint8_t> out, central;
    std::time_t now = std::time(nullptr);
    std::tm tm{};
    localtime_s(&tm, &now);
    uint32_t dos_time = uint32_t(tm.tm_hour << 11 | tm.tm_min << 5 | tm.tm_sec / 2);
    uint32_t dos_date = uint32_t((tm.tm_year - 80) << 9 | (tm.tm_mon + 1) << 5 | tm.tm_mday);
    for (const ZipFile& f : files) {
        uint32_t crc = Crc32(f.data.data(), f.data.size());
        uint32_t offset = uint32_t(out.size());
        Put32(out, 0x04034B50);
        Put16(out, 20);
        Put16(out, 0x0800);  // UTF-8 names
        Put16(out, 0);       // stored
        Put16(out, dos_time);
        Put16(out, dos_date);
        Put32(out, crc);
        Put32(out, uint32_t(f.data.size()));
        Put32(out, uint32_t(f.data.size()));
        Put16(out, uint32_t(f.name.size()));
        Put16(out, 0);
        out.insert(out.end(), f.name.begin(), f.name.end());
        out.insert(out.end(), f.data.begin(), f.data.end());
        Put32(central, 0x02014B50);
        Put16(central, 20);
        Put16(central, 20);
        Put16(central, 0x0800);
        Put16(central, 0);
        Put16(central, dos_time);
        Put16(central, dos_date);
        Put32(central, crc);
        Put32(central, uint32_t(f.data.size()));
        Put32(central, uint32_t(f.data.size()));
        Put16(central, uint32_t(f.name.size()));
        Put16(central, 0);
        Put16(central, 0);
        Put16(central, 0);
        Put16(central, 0);
        Put32(central, 0);
        Put32(central, offset);
        central.insert(central.end(), f.name.begin(), f.name.end());
    }
    uint32_t central_at = uint32_t(out.size());
    out.insert(out.end(), central.begin(), central.end());
    Put32(out, 0x06054B50);
    Put16(out, 0);
    Put16(out, 0);
    Put16(out, uint32_t(files.size()));
    Put16(out, uint32_t(files.size()));
    Put32(out, uint32_t(central.size()));
    Put32(out, central_at);
    Put16(out, 0);
    return out;
}

// a backup's files, checked: stored, whole, and only saves; error is the message when not
bool ReadZip(const std::vector<uint8_t>& z, std::vector<ZipFile>& files, std::string& error) {
    files.clear();
    if (z.size() < 22) return error = T(kZipBad), false;
    size_t end = std::string::npos;
    for (size_t i = z.size() - 22 + 1; i-- > 0 && z.size() - i < 22 + 65536;)
        if (Get32(&z[i]) == 0x06054B50) {
            end = i;
            break;
        }
    if (end == std::string::npos) return error = T(kZipBad), false;
    uint32_t count = Get16(&z[end + 10]), at = Get32(&z[end + 16]);
    for (uint32_t n = 0; n < count; n++) {
        if (size_t(at) + 46 > z.size() || Get32(&z[at]) != 0x02014B50) return error = T(kZipBad), false;
        uint32_t method = Get16(&z[at + 10]), crc = Get32(&z[at + 16]), csize = Get32(&z[at + 20]),
                 usize = Get32(&z[at + 24]), nlen = Get16(&z[at + 28]), xlen = Get16(&z[at + 30]),
                 clen = Get16(&z[at + 32]), local = Get32(&z[at + 42]);
        if (size_t(at) + 46 + nlen > z.size()) return error = T(kZipBad), false;
        std::string name(reinterpret_cast<const char*>(&z[at + 46]), nlen);
        at += 46 + nlen + xlen + clen;
        if (name.empty() || name.back() == '/') continue;  // folders
        if (method != 0 || csize != usize) return error = Format(T(kZipCompressed), name.c_str()), false;
        bool save = (name.rfind("UDATA/4541007b/", 0) == 0 || name.rfind("TDATA/4541007b/", 0) == 0) &&
                    name.find("..") == std::string::npos && name.find('\\') == std::string::npos &&
                    name.find(':') == std::string::npos;
        if (!save) {
            if (name == "nfsmw_partidas.txt") continue;
            return error = Format(T(kZipIntruder), name.c_str()), false;
        }
        if (size_t(local) + 30 > z.size() || Get32(&z[local]) != 0x04034B50) return error = T(kZipBad), false;
        size_t data = size_t(local) + 30 + Get16(&z[local + 26]) + Get16(&z[local + 28]);
        if (data + usize > z.size()) return error = T(kZipBad), false;
        if (Crc32(&z[data], usize) != crc) return error = Format(T(kZipDamaged), name.c_str()), false;
        files.push_back({name, std::vector<uint8_t>(z.begin() + data, z.begin() + data + usize)});
    }
    if (files.empty()) return error = T(kZipEmpty), false;
    return true;
}

fs::path HddDir() { return uwp::LocalState() / "hdd"; }

// every save file, as the zip names them
std::vector<ZipFile> CollectSaves() {
    std::vector<ZipFile> out;
    std::error_code ec;
    for (const char* top : {"UDATA", "TDATA"}) {
        fs::path dir = HddDir() / top / "4541007b";
        if (!fs::is_directory(dir, ec)) continue;
        for (auto it = fs::recursive_directory_iterator(dir, ec); !ec && it != fs::recursive_directory_iterator();
             it.increment(ec)) {
            if (!it->is_regular_file(ec)) continue;
            std::ifstream f(it->path(), std::ios::binary);
            ZipFile z;
            z.name = (fs::path(top) / fs::relative(it->path(), HddDir() / top, ec)).generic_string();
            z.data.assign(std::istreambuf_iterator<char>(f), {});
            out.push_back(std::move(z));
        }
    }
    return out;
}

std::time_t ToTimeT(fs::file_time_type t) {
    // the MSVC library counts 100 ns from 1601, as FILETIME does
    long long ticks = t.time_since_epoch().count();
    return std::time_t((ticks - 116444736000000000ll) / 10000000ll);
}

struct SavesSummary {
    int profiles = 0;
    uint64_t bytes = 0;
    std::time_t last = 0;
};

SavesSummary Summarize() {
    SavesSummary s;
    std::error_code ec;
    fs::path udata = HddDir() / "UDATA" / "4541007b";
    for (auto& d : fs::directory_iterator(udata, ec))
        if (d.is_directory(ec)) s.profiles++;
    for (auto it = fs::recursive_directory_iterator(udata, ec); !ec && it != fs::recursive_directory_iterator();
         it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        s.bytes += it->file_size(ec);
        s.last = std::max(s.last, ToTimeT(it->last_write_time(ec)));
    }
    return s;
}

constexpr const wchar_t* kUsbFolder = L"NFSMW Black Edition";

// a backup found: on the console (path) or a USB drive (file)
struct Backup {
    std::string name, where;
    uint64_t size = 0;
    std::time_t date = 0;
    fs::path path;
    ws::StorageFile file{nullptr};
};

// ---------------------------------------------------------------- the browser
struct Item {
    enum Kind { App, Drive, Letter, Folder, Iso } kind = Folder;
    std::string label;
    std::wstring path;
    ws::StorageFolder folder{nullptr};
    ws::StorageFile file{nullptr};
};

struct Level {
    std::string title;
    ws::StorageFolder folder{nullptr};
    std::vector<Item> items;
    bool has_game = false;
};

// ---------------------------------------------------------------- the launcher
class Launcher {
public:
    explicit Launcher(uwp::LaunchChoice& choice) : choice_(choice) {}

    bool Run() {
        LoadChoice();
        ApplyLanguage();
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        // keyboard navigation only, as the 360's: the controller comes in as keys (uwp::FeedPadAsKeys)
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.BackendPlatformName = "uwp_launcher";
        LoadFonts();
        bool made = renderer_->Init();
        if (!made && !dynamic_cast<Renderer11*>(renderer_.get())) {
            LOGR("launcher: Direct3D 12 did not start; Direct3D 11 instead");
            renderer_->Shutdown();
            renderer_ = std::make_unique<Renderer11>();
            made = renderer_->Init();
        }
        if (!made) {
            LOGE("launcher: no renderer; starting the remembered game, if any");
            renderer_->Shutdown();
            ImGui::DestroyContext();
            return !choice_.game.empty();
        }
        LoadImages();
        Start();
        bool play = false, alive = true;
        while (!play && (alive = uwp::PumpEvents())) {
            if (!uwp::Visible()) {
                Sleep(50);
                continue;
            }
            Frame(play);
            renderer_->Render();
        }
        renderer_->Shutdown();
        ImGui::DestroyContext();
        for (auto& t : jobs_)
            if (t.joinable()) t.join();
        SaveChoice();
        if (play) app::Save();
        return alive && play;
    }

private:
    // ---- fonts and pictures
    // a face of C:\Windows\Fonts (index: which one, in a .ttc)
    struct Face {
        const wchar_t* file;
        int index;
    };

    const std::vector<uint8_t>* FontFile(const wchar_t* file) {
        auto& slot = font_files_[file];
        if (!slot) {
            auto data = std::make_unique<std::vector<uint8_t>>(ReadAll(std::wstring(L"C:\\Windows\\Fonts\\") + file));
            if (data->empty()) return nullptr;
            slot = std::move(data);
        }
        return slot.get();
    }

    template <size_t N>
    const Face* FirstFace(const Face (&faces)[N]) {
        for (const Face& f : faces)
            if (FontFile(f.file)) return &f;
        return nullptr;
    }

    ImFont* AddFace(const Face* face, float px, const ImWchar* ranges, bool merge) {
        if (!face) return nullptr;
        const std::vector<uint8_t>* data = FontFile(face->file);
        if (!data) return nullptr;
        ImFontConfig c;
        c.FontDataOwnedByAtlas = false;
        c.FontNo = face->index;
        c.MergeMode = merge;
        // oversampling smooths small Latin text; CJK glyphs, being many, would take twice the atlas
        c.OversampleH = !merge && px < 36 ? 2 : 1;
        c.OversampleV = 1;
        return ImGui::GetIO().Fonts->AddFontFromMemoryTTF(const_cast<uint8_t*>(data->data()), int(data->size()), px, &c,
                                                         ranges);
    }

    // only the glyphs the texts use go into the atlas: Japanese, Korean and Chinese need a face of their own, made
    // again when the language changes (fonts_dirty_)
    void LoadFonts() {
        uint32_t w, h;
        uwp::ScreenPixels(w, h);
        scale_ = std::clamp(float(h) / 1080.0f, 0.55f, 2.0f);
        static const Face kLatin[] = {{L"segoeui.ttf", 0}, {L"arial.ttf", 0}};
        static const Face kLatinBold[] = {{L"segoeuib.ttf", 0}, {L"seguisb.ttf", 0}, {L"arialbd.ttf", 0}, {L"segoeui.ttf", 0}};
        // the UI faces of Windows (Yu Gothic UI, Malgun Gothic, Microsoft JhengHei UI), then older ones
        static const Face kJaFaces[] = {{L"YuGothM.ttc", 1}, {L"msgothic.ttc", 1}};
        static const Face kJaBoldFaces[] = {{L"YuGothB.ttc", 1}, {L"YuGothM.ttc", 1}, {L"msgothic.ttc", 1}};
        static const Face kKoFaces[] = {{L"malgun.ttf", 0}, {L"gulim.ttc", 0}};
        static const Face kKoBoldFaces[] = {{L"malgunbd.ttf", 0}, {L"malgun.ttf", 0}, {L"gulim.ttc", 0}};
        static const Face kZhFaces[] = {{L"msjh.ttc", 1}, {L"mingliu.ttc", 0}};
        static const Face kZhBold[] = {{L"msjhbd.ttc", 1}, {L"msjh.ttc", 1}, {L"mingliu.ttc", 0}};
        // the selector's names in their own scripts: Malgun Gothic has the three
        static const Face kNames[] = {{L"malgun.ttf", 0}, {L"YuGothM.ttc", 1}, {L"msjh.ttc", 1}};

        ImGuiIO& io = ImGui::GetIO();
        int want = ChosenLanguage();
        const Face *cjk = nullptr, *cjk_bold = nullptr;
        if (IsCjk(want)) {
            cjk = want == kJa ? FirstFace(kJaFaces) : want == kKo ? FirstFace(kKoFaces) : FirstFace(kZhFaces);
            cjk_bold = want == kJa ? FirstFace(kJaBoldFaces) : want == kKo ? FirstFace(kKoBoldFaces) : FirstFace(kZhBold);
            g_cjk_font_missing = !cjk;
            if (!cjk) LOGW("launcher: no font for %s on this system: English", kLangCodes[want]);
        }
        ApplyLanguage();
        int lang = g_lang;
        const Face* names = FirstFace(kNames);

        // the ranges have to outlive the atlas's build, which comes later
        static const ImWchar kLatinRanges[] = {0x0020, 0x00FF, 0x0100, 0x017F, 0x2010, 0x2027, 0};
        static const ImWchar kCjkPunct[] = {0x3000, 0x303F, 0xFF00, 0xFF60, 0xFFE0, 0xFFE6, 0};
        static const ImWchar kKana[] = {0x3040, 0x30FF, 0};
        static ImVector<ImWchar> text_ranges, head_ranges;
        text_ranges.clear();
        head_ranges.clear();
        {
            ImFontGlyphRangesBuilder b;
            b.AddRanges(kLatinRanges);
            for (int i = 0; i < kTextCount; i++) b.AddText(kTexts[i][lang]);
            for (const char* n : kLangNames) b.AddText(n);
            if (cjk && lang == want) {
                b.AddRanges(kCjkPunct);
                if (lang == kJa) b.AddRanges(kKana);  // drive and folder names come in kana too
            }
            b.BuildRanges(&text_ranges);
        }
        {
            ImFontGlyphRangesBuilder b;
            b.AddRanges(kLatinRanges);
            b.AddText(kTexts[kPlay][lang]);
            b.BuildRanges(&head_ranges);
        }
        bool use_cjk = cjk && lang == want;
        auto add = [&](const Face* latin, const Face* own, float px, const ImVector<ImWchar>& ranges, bool with_names) {
            ImFont* f = AddFace(latin, px, ranges.Data, false);
            if (!f) return f;
            if (use_cjk) AddFace(own, px, ranges.Data, true);
            if (with_names && names && !(use_cjk && own && wcscmp(own->file, names->file) == 0))
                AddFace(names, px, ranges.Data, true);
            return f;
        };
        const Face* latin = FirstFace(kLatin);
        const Face* bold = FirstFace(kLatinBold);
        font_ = add(latin, cjk, std::round(28.0f * scale_), text_ranges, true);
        small_ = add(latin, cjk, std::round(22.0f * scale_), text_ranges, false);
        title_ = add(bold ? bold : latin, cjk_bold ? cjk_bold : cjk, std::round(52.0f * scale_), head_ranges, false);
        play_ = add(bold ? bold : latin, cjk_bold ? cjk_bold : cjk, std::round(34.0f * scale_), head_ranges, false);
        if (!font_ || !small_ || !title_ || !play_) {
            // no system font readable: ImGui's own, scaled
            io.Fonts->Clear();
            auto def = [&](float px) {
                ImFontConfig c;
                c.SizePixels = std::round(px * scale_);
                return io.Fonts->AddFontDefault(&c);
            };
            font_ = def(24);
            small_ = def(19);
            title_ = def(44);
            play_ = def(30);
        }
        LOGI("launcher: fonts for %s%s", kLangCodes[lang], use_cjk ? " (with its own face)" : "");
    }

    void LoadImages() {
        auto load = [&](const char* name, int slot, ImVec2& size) -> ImTextureID {
            for (const fs::path& dir : {uwp::LocalState(), uwp::InstallDir() / "Assets"}) {
                std::vector<uint8_t> rgba;
                uint32_t w = 0, h = 0;
                if (!DecodeImage(ReadAll((dir / name).wstring()), rgba, w, h)) continue;
                size = ImVec2(float(w), float(h));
                return renderer_->Texture(slot, rgba, w, h);
            }
            return ImTextureID(0);
        };
        backdrop_ = load("fondo_lanzador.png", 1, backdrop_size_);
        icon_ = load("Square71x71Logo.png", 2, icon_size_);
        try {
            auto v = winrt::Windows::ApplicationModel::Package::Current().Id().Version();
            version_ = Format("%u.%u.%u.%u", v.Major, v.Minor, v.Build, v.Revision);
        } catch (...) {
            version_ = "-";
        }
    }

    // ---- background work, on threads of their own (MTA, where WinRT's waits are allowed)
    void Job(std::function<void()> f) {
        jobs_.emplace_back([f = std::move(f)] {
            winrt::init_apartment(winrt::apartment_type::multi_threaded);
            try {
                f();
            } catch (const winrt::hresult_error& e) {
                LOGW("launcher: job failed: %08X", uint32_t(e.code()));
            } catch (...) {
                LOGW("launcher: job failed");
            }
        });
    }

    // the boot: the system's remembered file, USB drives' images (remembered so they open by path), then the choice
    void Start() {
        opened_ = std::chrono::steady_clock::now();
        check_ = choice_.game.empty() ? Check::None : Check::Checking;
        OpenRoot();
        Job([this] {
            try {
                auto list = ws::AccessCache::StorageApplicationPermissions::FutureAccessList();
                if (list.ContainsItem(L"game")) {
                    ws::StorageFile f = list.GetFileAsync(L"game").get();
                    uwp::RememberStorageFile(fs::path(std::wstring(f.Path())), winrt::get_abi(f));
                }
            } catch (...) {
            }
            fs::path found;
            try {
                for (const auto& drive : ws::KnownFolders::RemovableDevices().GetFoldersAsync().get()) {
                    std::vector<ws::StorageFolder> folders{drive};
                    try {
                        folders.push_back(drive.GetFolderAsync(L"MostWanted").get());
                    } catch (...) {
                    }
                    for (const auto& folder : folders) {
                        try {
                            for (const auto& file : folder.GetFilesAsync().get()) {
                                if (!EndsWith(std::wstring(file.Name()), L".iso")) continue;
                                fs::path p(std::wstring(file.Path()));
                                uwp::RememberStorageFile(p, winrt::get_abi(file));
                                if (found.empty()) found = p;
                            }
                        } catch (...) {
                        }
                    }
                }
            } catch (...) {
            }
            fs::path game;
            bool image = true;
            {
                std::lock_guard lock(lock_);
                if (choice_.game.empty()) {
                    // nothing chosen yet: LocalState's extracted game or first image, else a USB drive's first image
                    std::error_code ec;
                    if (fs::exists(uwp::LocalState() / "game" / IMAGE_XBE, ec)) {
                        choice_.game = uwp::LocalState() / "game";
                        choice_.is_image = false;
                    } else {
                        for (const fs::path& dir : {uwp::LocalState(), uwp::LocalState() / "game"})
                            for (auto& f : fs::directory_iterator(dir, ec))
                                if (choice_.game.empty() && EndsWith(f.path().filename().wstring(), L".iso"))
                                    choice_.game = f.path(), choice_.is_image = true;
                        if (choice_.game.empty() && !found.empty()) choice_.game = found, choice_.is_image = true;
                    }
                    auto_picked_ = !choice_.game.empty();
                }
                game = choice_.game;
                image = choice_.is_image;
                if (!game.empty()) check_ = Check::Checking;
            }
            if (!game.empty()) RunCheck(game, image);
            std::lock_guard lock(lock_);
            boot_done_ = true;
            if (check_ == Check::Good && direct_ && !auto_picked_ && !count_cancelled_)
                count_from_ = std::chrono::steady_clock::now();
                // "stay": the launcher left on screen for a renderer's test, whatever the direct start says
                if (g_launcher_tests.find("stay") != std::string::npos) count_cancelled_ = true;
        });
    }

    // on a job's thread
    void RunCheck(const fs::path& game, bool image) {
        uint64_t size = 0;
        Check c = image ? CheckImage(game, size) : CheckFolder(game);
        LOGR("Launcher: %s: %s", game.string().c_str(),
             c == Check::Good ? "good" : c == Check::Other ? "another release" : c == Check::NoAccess ? "no access" : "not the game");
        std::lock_guard lock(lock_);
        if (choice_.game != game) return;  // chosen again since
        check_ = c;
        game_size_ = size;
    }

    void Choose(const fs::path& game, bool image) {
        choice_.game = game;
        choice_.is_image = image;
        check_ = Check::Checking;
        count_cancelled_ = true;
        Job([this, game, image] { RunCheck(game, image); });
    }

    void Browse() {
        try {
            ws::Pickers::FileOpenPicker picker;
            picker.ViewMode(ws::Pickers::PickerViewMode::List);
            picker.FileTypeFilter().Append(L".iso");
            picker.PickSingleFileAsync().Completed(
                [this](const wf::IAsyncOperation<ws::StorageFile>& op, wf::AsyncStatus status) {
                    if (status != wf::AsyncStatus::Completed) return;
                    ws::StorageFile file = op.GetResults();
                    if (!file) return;
                    fs::path path(std::wstring(file.Path()));
                    uwp::RememberStorageFile(path, winrt::get_abi(file));
                    try {
                        ws::AccessCache::StorageApplicationPermissions::FutureAccessList().AddOrReplace(L"game", file);
                    } catch (...) {
                    }
                    std::lock_guard lock(lock_);
                    picked_ = path;
                });
        } catch (const winrt::hresult_error& e) {
            browse_error_ = Format(T(kNoPicker), uint32_t(e.code()));
        }
    }

    // ---- the browser's levels
    void OpenRoot() {
        listing_ = true;
        Job([this] {
            Level root;
            Item app;
            app.kind = Item::App;
            app.label = T(kAppFolder);
            app.path = uwp::LocalState().wstring();
            try {
                app.folder = ws::ApplicationData::Current().LocalFolder();
            } catch (...) {
            }
            root.items.push_back(app);
            std::vector<std::wstring> usb_paths;
            try {
                for (const auto& drive : ws::KnownFolders::RemovableDevices().GetFoldersAsync().get()) {
                    Item i;
                    i.kind = Item::Drive;
                    i.folder = drive;
                    i.path = std::wstring(drive.Path());
                    i.label = std::string(T(kTagDrive)) + "  " + winrt::to_string(drive.DisplayName());
                    usb_paths.push_back(i.path);
                    root.items.push_back(i);
                }
            } catch (...) {
            }
            DWORD letters = GetLogicalDrives();
            for (int d = 0; d < 26; d++) {
                if (!(letters & (1u << d))) continue;
                std::wstring path = std::wstring(1, wchar_t(L'A' + d)) + L":\\";
                if (std::find(usb_paths.begin(), usb_paths.end(), path) != usb_paths.end()) continue;
                Item i;
                i.kind = Item::Letter;
                i.path = path;
                i.label = std::string(T(kTagDrive)) + "  " + Format(T(kDriveLetter), uwp::Utf8(path.substr(0, 2)).c_str());
                root.items.push_back(i);
            }
            std::lock_guard lock(lock_);
            root_ = std::move(root);
            listing_ = false;
        });
    }

    void Enter(const Item& item) {
        listing_ = true;
        browse_error_.clear();
        Item it = item;
        Job([this, it] {
            Level l;
            std::string error;
            try {
                l.folder = it.folder ? it.folder : ws::StorageFolder::GetFolderFromPathAsync(it.path).get();
                l.title = uwp::Utf8(std::wstring(l.folder.Path()));
                if (it.kind == Item::App) l.title = T(kAppFolder);
                bool xbe = false, nfs = false;
                for (const auto& f : l.folder.GetFoldersAsync().get()) {
                    Item i;
                    i.kind = Item::Folder;
                    i.folder = f;
                    i.path = std::wstring(f.Path());
                    std::wstring name(f.Name());
                    if (EndsWith(name, L"nfs") && name.size() == 3) nfs = true;
                    i.label = std::string(T(kTagFolder)) + "  " + uwp::Utf8(name);
                    l.items.push_back(i);
                }
                for (const auto& f : l.folder.GetFilesAsync().get()) {
                    std::wstring name(f.Name());
                    if (EndsWith(name, L"default.xbe") && name.size() == 11) xbe = true;
                    if (!EndsWith(name, L".iso")) continue;
                    Item i;
                    i.kind = Item::Iso;
                    i.file = f;
                    i.path = std::wstring(f.Path());
                    i.label = "[iso]  " + uwp::Utf8(name);
                    l.items.push_back(i);
                }
                l.has_game = xbe && nfs;
            } catch (const winrt::hresult_error& e) {
                uint32_t code = uint32_t(e.code());
                error = code == 0x80070005u ? T(kNoPermission) : Format(T(kNoRead), code);
            }
            std::lock_guard lock(lock_);
            listing_ = false;
            if (!error.empty()) {
                browse_error_ = error;
                return;
            }
            stack_.push_back(std::move(l));
            focus_list_ = true;
        });
    }

    // ---- saves
    void SavesJob(const char* busy, std::function<std::pair<bool, std::string>()> f) {
        busy_ = true;
        busy_text_ = busy;
        Job([this, f = std::move(f)] {
            auto [ok, text] = f();
            std::lock_guard lock(lock_);
            busy_ = false;
            result_ok_ = ok;
            result_ = text;
            summary_at_ = {};
        });
    }

    std::pair<bool, std::string> CopyToConsole() {
        auto files = CollectSaves();
        if (files.empty()) return {false, T(kNoSavesToCopy)};
        auto zip = MakeZip(files);
        std::string name = "partidas_" + Stamp() + ".zip";
        fs::path dir = uwp::LocalState() / "copias";
        std::error_code ec;
        fs::create_directories(dir, ec);
        std::ofstream f(dir / name, std::ios::binary);
        f.write(reinterpret_cast<const char*>(zip.data()), std::streamsize(zip.size()));
        if (!f) return {false, Format(T(kNoWrite), name.c_str())};
        return {true, Format(T(kMadeConsole), name.c_str(), SizeText(zip.size()).c_str())};
    }

    std::pair<bool, std::string> CopyToUsb(ws::StorageFolder drive) {
        auto files = CollectSaves();
        if (files.empty()) return {false, T(kNoSavesToCopy)};
        auto zip = MakeZip(files);
        std::wstring name = uwp::Wide("partidas_" + Stamp() + ".zip");
        try {
            auto folder = drive.CreateFolderAsync(kUsbFolder, ws::CreationCollisionOption::OpenIfExists).get();
            auto file = folder.CreateFileAsync(name, ws::CreationCollisionOption::ReplaceExisting).get();
            ws::FileIO::WriteBytesAsync(file, winrt::array_view<const uint8_t>(zip)).get();
            return {true, Format(T(kMadeUsb), uwp::Utf8(std::wstring(file.Path())).c_str(), SizeText(zip.size()).c_str())};
        } catch (const winrt::hresult_error& e) {
            return {false, Format(T(kUsbFailed), uint32_t(e.code()))};
        }
    }

    std::pair<bool, std::string> RestoreFrom(const Backup& b) {
        std::vector<uint8_t> bytes;
        if (b.file) {
            try {
                auto buf = ws::FileIO::ReadBufferAsync(b.file).get();
                bytes.assign(buf.data(), buf.data() + buf.Length());
            } catch (...) {
            }
        } else {
            std::ifstream f(b.path, std::ios::binary);
            bytes.assign(std::istreambuf_iterator<char>(f), {});
        }
        if (bytes.empty()) return {false, Format(T(kNoReadFile), b.name.c_str())};
        std::vector<ZipFile> files;
        std::string error;
        if (!ReadZip(bytes, files, error)) return {false, error};
        // the saves of now kept first; with none there is nothing to keep
        std::string before;
        auto now = CollectSaves();
        if (!now.empty()) {
            before = "antes_de_restaurar_" + Stamp() + ".zip";
            auto zip = MakeZip(now);
            std::error_code ec;
            fs::create_directories(uwp::LocalState() / "copias", ec);
            std::ofstream f(uwp::LocalState() / "copias" / before, std::ios::binary);
            f.write(reinterpret_cast<const char*>(zip.data()), std::streamsize(zip.size()));
            if (!f) return {false, T(kNoSafety)};
        }
        std::error_code ec;
        fs::remove_all(HddDir() / "UDATA" / "4541007b", ec);
        fs::remove_all(HddDir() / "TDATA" / "4541007b", ec);
        for (const ZipFile& z : files) {
            fs::path to = HddDir() / fs::path(uwp::Wide(z.name));
            fs::create_directories(to.parent_path(), ec);
            std::ofstream f(to, std::ios::binary);
            f.write(reinterpret_cast<const char*>(z.data.data()), std::streamsize(z.data.size()));
            if (!f) return {false, Format(T(kNoWrite), z.name.c_str())};
        }
        return {true, Format(T(kRestored), b.name.c_str(), b.where.c_str(), before.empty() ? "-" : before.c_str())};
    }

    void FindBackups() {
        picker_ = Picker::Backups;
        picker_busy_ = true;
        backups_.clear();
        Job([this] {
            std::vector<Backup> found;
            std::error_code ec;
            for (auto& f : fs::directory_iterator(uwp::LocalState() / "copias", ec)) {
                if (!f.is_regular_file(ec) || !EndsWith(f.path().filename().wstring(), L".zip")) continue;
                Backup b;
                b.name = f.path().filename().string();
                b.where = T(kConsole);
                b.size = f.file_size(ec);
                b.date = ToTimeT(f.last_write_time(ec));
                b.path = f.path();
                found.push_back(b);
            }
            try {
                for (const auto& drive : ws::KnownFolders::RemovableDevices().GetFoldersAsync().get()) {
                    std::vector<ws::StorageFolder> folders{drive};
                    try {
                        folders.insert(folders.begin(), drive.GetFolderAsync(kUsbFolder).get());
                    } catch (...) {
                    }
                    for (const auto& folder : folders) {
                        for (const auto& file : folder.GetFilesAsync().get()) {
                            std::wstring name(file.Name());
                            if (!EndsWith(name, L".zip") || name.rfind(L"partidas", 0) != 0) continue;
                            Backup b;
                            b.name = uwp::Utf8(name);
                            b.where = winrt::to_string(drive.DisplayName());
                            auto props = file.GetBasicPropertiesAsync().get();
                            b.size = props.Size();
                            b.date = FromWinRt(props.DateModified());
                            b.file = file;
                            found.push_back(b);
                        }
                    }
                }
            } catch (...) {
            }
            std::sort(found.begin(), found.end(), [](const Backup& a, const Backup& b) { return a.date > b.date; });
            std::lock_guard lock(lock_);
            backups_ = std::move(found);
            picker_busy_ = false;
            focus_picker_ = 3;
        });
    }

    void FindDrives() {
        picker_ = Picker::Drives;
        picker_busy_ = true;
        drives_.clear();
        Job([this] {
            std::vector<std::pair<std::string, ws::StorageFolder>> found;
            try {
                for (const auto& drive : ws::KnownFolders::RemovableDevices().GetFoldersAsync().get())
                    found.push_back({winrt::to_string(drive.DisplayName()) + "   (" + uwp::Utf8(std::wstring(drive.Path())) + ")",
                                     drive});
            } catch (...) {
            }
            std::lock_guard lock(lock_);
            drives_ = std::move(found);
            picker_busy_ = false;
            focus_picker_ = 3;
        });
    }

    // ---- a frame
    void Frame(bool& play) {
        ImGuiIO& io = ImGui::GetIO();
        if (fonts_dirty_) {
            fonts_dirty_ = false;
            renderer_->Idle();
            renderer_->InvalidateFonts();
            io.Fonts->Clear();
            LoadFonts();
        }
        using clock = std::chrono::steady_clock;
        static clock::time_point last = clock::now();
        auto now = clock::now();
        io.DeltaTime = std::max(std::chrono::duration<float>(now - last).count(), 1.0f / 240);
        last = now;
        io.DisplaySize = ImVec2(float(renderer_->Width()), float(renderer_->Height()));
        // presses held from the app's start (the console's A that opened it) wait for release
        uwp::RawPad pad = uwp::ReadAnyPad();
        bool any = pad.buttons || std::fabs(pad.lx) > 0.3f || std::fabs(pad.ly) > 0.3f;
        if (!any) released_ = true;
        uwp::FeedPadAsKeys(io, !released_);

        std::lock_guard lock(lock_);
        if (!picked_.empty()) {
            fs::path p = std::move(picked_);
            picked_.clear();
            Choose(p, true);
        }
        renderer_->NewFrame();
        ImGui::NewFrame();
        Draw(play);
        ImGui::Render();
    }

    void Backdrop() {
        const ImGuiViewport* vp = ImGui::GetMainViewport();
        ImDrawList* d = ImGui::GetBackgroundDrawList();
        ImVec2 p0 = vp->Pos, p1(vp->Pos.x + vp->Size.x, vp->Pos.y + vp->Size.y);
        d->AddRectFilled(p0, p1, IM_COL32(8, 9, 5, 255));
        if (backdrop_ && backdrop_size_.y > 0 && vp->Size.y > 0) {
            // cropped to cover the screen
            float image = backdrop_size_.x / backdrop_size_.y, view = vp->Size.x / vp->Size.y;
            ImVec2 uv0(0, 0), uv1(1, 1);
            if (view > image) {
                float v = image / view;
                uv0.y = (1 - v) * 0.5f;
                uv1.y = 1 - uv0.y;
            } else {
                float u = view / image;
                uv0.x = (1 - u) * 0.5f;
                uv1.x = 1 - uv0.x;
            }
            d->AddImage(backdrop_, p0, p1, uv0, uv1);
            d->AddRectFilled(p0, p1, IM_COL32(0, 0, 0, 105));
        }
        float h = vp->Size.y;
        d->AddRectFilledMultiColor(p0, ImVec2(p1.x, p0.y + h * 0.30f), IM_COL32(0, 0, 0, 170), IM_COL32(0, 0, 0, 170),
                                   IM_COL32(0, 0, 0, 0), IM_COL32(0, 0, 0, 0));
        d->AddRectFilledMultiColor(ImVec2(p0.x, p1.y - h * 0.35f), p1, IM_COL32(0, 0, 0, 0), IM_COL32(0, 0, 0, 0),
                                   IM_COL32(0, 0, 0, 190), IM_COL32(0, 0, 0, 190));
    }

    // ---- the 360 launcher's helpers
    bool AccentButton(const char* label, ImVec2 size = ImVec2(0, 0)) {
        ImGui::PushStyleColor(ImGuiCol_Button, kAccent);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kAccentLight);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, kAccentDark);
        ImGui::PushStyleColor(ImGuiCol_Text, kTextOnAccent);
        bool pressed = ImGui::Button(label, size);
        ImGui::PopStyleColor(4);
        return pressed;
    }
    bool OptionButton(const char* label, bool chosen) { return chosen ? AccentButton(label) : ImGui::Button(label); }
    void Section(const char* text) {
        ImGui::PushFont(small_);
        ImGui::TextColored(kAccent, "%s", text);
        ImGui::PopFont();
    }
    void Note(const std::string& text) {
        ImGui::PushFont(small_);
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        ImGui::TextWrapped("%s", text.c_str());
        ImGui::PopStyleColor();
        ImGui::PopFont();
    }
    float S(float v) const { return std::round(v * scale_); }

    void Draw(bool& play) {
        Backdrop();
        const ImGuiViewport* vp = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(vp->Pos);
        ImGui::SetNextWindowSize(vp->Size);
        int colours = 0, vars = 0;
        auto colour = [&](ImGuiCol c, const ImVec4& v) {
            ImGui::PushStyleColor(c, v);
            colours++;
        };
        auto var2 = [&](ImGuiStyleVar s, ImVec2 v) {
            ImGui::PushStyleVar(s, v);
            vars++;
        };
        auto var1 = [&](ImGuiStyleVar s, float v) {
            ImGui::PushStyleVar(s, v);
            vars++;
        };
        colour(ImGuiCol_Text, ImVec4(0.95f, 0.95f, 0.92f, 1.0f));
        colour(ImGuiCol_TextDisabled, ImVec4(0.66f, 0.67f, 0.60f, 1.0f));
        colour(ImGuiCol_ChildBg, kPanel);
        colour(ImGuiCol_Border, ImVec4(0.78f, 0.83f, 0.30f, 0.22f));
        colour(ImGuiCol_Separator, ImVec4(0.78f, 0.83f, 0.30f, 0.28f));
        colour(ImGuiCol_Button, ImVec4(0.17f, 0.18f, 0.11f, 0.94f));
        colour(ImGuiCol_ButtonHovered, ImVec4(0.36f, 0.38f, 0.16f, 1.0f));
        colour(ImGuiCol_ButtonActive, ImVec4(0.50f, 0.53f, 0.20f, 1.0f));
        colour(ImGuiCol_Header, ImVec4(0.30f, 0.32f, 0.13f, 0.85f));
        colour(ImGuiCol_HeaderHovered, ImVec4(0.38f, 0.40f, 0.16f, 0.90f));
        colour(ImGuiCol_HeaderActive, ImVec4(0.50f, 0.53f, 0.20f, 1.0f));
        colour(ImGuiCol_FrameBg, ImVec4(0.22f, 0.23f, 0.15f, 1.0f));  // lighter than the panels: the check box shows
        colour(ImGuiCol_FrameBgHovered, ImVec4(0.30f, 0.32f, 0.17f, 1.0f));
        colour(ImGuiCol_FrameBgActive, ImVec4(0.38f, 0.40f, 0.19f, 1.0f));
        colour(ImGuiCol_CheckMark, kAccent);
        colour(ImGuiCol_PopupBg, ImVec4(0.06f, 0.065f, 0.04f, 0.98f));
        colour(ImGuiCol_NavHighlight, kAccentLight);
        colour(ImGuiCol_ScrollbarBg, ImVec4(0, 0, 0, 0.25f));
        colour(ImGuiCol_ScrollbarGrab, ImVec4(0.36f, 0.38f, 0.17f, 0.85f));
        colour(ImGuiCol_ScrollbarGrabHovered, ImVec4(0.48f, 0.51f, 0.21f, 1.0f));
        colour(ImGuiCol_ScrollbarGrabActive, kAccentDark);
        // whole pixels: at a fractional scale a combo's list showed a scroll bar
        var2(ImGuiStyleVar_FramePadding, ImVec2(S(14), S(9)));
        var2(ImGuiStyleVar_ItemSpacing, ImVec2(S(12), S(10)));
        var2(ImGuiStyleVar_WindowPadding, ImVec2(S(48), S(32)));
        var1(ImGuiStyleVar_FrameRounding, S(6));
        var1(ImGuiStyleVar_ChildRounding, S(10));
        var1(ImGuiStyleVar_PopupRounding, S(6));
        var1(ImGuiStyleVar_GrabRounding, S(4));
        var1(ImGuiStyleVar_ScrollbarSize, S(18));
        var1(ImGuiStyleVar_ScrollbarRounding, S(6));
        var1(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::PushFont(font_);
        ImGui::Begin("##launcher", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                         ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoBackground);
        if (first_frame_) ImGui::SetWindowFocus();
        // the panels inside, with less padding than the window
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(S(26), S(20)));

        DrawHeader();
        DrawGamePanel(play);
        ImGui::Dummy(ImVec2(0, S(2)));
        DrawTabs();

        ImGui::PushFont(small_);
        float wrap = ImGui::GetContentRegionAvail().x;
        float foot = std::max(ImGui::GetTextLineHeightWithSpacing() * 1.4f,
                              ImGui::CalcTextSize(T(kFooter), nullptr, false, wrap).y + ImGui::GetStyle().ItemSpacing.y * 2);
        ImGui::PopFont();
        ImGui::BeginChild("##content", ImVec2(0, -foot), ImGuiChildFlags_Border | ImGuiChildFlags_AlwaysUseWindowPadding);
        if (tab_ == 0) DrawBrowser(play);
        else if (tab_ == 1) DrawGraphics();
        else DrawSaves();
        ImGui::EndChild();
        Note(T(kFooter));

        ImGui::PopStyleVar();
        ImGui::End();
        ImGui::PopFont();
        ImGui::PopStyleVar(vars);
        ImGui::PopStyleColor(colours);
        first_frame_ = false;
    }

    void DrawHeader() {
        float top = ImGui::GetCursorPosY();
        float icon = S(112);
        if (icon_) {
            ImGui::Image(icon_, ImVec2(icon, icon));
            ImGui::SameLine(0, S(26));
        }
        ImGui::SetCursorPosY(top + S(10));
        ImGui::BeginGroup();
        ImGui::PushFont(title_);
        ImGui::TextUnformatted(T(kTitle));
        ImGui::PopFont();
        ImGui::PushFont(small_);
        ImGui::TextDisabled(T(kSubtitle), version_.c_str());
        ImGui::PopFont();
        ImGui::EndGroup();

        // the language, at the right
        const char* names[kLangCount + 1] = {T(kLangAuto)};
        int current = 0;
        for (int i = 0; i < kLangCount; i++) {
            names[i + 1] = kLangNames[i];
            if (g_lang_setting == kLangCodes[i]) current = i + 1;
        }
        float width = 0;
        for (const char* n : names) width = std::max(width, ImGui::CalcTextSize(n).x);
        width += ImGui::GetStyle().FramePadding.x * 2 + ImGui::GetFrameHeight();
        ImGui::PushFont(small_);
        float label = ImGui::CalcTextSize(T(kLanguage)).x;
        ImGui::PopFont();
        float right = ImGui::GetWindowContentRegionMax().x;
        ImGui::SetCursorPos(ImVec2(right - width - label - S(12), top + S(8) + S(9)));
        ImGui::PushFont(small_);
        ImGui::TextDisabled("%s", T(kLanguage));
        ImGui::PopFont();
        ImGui::SetCursorPos(ImVec2(right - width, top + S(8)));
        ImGui::SetNextItemWidth(width);
        if (ImGui::BeginCombo("##language", names[current], ImGuiComboFlags_HeightLarge)) {
            for (int i = 0; i <= kLangCount; i++)
                if (ImGui::Selectable(names[i], i == current) && i != current) {
                    g_lang_setting = i ? kLangCodes[i - 1] : "";
                    g_cjk_font_missing = false;
                    ApplyLanguage();
                    SaveChoice();
                    fonts_dirty_ = true;
                }
            ImGui::EndCombo();
        }
        ImGui::SetCursorPosY(std::max(ImGui::GetCursorPosY(), top + icon + S(16)));
    }

    bool CanPlay() const { return !choice_.game.empty() && (check_ == Check::Good || check_ == Check::Other); }

    void DrawGamePanel(bool& play) {
        // flattened, as the 360's: from PLAY (where the focus starts) up goes to the language and down to the tabs
        ImGui::BeginChild("##game", ImVec2(0, 0),
                          ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding |
                              ImGuiChildFlags_NavFlattened);
        Section(T(kGame));
        if (choice_.game.empty()) {
            ImGui::TextDisabled("%s", T(kNoGame));
        } else {
            ImGui::TextUnformatted(uwp::Utf8(choice_.game.wstring()).c_str());
        }
        switch (check_) {
            case Check::None: break;
            case Check::Checking: ImGui::TextColored(kWarn, "%s", T(kChecking)); break;
            case Check::Good:
                if (choice_.is_image) ImGui::TextColored(kGood, T(kInfoImage), SizeText(game_size_).c_str());
                else ImGui::TextColored(kGood, "%s", T(kInfoFolder));
                break;
            case Check::Other:
                if (choice_.is_image) ImGui::TextColored(kWarn, T(kInfoImageOther), SizeText(game_size_).c_str());
                else ImGui::TextColored(kWarn, "%s", T(kInfoFolderOther));
                break;
            case Check::Bad: ImGui::TextColored(kBad, "%s", choice_.is_image ? T(kInfoNotImage) : T(kInfoNoXbe)); break;
            case Check::NoAccess: ImGui::TextColored(kBad, "%s", T(kInfoNotFound)); break;
        }
        ImGui::Dummy(ImVec2(0, S(4)));
        ImGui::PushFont(play_);
        ImGui::BeginDisabled(!CanPlay());
        std::string label = std::string("   ") + T(kPlay) + "   ";
        if (AccentButton(label.c_str())) play = true;
        if (play_focus_ && CanPlay()) {
            ImGui::SetKeyboardFocusHere(-1);
            play_focus_ = false;
        }
        float play_h = ImGui::GetItemRectSize().y;
        ImGui::EndDisabled();
        ImGui::PopFont();
        float drop = (play_h - ImGui::GetFrameHeight()) / 2;
        ImGui::SameLine();
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + drop);
        if (ImGui::Button(T(kBrowse))) Browse();
        ImGui::SameLine();
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + drop);
        if (ImGui::Checkbox(T(kDirect), &direct_)) {
            count_cancelled_ = true;
            SaveChoice();
        }
        // the count before the remembered game starts
        if (count_from_ && !count_cancelled_) {
            double gone = std::chrono::duration<double>(std::chrono::steady_clock::now() - *count_from_).count();
            // as the 360's: any key that reaches ImGui (the controller's D-pad, stick, A, B, LB, RB), a click or
            // the mouse moving; X, Y, the triggers and Menu do not
            ImGuiIO& io = ImGui::GetIO();
            bool key = ImGui::IsAnyMouseDown() || io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f;
            for (int k = ImGuiKey_NamedKey_BEGIN; k < ImGuiKey_NamedKey_END && !key; k++)
                key = ImGui::IsKeyPressed(ImGuiKey(k), false);
            if (key && gone > 0.3) {
                count_cancelled_ = true;
            } else if (gone >= 3.0 && CanPlay()) {
                play = true;
            } else {
                ImGui::TextColored(kWarn, T(kStartingIn), int(std::lround(std::max(0.0, 3.0 - gone) + 0.49)));
            }
        }
        ImGui::EndChild();
    }

    void DrawTabs() {
        bool popup = ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
        if (!popup && ImGui::IsKeyPressed(ImGuiKey_PageUp, false)) tab_ = std::max(0, tab_ - 1);
        if (!popup && ImGui::IsKeyPressed(ImGuiKey_PageDown, false)) tab_ = std::min(2, tab_ + 1);
        const Text names[] = {kTabGame, kTabGraphics, kTabSaves};
        for (int i = 0; i < 3; i++) {
            if (i) ImGui::SameLine();
            if (OptionButton(T(names[i]), tab_ == i)) tab_ = i;
        }
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("  LB / RB");
    }

    // ---- Choose game
    void DrawBrowser(bool& play) {
        (void)play;
        bool popup = ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
        bool back = !popup && ImGui::IsKeyPressed(ImGuiKey_Escape, false);
        bool at_root = stack_.empty();
        if (!at_root && back && !listing_) {
            stack_.pop_back();
            browse_error_.clear();
            at_root = stack_.empty();
        }
        ImGui::BeginDisabled(at_root || listing_);
        if (ImGui::Button(at_root ? T(kDrives) : T(kUp))) {
            stack_.pop_back();
            browse_error_.clear();
            at_root = stack_.empty();
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(at_root ? T(kChooseDrive) : stack_.back().title.c_str());
        if (!at_root && stack_.back().has_game) {
            ImGui::SameLine();
            if (ImGui::Button(T(kUseFolder))) {
                Choose(fs::path(std::wstring(stack_.back().folder.Path())), false);
                count_cancelled_ = true;
            }
        }
        if (!browse_error_.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.75f, 0.3f, 1.0f));
            ImGui::TextWrapped("%s", browse_error_.c_str());
            ImGui::PopStyleColor();
        }
        ImGui::BeginChild("##list", ImVec2(0, -1), ImGuiChildFlags_Border);
        const Level& l = at_root ? root_ : stack_.back();
        if (listing_) ImGui::TextDisabled("%s", T(kReading));
        else if (l.items.empty()) ImGui::TextDisabled("%s", T(kEmpty));
        float row = ImGui::GetTextLineHeight() * 1.4f;
        std::optional<Item> enter;
        for (size_t i = 0; i < l.items.size() && !listing_; i++) {
            const Item& it = l.items[i];
            ImGui::PushID(int(i));
            bool chosen = it.kind == Item::Iso && fs::path(it.path) == choice_.game;
            if (ImGui::Selectable(it.label.c_str(), chosen, ImGuiSelectableFlags_AllowDoubleClick, ImVec2(0, row))) {
                if (it.kind == Item::Iso) {
                    fs::path p(it.path);
                    uwp::RememberStorageFile(p, winrt::get_abi(it.file));
                    Choose(p, true);
                } else {
                    enter = it;
                }
            }
            if (focus_list_ && i == 0) {
                ImGui::SetItemDefaultFocus();
                ImGui::SetKeyboardFocusHere(-1);
                focus_list_ = false;
            }
            ImGui::PopID();
        }
        ImGui::EndChild();
        if (enter) Enter(*enter);
    }

    // ---- Graphics
    template <typename V>
    void Row(const char* label, const char* help, V& value, const std::vector<std::pair<V, std::string>>& options,
             bool save_app) {
        float column = std::max(S(430), label_width_ + S(32));
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(label);
        ImGui::SameLine(column);
        ImGui::SetNextItemWidth(S(480));
        std::string preview = "-";
        for (auto& o : options)
            if (o.first == value) preview = o.second;
        ImGui::PushID(label);
        if (ImGui::BeginCombo("##v", preview.c_str(), ImGuiComboFlags_HeightLarge)) {
            for (auto& o : options) {
                bool on = o.first == value;
                if (ImGui::Selectable(o.second.c_str(), on)) {
                    value = o.first;
                    app::Save();
                }
                if (on) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        ImGui::PopID();
        (void)save_app;
        if (help && *help) {
            ImGui::SetCursorPosX(column);
            ImGui::PushTextWrapPos(ImGui::GetContentRegionMax().x);
            Note(help);
            ImGui::PopTextWrapPos();
        }
        ImGui::Dummy(ImVec2(0, S(4)));
    }

    void DrawGraphics() {
        app::Settings& s = app::Get();
        game::Options& o = game::Opt();
        const char* labels[] = {T(kResolution), T(kUpscale), T(kFsrSharpness), T(kFpsCap), T(kVsync),
                                T(kAniso), T(kFpsCounter), T(kCpuGpu), T(kPosition)};
        label_width_ = 0;
        for (const char* l : labels) label_width_ = std::max(label_width_, ImGui::CalcTextSize(l).x);

        uint32_t sw, sh;
        uwp::ScreenPixels(sw, sh);
        uint64_t res = uint64_t(s.width) << 32 | s.height;
        std::vector<std::pair<uint64_t, std::string>> resolutions{{0, Format(T(kAuto), sw, sh)}};
        bool listed = res == 0;
        for (const uwp::Resolution& r : uwp::kResolutions) {
            uint64_t key = uint64_t(r.w) << 32 | r.h;
            listed |= key == res;
            resolutions.push_back({key, Format("%ux%u   (%s)", r.w, r.h, r.note)});
        }
        if (!listed) resolutions.push_back({res, Format("%ux%u", s.width, s.height)});
        uint64_t before = res;
        Row(T(kResolution), T(kResolutionHelp), res, resolutions, true);
        if (res != before) {
            s.width = uint32_t(res >> 32);
            s.height = uint32_t(res);
            app::Save();
        }
        Row<uint32_t>(T(kUpscale), T(kUpscaleHelp), s.upscale,
                      {{0, T(kBilinear)}, {1, "AMD FSR 1.0"}, {2, T(kSharpenOnly)}}, true);
        if (s.upscale) {
            float sharp = uwp::kSharpness[uwp::SharpnessIndex(s.fsr_sharpness)].stops;
            float before_sharp = sharp;
            Row<float>(T(kFsrSharpness), T(kFsrSharpnessHelp), sharp,
                       {{uwp::kSharpness[0].stops, T(kSharpMax)}, {uwp::kSharpness[1].stops, T(kSharpHigh)},
                        {uwp::kSharpness[2].stops, T(kSharpMedium)}, {uwp::kSharpness[3].stops, T(kSharpLow)}},
                       true);
            if (sharp != before_sharp) {
                s.fsr_sharpness = sharp;
                app::Save();
            }
        }
        Row<uint32_t>(T(kFpsCap), T(kFpsCapHelp), s.fps_cap,
                      {{30, "30"}, {60, "60"}, {90, "90"}, {120, "120"}, {0, T(kUnlimited)}}, true);
        Row<bool>(T(kVsync), T(kVsyncHelp), s.vsync, {{true, T(kYes)}, {false, T(kNo)}}, true);
        Row<uint32_t>(T(kAniso), T(kAnisoHelp), s.aniso,
                      {{0, T(kAsGame)}, {2, "2x"}, {4, "4x"}, {8, "8x"}, {16, "16x"}}, true);
        Row<bool>(T(kFpsCounter), T(kFpsCounterHelp), o.fps_counter, {{false, T(kNo)}, {true, T(kYes)}}, false);
        Row<bool>(T(kCpuGpu), T(kCpuGpuHelp), o.fps_usage, {{true, T(kYes)}, {false, T(kNo)}}, false);
        Row<uint32_t>(T(kPosition), "", o.fps_position,
                      {{1, T(kPosTopLeft)}, {0, T(kPosTop)}, {2, T(kPosTopRight)}, {3, T(kPosBottomLeft)},
                       {4, T(kPosBottom)}, {5, T(kPosBottomRight)}},
                      false);
        ImGui::Separator();
        Note(T(kMore));
    }

    // ---- Saves
    void DrawSaves() {
        auto now = std::chrono::steady_clock::now();
        if (summary_at_ == std::chrono::steady_clock::time_point{} || now - summary_at_ > std::chrono::seconds(3)) {
            summary_ = Summarize();
            summary_at_ = now;
        }
        Section(T(kSecSaves));
        if (!summary_.profiles) {
            ImGui::TextDisabled("%s", T(kNoSaves));
        } else {
            std::string count = Format(ProfilesText(summary_.profiles), summary_.profiles);
            ImGui::Text(T(kSavesSummary), count.c_str(), SizeText(summary_.bytes).c_str(), DateText(summary_.last).c_str());
        }
        Note(Format(T(kSavesWhere), "LocalState\\hdd"));

        ImGui::Dummy(ImVec2(0, S(10)));
        Section(T(kSecBackups));
        ImGui::BeginDisabled(busy_);
        if (ImGui::Button(T(kCopyUsb))) FindDrives();
        ImGui::SameLine();
        if (ImGui::Button(T(kCopyConsole))) {
            picker_ = Picker::None;
            SavesJob(T(kWorking), [this] { return CopyToConsole(); });
        }
        ImGui::SameLine();
        if (ImGui::Button(T(kRestore))) FindBackups();
        ImGui::EndDisabled();
        Note(T(kBackupsNote));

        if (picker_ != Picker::None) DrawPicker();

        ImGui::PushTextWrapPos(0);
        if (busy_) ImGui::TextColored(kWarn, "%s", busy_text_.c_str());
        else if (!result_.empty()) ImGui::TextColored(result_ok_ ? kGood : kBad, "%s", result_.c_str());
        ImGui::PopTextWrapPos();
    }

    void DrawPicker() {
        bool popup = ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
        if (!popup && ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            if (confirm_) confirm_.reset();
            else picker_ = Picker::None;
            return;
        }
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0.35f));
        ImGui::BeginChild("##pick", ImVec2(0, 0),
                          ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding);
        float row = ImGui::GetTextLineHeight() * 1.5f;
        bool focus = focus_picker_ > 0;
        if (focus_picker_ > 0) focus_picker_--;
        if (confirm_) {
            ImGui::TextUnformatted(T(kRestoreAsk));
            ImGui::TextColored(kAccent, "%s", confirm_->name.c_str());
            Note(Format(T(kRestoreDetail), confirm_->where.c_str(), SizeText(confirm_->size).c_str(),
                        DateText(confirm_->date).c_str()));
            if (AccentButton(T(kYesRestore))) {
                Backup b = *confirm_;
                confirm_.reset();
                picker_ = Picker::None;
                SavesJob(T(kWorking), [this, b] { return RestoreFrom(b); });
            }
            if (focus) ImGui::SetKeyboardFocusHere(-1);
            ImGui::SameLine();
            if (ImGui::Button(T(kCancel))) confirm_.reset();
        } else if (picker_ == Picker::Backups) {
            ImGui::TextUnformatted(T(kPickBackup));
            if (picker_busy_) ImGui::TextDisabled("%s", T(kLookingBackups));
            else if (backups_.empty()) ImGui::TextDisabled("%s", T(kNoBackups));
            for (size_t i = 0; i < backups_.size() && !picker_busy_; i++) {
                const Backup& b = backups_[i];
                std::string label = Format("%s   (%s, %s, %s)", b.name.c_str(), b.where.c_str(), SizeText(b.size).c_str(),
                                           DateText(b.date).c_str());
                ImGui::PushID(int(i));
                if (ImGui::Selectable(label.c_str(), false, 0, ImVec2(0, row))) {
                    confirm_ = b;
                    focus_picker_ = 3;
                }
                if (focus && i == 0) ImGui::SetKeyboardFocusHere(-1);
                ImGui::PopID();
            }
            if (!picker_busy_ && ImGui::Button(T(kCancel))) picker_ = Picker::None;
            if (focus && !picker_busy_ && backups_.empty()) ImGui::SetKeyboardFocusHere(-1);
        } else if (picker_ == Picker::Drives) {
            ImGui::TextUnformatted(T(kPickDest));
            if (picker_busy_) ImGui::TextDisabled("%s", T(kLookingUsb));
            else if (drives_.empty()) ImGui::TextDisabled("%s", T(kNoUsb));
            for (size_t i = 0; i < drives_.size() && !picker_busy_; i++) {
                ImGui::PushID(int(i));
                if (ImGui::Selectable(drives_[i].first.c_str(), false, 0, ImVec2(0, row))) {
                    ws::StorageFolder drive = drives_[i].second;
                    picker_ = Picker::None;
                    SavesJob(T(kWorking), [this, drive] { return CopyToUsb(drive); });
                }
                if (focus && i == 0) ImGui::SetKeyboardFocusHere(-1);
                ImGui::PopID();
            }
            if (!picker_busy_ && ImGui::Button(T(kCancel))) picker_ = Picker::None;
            if (focus && !picker_busy_ && drives_.empty()) ImGui::SetKeyboardFocusHere(-1);
        }
        ImGui::EndChild();
        ImGui::PopStyleColor();
    }

    // ---- launcher.toml: the game, the count, the language
    fs::path ChoiceFile() const { return uwp::LocalState() / "launcher.toml"; }

    void LoadChoice() {
        try {
            toml::table t = toml::parse_file(ChoiceFile().string());
            choice_.game = fs::path(uwp::Wide(t["game"].value_or(std::string())));
            choice_.is_image = t["image"].value_or(false);
            direct_ = t["direct"].value_or(true);
            g_lang_setting = t["language"].value_or(std::string());
        } catch (...) {
        }
    }

    void SaveChoice() {
        toml::table t{{"game", uwp::Utf8(choice_.game.wstring())},
                      {"image", choice_.is_image},
                      {"direct", direct_},
                      {"language", g_lang_setting}};
        std::ofstream f(ChoiceFile());
        f << t << "\n";
    }

    uwp::LaunchChoice& choice_;
    std::unique_ptr<Renderer> renderer_ = MakeRenderer();
    std::map<std::wstring, std::unique_ptr<std::vector<uint8_t>>> font_files_;  // read once, every size
    bool fonts_dirty_ = false;  // the language changed: the atlas is made again before the next frame
    ImFont* font_ = nullptr;
    ImFont* small_ = nullptr;
    ImFont* title_ = nullptr;
    ImFont* play_ = nullptr;
    ImTextureID backdrop_ = ImTextureID(0), icon_ = ImTextureID(0);
    ImVec2 backdrop_size_, icon_size_;
    std::string version_;
    float scale_ = 1;
    float label_width_ = 0;
    int tab_ = 0;
    bool first_frame_ = true, play_focus_ = true, released_ = false;
    std::chrono::steady_clock::time_point opened_;

    // under lock_ (the frame holds it; jobs take it to hand results over)
    std::mutex lock_;
    std::vector<std::thread> jobs_;
    Check check_ = Check::None;
    uint64_t game_size_ = 0;
    fs::path picked_;
    bool boot_done_ = false, auto_picked_ = false, direct_ = true, count_cancelled_ = false;
    std::optional<std::chrono::steady_clock::time_point> count_from_;
    Level root_;
    std::vector<Level> stack_;
    bool listing_ = false, focus_list_ = false;
    std::string browse_error_;
    enum class Picker { None, Backups, Drives } picker_ = Picker::None;
    bool picker_busy_ = false;
    int focus_picker_ = 0;
    std::vector<Backup> backups_;
    std::vector<std::pair<std::string, ws::StorageFolder>> drives_;
    std::optional<Backup> confirm_;
    bool busy_ = false, result_ok_ = false;
    std::string busy_text_, result_;
    SavesSummary summary_;
    std::chrono::steady_clock::time_point summary_at_{};
};

}  // namespace

namespace uwp {

int Language() { return g_lang.load(); }

bool RunLauncher(LaunchChoice& choice) {
    Launcher l(choice);
    return l.Run();
}

}  // namespace uwp

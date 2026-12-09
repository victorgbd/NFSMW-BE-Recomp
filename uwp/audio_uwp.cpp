// The mixer's output through XAudio2: the game's 5.1 mix (src/sound) as it is when the console's audio is set to
// surround, else folded to the front pair. Replay audio, My Music and a cinematic video's sound are added as on Android
// (upstream's native/audio.cpp).
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmreg.h>
#include <xaudio2.h>

#include <atomic>
#include <thread>
#include <vector>

#include "audio/output.h"
#include "common/music.h"
#include "common/replay_audio.h"
#include "common/video.h"
#include "core/log.h"

namespace audio {

namespace {

constexpr float kCentreFold = 0.707f;
constexpr uint32_t kBlock = kRate / 100;  // 10 ms a buffer

std::atomic<uint32_t> g_mode{kOutputAuto};
std::atomic<bool> g_paused{false};
std::atomic<bool> g_device_surround{false};
std::atomic<bool> g_open{false};

bool Surround() {
    uint32_t m = g_mode;
    return m == kOutputSurround || (m == kOutputAuto && g_device_surround);
}

// L = FL + kCentreFold C + BL and R = FR + kCentreFold C + BR without the sub; mono hears the average of the two
void Fold(const float* in, uint32_t frames, bool mono, float* out) {
    for (uint32_t i = 0; i < frames; i++) {
        const float* f = in + size_t(i) * kChannels;
        float c = f[Centre] * kCentreFold;
        float l = f[FrontLeft] + c + f[BackLeft];
        float r = f[FrontRight] + c + f[BackRight];
        if (mono) l = r = (l + r) * 0.5f;
        out[i * 2] = l;
        out[i * 2 + 1] = r;
    }
}

}  // namespace

bool IsSurround() { return Surround(); }
bool IsMono() { return g_mode == kOutputMono; }
void SetOutputMode(uint32_t mode) { g_mode = mode; }
void SetPaused(bool paused) { g_paused = paused; }

void StartOutput(std::function<void(float*, uint32_t)> render) {
    std::thread([render] {
        SetThreadDescription(GetCurrentThread(), L"audio");
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        IXAudio2* xa = nullptr;
        IXAudio2MasteringVoice* master = nullptr;
        IXAudio2SourceVoice* voice = nullptr;
        if (FAILED(XAudio2Create(&xa, 0, XAUDIO2_DEFAULT_PROCESSOR)) || FAILED(xa->CreateMasteringVoice(&master))) {
            LOGE("audio: XAudio2 unavailable, no sound");
            g_open = true;
            g_open.notify_all();
            return;
        }
        XAUDIO2_VOICE_DETAILS md{};
        master->GetVoiceDetails(&md);
        DWORD mask = 0;
        master->GetChannelMask(&mask);
        g_device_surround = md.InputChannels >= 6;
        LOGR("Audio: XAudio2, %u channels (mask %lX) at %u Hz", md.InputChannels, mask, md.InputSampleRate);
        // the source is always 5.1; XAudio2 downmixes to what the device has when the mix is stereo
        WAVEFORMATEXTENSIBLE wf{};
        wf.Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
        wf.Format.nChannels = kChannels;
        wf.Format.nSamplesPerSec = kRate;
        wf.Format.wBitsPerSample = 32;
        wf.Format.nBlockAlign = kChannels * 4;
        wf.Format.nAvgBytesPerSec = kRate * wf.Format.nBlockAlign;
        wf.Format.cbSize = sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX);
        wf.Samples.wValidBitsPerSample = 32;
        // front pair, centre, sub, back pair; KSDATAFORMAT_SUBTYPE_IEEE_FLOAT by value (ksmedia.h's needs its GUIDs)
        wf.dwChannelMask = 0x1 | 0x2 | 0x4 | 0x8 | 0x10 | 0x20;
        wf.SubFormat = GUID{0x00000003, 0x0000, 0x0010, {0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71}};
        if (FAILED(xa->CreateSourceVoice(&voice, &wf.Format))) {
            LOGE("audio: no source voice, no sound");
            g_open = true;
            g_open.notify_all();
            return;
        }
        voice->Start();
        g_open = true;
        g_open.notify_all();

        constexpr uint32_t kMinQueued = 3, kMaxQueued = 10, kSlots = kMaxQueued + 1;
        std::vector<float> bufs(size_t(kSlots) * kBlock * kChannels);
        std::vector<float> mix(size_t(kBlock) * kChannels), stereo(size_t(kBlock) * 2);
        uint32_t depth = kMinQueued;
        bool was_paused = false;
        for (uint32_t n = 0;;) {
            if (g_paused != was_paused) {
                was_paused = g_paused;
                if (was_paused) voice->Stop();
                else voice->Start();
            }
            if (was_paused) {
                Sleep(10);
                continue;
            }
            XAUDIO2_VOICE_STATE st;
            voice->GetState(&st, XAUDIO2_VOICE_NOSAMPLESPLAYED);
            // a starved voice crackles: queue one buffer more each time, up to kMaxQueued
            if (n && !st.BuffersQueued && depth < kMaxQueued) {
                depth++;
                LOGI("audio: output starved, queueing %u ms", depth * 10);
            }
            if (st.BuffersQueued >= depth) {
                Sleep(2);
                continue;
            }
            render(mix.data(), kBlock);
            game::ReplayAudio(mix.data(), kBlock);
            music::Mix(mix.data(), kBlock);
            Fold(mix.data(), kBlock, g_mode == kOutputMono, stereo.data());
            video::Audio(stereo.data(), kBlock, kRate);
            float* b = &bufs[size_t(n % kSlots) * kBlock * kChannels];
            if (Surround()) {
                std::copy(mix.begin(), mix.end(), b);
            } else {
                // the folded pair on the front speakers alone
                for (uint32_t i = 0; i < kBlock; i++) {
                    float* f = b + size_t(i) * kChannels;
                    f[FrontLeft] = stereo[i * 2];
                    f[FrontRight] = stereo[i * 2 + 1];
                    f[Centre] = f[Sub] = f[BackLeft] = f[BackRight] = 0;
                }
            }
            XAUDIO2_BUFFER xb{};
            xb.AudioBytes = kBlock * kChannels * 4;
            xb.pAudioData = reinterpret_cast<const BYTE*>(b);
            voice->SubmitSourceBuffer(&xb);
            n++;
        }
    }).detach();
    g_open.wait(false);
}

}  // namespace audio

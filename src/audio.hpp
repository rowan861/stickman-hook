#pragma once

#include <SDL3/SDL.h>
#include <cstdint>
#include <mutex>
#include <vector>

namespace sh {

struct SynthVoice {
    enum class Kind {
        Chirp,
        Whoosh,
        Boing,
        Tone,
        Click
    };
    Kind kind = Kind::Tone;
    float time = 0.0f;
    float delay = 0.0f;
    float duration = 0.1f;
    float freqStart = 440.0f;
    float freqEnd = 440.0f;
    float gain = 0.2f;
    float pan = 0.0f;
    float phase = 0.0f;
    float filterState = 0.0f;
};

class AudioEngine {
public:
    AudioEngine() = default;
    ~AudioEngine();

    bool init(bool mutedInitial = false);
    void shutdown();

    void setMuted(bool m) { muted_ = m; }
    bool isMuted() const { return muted_; }

    void playHookAttach();
    void playHookRelease(float speed);
    void playBounce(float intensity = 1.0f);
    void playLevelWin();
    void playFail();
    void playUiClick();

private:
    static void SDLCALL audioCallback(void* userdata, SDL_AudioStream* stream, int additionalAmount, int totalAmount);
    void generateSamples(float* outStereo, int numFrames);
    void pushVoice(const SynthVoice& v);

    SDL_AudioStream* stream_ = nullptr;
    std::mutex mutex_;
    std::vector<SynthVoice> voices_;
    bool muted_ = false;
    bool initialized_ = false;
    uint32_t rngState_ = 0x12345678u;
};

} // namespace sh

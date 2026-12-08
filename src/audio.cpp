#include "audio.hpp"
#include <algorithm>
#include <cmath>

namespace sh {

namespace {
constexpr int SAMPLE_RATE = 44100;
constexpr float TWO_PI = 6.28318530718f;
}

AudioEngine::~AudioEngine() {
    shutdown();
}

bool AudioEngine::init(bool mutedInitial) {
    muted_ = mutedInitial;
    if (!SDL_WasInit(SDL_INIT_AUDIO)) {
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
            return false;
        }
    }

    SDL_AudioSpec spec{};
    spec.format = SDL_AUDIO_F32;
    spec.channels = 2;
    spec.freq = SAMPLE_RATE;

    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, &AudioEngine::audioCallback, this);
    if (!stream_) {
        return false;
    }

    if (!SDL_ResumeAudioStreamDevice(stream_)) {
        SDL_DestroyAudioStream(stream_);
        stream_ = nullptr;
        return false;
    }

    initialized_ = true;
    return true;
}

void AudioEngine::shutdown() {
    if (stream_) {
        SDL_DestroyAudioStream(stream_);
        stream_ = nullptr;
    }
    initialized_ = false;
}

void AudioEngine::pushVoice(const SynthVoice& v) {
    if (!initialized_ || muted_) return;
    std::lock_guard<std::mutex> lock(mutex_);
    if (voices_.size() < 48) {
        voices_.push_back(v);
    }
}

void AudioEngine::playHookAttach() {
    SynthVoice chirp;
    chirp.kind = SynthVoice::Kind::Chirp;
    chirp.duration = 0.080f;
    chirp.freqStart = 340.0f;
    chirp.freqEnd = 960.0f;
    chirp.gain = 0.22f;
    pushVoice(chirp);

    SynthVoice click;
    click.kind = SynthVoice::Kind::Click;
    click.duration = 0.025f;
    click.freqStart = 1200.0f;
    click.freqEnd = 520.0f;
    click.gain = 0.16f;
    pushVoice(click);
}

void AudioEngine::playHookRelease(float speed) {
    float norm = std::clamp((speed - 250.0f) / 900.0f, 0.2f, 1.0f);
    SynthVoice whoosh;
    whoosh.kind = SynthVoice::Kind::Whoosh;
    whoosh.duration = 0.135f;
    whoosh.freqStart = 1400.0f * norm + 500.0f;
    whoosh.freqEnd = 420.0f;
    whoosh.gain = 0.18f * norm + 0.05f;
    pushVoice(whoosh);
}

void AudioEngine::playBounce(float intensity) {
    float boost = std::clamp(intensity, 0.6f, 1.4f);
    SynthVoice boing;
    boing.kind = SynthVoice::Kind::Boing;
    boing.duration = 0.20f;
    boing.freqStart = 175.0f;
    boing.freqEnd = 520.0f * boost;
    boing.gain = 0.28f;
    pushVoice(boing);
}

void AudioEngine::playLevelWin() {
    static constexpr float notes[] = {523.25f, 659.25f, 783.99f, 987.77f, 1046.50f};
    for (int i = 0; i < 5; ++i) {
        SynthVoice v;
        v.kind = SynthVoice::Kind::Tone;
        v.delay = i * 0.065f;
        v.duration = (i == 4) ? 0.36f : 0.18f;
        v.freqStart = notes[i];
        v.freqEnd = notes[i];
        v.gain = (i == 4) ? 0.22f : 0.16f;
        v.pan = (i - 2) * 0.15f;
        pushVoice(v);
    }
}

void AudioEngine::playFail() {
    SynthVoice v;
    v.kind = SynthVoice::Kind::Chirp;
    v.duration = 0.24f;
    v.freqStart = 330.0f;
    v.freqEnd = 105.0f;
    v.gain = 0.22f;
    pushVoice(v);
}

void AudioEngine::playUiClick() {
    SynthVoice click;
    click.kind = SynthVoice::Kind::Click;
    click.duration = 0.028f;
    click.freqStart = 780.0f;
    click.freqEnd = 460.0f;
    click.gain = 0.13f;
    pushVoice(click);
}

void SDLCALL AudioEngine::audioCallback(void* userdata, SDL_AudioStream* stream, int additionalAmount, int /*totalAmount*/) {
    if (additionalAmount <= 0) return;
    auto* self = static_cast<AudioEngine*>(userdata);
    const int bytesPerFrame = static_cast<int>(sizeof(float) * 2);
    int framesNeeded = additionalAmount / bytesPerFrame;
    if (framesNeeded <= 0) return;

    std::vector<float> buf(static_cast<size_t>(framesNeeded) * 2, 0.0f);
    self->generateSamples(buf.data(), framesNeeded);
    SDL_PutAudioStreamData(stream, buf.data(), framesNeeded * bytesPerFrame);
}

void AudioEngine::generateSamples(float* outStereo, int numFrames) {
    if (muted_) {
        std::fill(outStereo, outStereo + numFrames * 2, 0.0f);
        std::lock_guard<std::mutex> lock(mutex_);
        voices_.clear();
        return;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    const float dt = 1.0f / static_cast<float>(SAMPLE_RATE);

    for (int f = 0; f < numFrames; ++f) {
        float mixL = 0.0f;
        float mixR = 0.0f;

        for (auto& v : voices_) {
            if (v.delay > 0.0f) {
                v.delay -= dt;
                continue;
            }
            if (v.time >= v.duration) continue;

            float t = v.time / v.duration;
            float sample = 0.0f;

            switch (v.kind) {
                case SynthVoice::Kind::Chirp: {
                    float freq = v.freqStart + (v.freqEnd - v.freqStart) * (1.0f - (1.0f - t) * (1.0f - t));
                    v.phase += TWO_PI * freq * dt;
                    float env = std::sin(t * 3.14159265f);
                    sample = (std::sin(v.phase) * 0.78f + std::sin(v.phase * 2.0f) * 0.22f) * env;
                    break;
                }
                case SynthVoice::Kind::Click: {
                    float freq = v.freqStart + (v.freqEnd - v.freqStart) * t;
                    v.phase += TWO_PI * freq * dt;
                    float env = (1.0f - t) * (1.0f - t);
                    sample = std::sin(v.phase) * env;
                    break;
                }
                case SynthVoice::Kind::Whoosh: {
                    rngState_ = rngState_ * 1664525u + 1013904223u;
                    float noise = (static_cast<float>(rngState_ >> 8) / 8388608.0f) - 1.0f;
                    float cutoff = v.freqStart + (v.freqEnd - v.freqStart) * t;
                    float alpha = std::clamp(TWO_PI * cutoff * dt, 0.02f, 0.65f);
                    v.filterState += alpha * (noise - v.filterState);
                    float env = std::sin(t * 3.14159265f) * (1.0f - t * 0.3f);
                    sample = v.filterState * env * 1.6f;
                    break;
                }
                case SynthVoice::Kind::Boing: {
                    float bend = std::sin(t * 3.14159265f * 1.3f);
                    float wobble = std::sin(t * 38.0f) * 0.14f * (1.0f - t);
                    float freq = v.freqStart + (v.freqEnd - v.freqStart) * bend * (1.0f + wobble);
                    v.phase += TWO_PI * freq * dt;
                    float env = std::pow(1.0f - t, 1.35f) * std::min(1.0f, t * 22.0f);
                    float tri = 2.0f * std::abs(2.0f * (v.phase / TWO_PI - std::floor(v.phase / TWO_PI + 0.5f))) - 1.0f;
                    sample = (std::sin(v.phase) * 0.72f + tri * 0.28f) * env;
                    break;
                }
                case SynthVoice::Kind::Tone: {
                    v.phase += TWO_PI * v.freqStart * dt;
                    float attack = std::min(1.0f, t * 18.0f);
                    float release = std::pow(1.0f - t, 1.5f);
                    sample = (std::sin(v.phase) * 0.75f + std::sin(v.phase * 2.0f) * 0.18f + std::sin(v.phase * 3.0f) * 0.07f) * attack * release;
                    break;
                }
            }

            float val = sample * v.gain;
            float panL = std::clamp(0.5f - v.pan * 0.5f, 0.0f, 1.0f);
            float panR = std::clamp(0.5f + v.pan * 0.5f, 0.0f, 1.0f);
            mixL += val * panL * 1.4f;
            mixR += val * panR * 1.4f;
            v.time += dt;
        }

        // Soft limiter
        outStereo[f * 2 + 0] = std::tanh(mixL);
        outStereo[f * 2 + 1] = std::tanh(mixR);
    }

    voices_.erase(
        std::remove_if(voices_.begin(), voices_.end(), [](const SynthVoice& v) {
            return v.delay <= 0.0f && v.time >= v.duration;
        }),
        voices_.end()
    );
}

} // namespace sh

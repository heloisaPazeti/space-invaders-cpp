#include "Audio.h"

#include <iostream>
#include <utility>

namespace {

// Holds SDL's audio lock for as long as it lives (RAII again).
// While it exists, SDL's audio thread cannot run and touch the Mixer.
class AudioLock {
public:
    explicit AudioLock(SDL_AudioDeviceID device) : device_(device) { SDL_LockAudioDevice(device_); }
    ~AudioLock() { SDL_UnlockAudioDevice(device_); }

    AudioLock(const AudioLock&) = delete;
    AudioLock& operator=(const AudioLock&) = delete;

private:
    SDL_AudioDeviceID device_;
};

constexpr Uint16 kDeviceBufferSamples = 512;  // Smaller = less delay, bigger = safer

}  // namespace

Audio::Audio() {
    buildSounds();

    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        std::cerr << "Audio disabled: " << SDL_GetError() << '\n';
        return;
    }
    audioInitialized_ = true;

    SDL_AudioSpec wanted{};
    wanted.freq     = Synth::kSampleRate;
    wanted.format   = AUDIO_S16SYS;  // Signed 16-bit, the machine's byte order
    wanted.channels = 1;             // Mono
    wanted.samples  = kDeviceBufferSamples;
    wanted.callback = &Audio::audioCallback;
    wanted.userdata = this;

    // Last argument 0: SDL converts to whatever the hardware needs, so we can
    // always work with exactly the format above.
    SDL_AudioSpec obtained{};
    device_ = SDL_OpenAudioDevice(nullptr, 0, &wanted, &obtained, 0);
    if (device_ == 0) {
        std::cerr << "Audio disabled: " << SDL_GetError() << '\n';
        return;
    }

    SDL_PauseAudioDevice(device_, 0);  // Devices start paused; 0 = start playing
}

Audio::~Audio() {
    if (device_ != 0) {
        SDL_CloseAudioDevice(device_);  // Also stops the audio thread
    }
    if (audioInitialized_) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
}

void Audio::play(Sound sound) {
    if (device_ == 0) return;
    const AudioLock lock(device_);
    mixer_.play(samplesOf(sound));
}

void Audio::startLoop(Sound sound) {
    if (device_ == 0) return;
    const AudioLock lock(device_);
    mixer_.startLoop(samplesOf(sound));
}

void Audio::stopLoop(Sound sound) {
    if (device_ == 0) return;
    const AudioLock lock(device_);
    mixer_.stopLoop(samplesOf(sound));
}

void Audio::toggleMute() {
    if (device_ == 0) return;
    const AudioLock lock(device_);
    mixer_.setMuted(!mixer_.isMuted());
}

Sound Audio::stepSound(unsigned index) {
    return static_cast<Sound>(static_cast<unsigned>(Sound::InvaderStep0) + index % kStepSoundCount);
}

void SDLCALL Audio::audioCallback(void* userdata, Uint8* stream, int length) {
    // Runs on SDL's audio thread, whenever the sound card needs more samples.
    auto* audio = static_cast<Audio*>(userdata);
    const std::size_t count = static_cast<std::size_t>(length) / sizeof(std::int16_t);
    audio->mixer_.mix(reinterpret_cast<std::int16_t*>(stream), count);
}

const Synth::Samples& Audio::samplesOf(Sound sound) const {
    return sounds_[static_cast<std::size_t>(sound)];
}

void Audio::buildSounds() {
    using namespace Synth;

    const auto set = [this](Sound sound, Samples samples) {
        sounds_[static_cast<std::size_t>(sound)] = std::move(samples);
    };

    // All of these are easy to tweak: change a frequency (in Hz), a duration
    // (in seconds) or a volume (0.0 to 1.0) and listen to the result.

    // Player shot: a fast downward "pew".
    set(Sound::PlayerShoot, tone(1400.0, 300.0, 0.14, 0.25));

    // Invader destroyed: a falling tone with a burst of noise on top.
    set(Sound::InvaderKilled, layer(tone(500.0, 90.0, 0.18, 0.2),
                                    noise(0.18, 0.2, 5)));

    // Player hit: a long, deep rumble.
    set(Sound::PlayerHit, layer(noise(0.6, 0.25, 20),
                                tone(180.0, 40.0, 0.6, 0.2)));

    // UFO shot down: six alternating high and low beeps.
    set(Sound::UfoKilled, sequence({tone(900.0, 900.0, 0.06, 0.2), tone(500.0, 500.0, 0.06, 0.2),
                                    tone(900.0, 900.0, 0.06, 0.2), tone(500.0, 500.0, 0.06, 0.2),
                                    tone(900.0, 900.0, 0.06, 0.2), tone(500.0, 500.0, 0.06, 0.2)}));

    // UFO flying: a siren wobbling between 600 and 1000 Hz, 6 times per second.
    // 0.5 s x 6 Hz = exactly 3 wobbles, so the loop restarts where it began.
    set(Sound::UfoFlying, warble(800.0, 200.0, 6.0, 0.5, 0.08));

    // Wave cleared: a rising arpeggio (C, E, G, high C).
    set(Sound::WaveCleared, sequence({tone(523.0, 523.0, 0.10, 0.2), tone(659.0, 659.0, 0.10, 0.2),
                                      tone(784.0, 784.0, 0.10, 0.2), tone(1047.0, 1047.0, 0.30, 0.2)}));

    // Game over: a slow descending line.
    set(Sound::GameOver, sequence({tone(392.0, 392.0, 0.25, 0.2), tone(349.0, 349.0, 0.25, 0.2),
                                   tone(311.0, 311.0, 0.25, 0.2), tone(262.0, 262.0, 0.60, 0.2)}));

    // The invaders' marching beat: four low notes, going down.
    set(Sound::InvaderStep0, tone(147.0, 147.0, 0.09, 0.35));
    set(Sound::InvaderStep1, tone(131.0, 131.0, 0.09, 0.35));
    set(Sound::InvaderStep2, tone(117.0, 117.0, 0.09, 0.35));
    set(Sound::InvaderStep3, tone(98.0, 98.0, 0.09, 0.35));
}

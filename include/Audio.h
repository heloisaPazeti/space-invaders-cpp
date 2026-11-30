#pragma once

#include <SDL.h>

#include <array>
#include <cstddef>

#include "Mixer.h"
#include "Synth.h"

// Every sound effect in the game.
enum class Sound {
    PlayerShoot,
    InvaderKilled,
    PlayerHit,
    UfoKilled,
    UfoFlying,    // Meant to be looped while the UFO is on screen
    WaveCleared,
    GameOver,
    InvaderStep0, // The four notes that play, in order, every time the formation moves
    InvaderStep1,
    InvaderStep2,
    InvaderStep3,
    Count,        // Not a sound: the number of sounds
};

// Plays the sound effects. All sounds are generated in code when the game
// starts (see Synth). If no audio device can be opened, the game simply runs
// silently: every method below becomes a no-op.
class Audio {
public:
    static constexpr unsigned kStepSoundCount = 4;

    Audio();
    ~Audio();

    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    void play(Sound sound);
    void startLoop(Sound sound);
    void stopLoop(Sound sound);
    void toggleMute();

    // Maps 0, 1, 2, 3, 4, 5... to the four step notes in a repeating cycle.
    static Sound stepSound(unsigned index);

private:
    static void SDLCALL audioCallback(void* userdata, Uint8* stream, int length);

    void buildSounds();
    const Synth::Samples& samplesOf(Sound sound) const;

    std::array<Synth::Samples, static_cast<std::size_t>(Sound::Count)> sounds_;

    // The mixer is used by the game thread (play, stop...) and by SDL's audio
    // thread (mix). Every access from the game thread is wrapped in
    // SDL_LockAudioDevice, which blocks the audio thread for that moment.
    Mixer mixer_;

    SDL_AudioDeviceID device_ = 0;   // 0 = no audio device
    bool audioInitialized_    = false;
};

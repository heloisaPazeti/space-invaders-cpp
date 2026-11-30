#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "Synth.h"

// Mixes several sounds into one stream of audio samples.
// It holds a few "voices"; each voice plays one sound buffer from start to end
// (or forever, for looping sounds).
//
// The Mixer does not know about SDL and does no locking: whoever uses it from
// two threads at once (see Audio) must protect it.
class Mixer {
public:
    static constexpr std::size_t kMaxVoices = 8;

    // Starts a sound from the beginning. If every voice is busy, the one that
    // is closest to finishing is cut off. The Mixer keeps a pointer to the
    // buffer (it does not copy it), so the buffer must outlive the playback.
    void play(const Synth::Samples& samples);

    // Starts a sound that repeats until stopLoop(). Does nothing if this sound
    // is already looping.
    void startLoop(const Synth::Samples& samples);
    void stopLoop(const Synth::Samples& samples);

    // While muted, playback continues silently so the timing stays the same.
    void setMuted(bool muted) { muted_ = muted; }
    bool isMuted() const { return muted_; }

    // Writes 'count' mixed samples into 'out'.
    void mix(std::int16_t* out, std::size_t count);

private:
    struct Voice {
        const Synth::Samples* samples  = nullptr;  // nullptr = this voice is free
        std::size_t           position = 0;
        bool                  looping  = false;
    };

    Voice& acquireVoice();

    std::array<Voice, kMaxVoices> voices_{};
    bool muted_ = false;
};

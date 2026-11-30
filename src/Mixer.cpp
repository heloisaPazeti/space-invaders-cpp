#include "Mixer.h"

#include <algorithm>

void Mixer::play(const Synth::Samples& samples) {
    if (samples.empty()) return;
    acquireVoice() = Voice{&samples, 0, false};
}

void Mixer::startLoop(const Synth::Samples& samples) {
    if (samples.empty()) return;

    for (const Voice& voice : voices_) {
        if (voice.samples == &samples && voice.looping) return;  // Already looping
    }
    acquireVoice() = Voice{&samples, 0, true};
}

void Mixer::stopLoop(const Synth::Samples& samples) {
    for (Voice& voice : voices_) {
        if (voice.samples == &samples && voice.looping) {
            voice = Voice{};
        }
    }
}

Mixer::Voice& Mixer::acquireVoice() {
    for (Voice& voice : voices_) {
        if (voice.samples == nullptr) return voice;
    }

    // Every voice is busy: steal the non-looping one that is closest to its end,
    // since cutting it off is the least noticeable.
    Voice* best = &voices_[0];
    double bestProgress = -1.0;
    for (Voice& voice : voices_) {
        if (voice.looping) continue;
        const double progress = static_cast<double>(voice.position) /
                                static_cast<double>(voice.samples->size());
        if (progress > bestProgress) {
            best = &voice;
            bestProgress = progress;
        }
    }
    return *best;
}

void Mixer::mix(std::int16_t* out, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i) {
        int sum = 0;  // 'int' leaves room for several 16-bit samples added together

        for (Voice& voice : voices_) {
            if (voice.samples == nullptr) continue;

            sum += (*voice.samples)[voice.position];

            if (++voice.position >= voice.samples->size()) {
                if (voice.looping) {
                    voice.position = 0;
                } else {
                    voice = Voice{};  // Finished: free the voice
                }
            }
        }

        out[i] = muted_ ? std::int16_t{0}
                        : static_cast<std::int16_t>(std::clamp(sum, -32768, 32767));
    }
}

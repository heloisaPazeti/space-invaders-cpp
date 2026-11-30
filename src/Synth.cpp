#include "Synth.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>

namespace Synth {
namespace {

// Converts a value in [-1.0, 1.0] to a 16-bit sample, clamping anything outside.
std::int16_t toSample(double value) {
    const double clamped = std::clamp(value, -1.0, 1.0);
    return static_cast<std::int16_t>(std::lround(clamped * 32767.0));
}

std::size_t sampleCount(double seconds) {
    return static_cast<std::size_t>(std::max(0.0, seconds) * kSampleRate);
}

// One period of a square wave: first half high, second half low.
// 'phase' is the position inside the period, from 0.0 up to (not including) 1.0.
double square(double phase) {
    return phase < 0.5 ? 1.0 : -1.0;
}

} // namespace

Samples tone(double startHz, double endHz, double seconds, double volume) {
    const std::size_t count = sampleCount(seconds);
    Samples out(count);

    double phase = 0.0;
    for (std::size_t i = 0; i < count; ++i) {
        const double progress  = static_cast<double>(i) / static_cast<double>(count); // 0.0 -> 1.0
        const double frequency = startHz + (endHz - startHz) * progress;

        // Advance by the fraction of a period that one sample represents.
        phase += frequency / kSampleRate;
        phase -= std::floor(phase); // Wrap back into [0, 1)

        const double envelope = 1.0 - progress; // Linear fade-out
        out[i]                = toSample(square(phase) * volume * envelope);
    }
    return out;
}

Samples noise(double seconds, double volume, int holdSamples) {
    const std::size_t count = sampleCount(seconds);
    const std::size_t hold  = static_cast<std::size_t>(std::max(1, holdSamples));
    Samples out(count);

    // A tiny linear congruential generator with a fixed seed. We do not need
    // good randomness, and a fixed seed makes every run sound identical.
    std::uint32_t state = 12345u;
    double value        = 0.0;

    for (std::size_t i = 0; i < count; ++i) {
        if (i % hold == 0) {
            state = state * 1664525u + 1013904223u;
            value = static_cast<double>((state >> 16) & 0x7FFF) / 16383.5 - 1.0; // [-1, 1]
        }
        const double progress = static_cast<double>(i) / static_cast<double>(count);
        out[i]                = toSample(value * volume * (1.0 - progress));
    }
    return out;
}

Samples warble(double centerHz, double depthHz, double rateHz, double seconds, double volume) {
    const std::size_t count = sampleCount(seconds);
    Samples out(count);

    const auto frequencyAt = [&](std::size_t i) {
        const double time = static_cast<double>(i) / kSampleRate;
        return centerHz + depthHz * std::sin(2.0 * std::numbers::pi * rateHz * time);
    };

    // For a seamless loop, the wave must end exactly at the end of a period.
    // First pass: measure how many periods the buffer would contain.
    double totalPeriods = 0.0;
    for (std::size_t i = 0; i < count; ++i) {
        totalPeriods += frequencyAt(i) / kSampleRate;
    }
    // Nudge all frequencies by a tiny factor so that total becomes a whole number.
    const double scale = std::max(1.0, std::round(totalPeriods)) / totalPeriods;

    // Second pass: generate the samples.
    double phase = 0.0;
    for (std::size_t i = 0; i < count; ++i) {
        phase += frequencyAt(i) * scale / kSampleRate;
        phase -= std::floor(phase);
        out[i] = toSample(square(phase) * volume);
    }
    return out;
}

Samples sequence(std::initializer_list<Samples> parts) {
    Samples out;
    for (const Samples& part : parts) {
        out.insert(out.end(), part.begin(), part.end());
    }
    return out;
}

Samples layer(const Samples& first, const Samples& second) {
    Samples out(std::max(first.size(), second.size()), 0);

    for (std::size_t i = 0; i < out.size(); ++i) {
        const int a = i < first.size() ? first[i] : 0;
        const int b = i < second.size() ? second[i] : 0;
        // Add in 'int' (not int16) so the sum cannot overflow before we clamp it.
        out[i] = static_cast<std::int16_t>(std::clamp(a + b, -32768, 32767));
    }
    return out;
}

} // namespace Synth

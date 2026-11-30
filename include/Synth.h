#pragma once

#include <cstdint>
#include <initializer_list>
#include <vector>

// Builds sound effects as raw audio samples, entirely in code: no audio files.
// Everything here is mono, signed 16-bit, at kSampleRate samples per second.
//
// Nothing in this namespace touches SDL, so it can be tested on its own.
namespace Synth {

constexpr int kSampleRate = 44100;

using Samples = std::vector<std::int16_t>;

// A square wave (the classic arcade "beep") whose pitch slides linearly from
// startHz to endHz and whose volume fades out linearly to silence.
// volume is a fraction of full scale, from 0.0 to 1.0.
Samples tone(double startHz, double endHz, double seconds, double volume);

// White noise that fades out. holdSamples > 1 keeps each random value for
// several samples, which lowers the pitch of the noise (a deeper "rumble").
Samples noise(double seconds, double volume, int holdSamples);

// A square wave whose pitch wobbles like a siren: centerHz +/- depthHz,
// wobbling rateHz times per second. Built to loop without a click.
Samples warble(double centerHz, double depthHz, double rateHz, double seconds, double volume);

// Plays the parts one after another.
Samples sequence(std::initializer_list<Samples> parts);

// Plays both sounds at the same time. The result is as long as the longer one.
Samples layer(const Samples& first, const Samples& second);

}  // namespace Synth

/*
 * chip.[ch] - The sound chip every voice runs on: its oscillators, noise
 *   channels and the building blocks (pulse, saw, sine, noise, fades, stepped
 *   pitch) the voices are made of.
 */
#include "sound/chip.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

/* Pitch slides move in steps this many times a second, as on a game console. */
#define PITCH_STEPS_PER_SECOND 120.0f

float stepped(float t)
{
    return floorf(t * PITCH_STEPS_PER_SECOND) / PITCH_STEPS_PER_SECOND;
}

float advance(Chip *chip, int osc, float freq)
{
    float phase = chip->phase[osc] + freq / (float)SYNTH_RATE;
    phase -= floorf(phase);
    chip->phase[osc] = phase;
    return phase;
}

float pulse(Chip *chip, int osc, float freq, float duty)
{
    return advance(chip, osc, freq) < duty ? 1.0f : -1.0f;
}

float saw(Chip *chip, int osc, float freq)
{
    return 2.0f * advance(chip, osc, freq) - 1.0f;
}

float sine(Chip *chip, int osc, float freq)
{
    return sinf(TAU * advance(chip, osc, freq));
}

float pulse_at(float freq, float t, float duty)
{
    const float cycles = freq * t;
    return cycles - floorf(cycles) < duty ? 1.0f : -1.0f;
}

float noise(Chip *chip, int channel, float rate)
{
    chip->clock[channel] += rate / (float)SYNTH_RATE;
    if (chip->clock[channel] >= 1.0f) {
        chip->clock[channel] -= floorf(chip->clock[channel]);
        chip->held[channel] = rng_float(&chip->rng, -1.0f, 1.0f);
    }
    return chip->held[channel];
}

float fade_out(float t, float length)
{
    return maxf(1.0f - t / length, 0.0f);
}

float fade_in(float t, float length)
{
    return minf(t / length, 1.0f);
}

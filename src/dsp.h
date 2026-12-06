/*
 * dsp.h - Small digital-signal-processing building blocks for the synth and
 * the soundtrack: filters, a band-limited sawtooth, equal-power panning.
 *
 * Everything is header-only, allocation-free and deterministic. No SDL.
 */
#ifndef BERNIE_DSP_H
#define BERNIE_DSP_H

#include <math.h>

#define DSP_PI 3.14159265358979323846f
#define DSP_TAU (2.0f * DSP_PI)

/* Frequency in Hz of a MIDI note number (69 is the A of 440 Hz). */
static inline float dsp_midi_hz(float midi)
{
    return 440.0f * powf(2.0f, (midi - 69.0f) / 12.0f);
}

/* ---- One-pole filters ------------------------------------------------------ */

/* The smoothing coefficient of a one-pole low-pass cutting off at `hz`. */
static inline float dsp_onepole_coeff(float hz, float rate)
{
    return 1.0f - expf(-DSP_TAU * hz / rate);
}

/* ---- Biquad (RBJ cookbook) -------------------------------------------------- */

typedef struct Biquad {
    float b0, b1, b2, a1, a2;       /* normalised: a0 is 1 */
    float z1, z2;                   /* state (transposed direct form II) */
} Biquad;

static inline void biquad_set(Biquad *f, float b0, float b1, float b2,
                              float a0, float a1, float a2)
{
    f->b0 = b0 / a0;
    f->b1 = b1 / a0;
    f->b2 = b2 / a0;
    f->a1 = a1 / a0;
    f->a2 = a2 / a0;
}

static inline void biquad_lowpass(Biquad *f, float hz, float q, float rate)
{
    const float w = DSP_TAU * hz / rate;
    const float alpha = sinf(w) / (2.0f * q);
    const float c = cosf(w);
    biquad_set(f, (1.0f - c) / 2.0f, 1.0f - c, (1.0f - c) / 2.0f,
               1.0f + alpha, -2.0f * c, 1.0f - alpha);
    f->z1 = f->z2 = 0.0f;
}

static inline void biquad_highpass(Biquad *f, float hz, float q, float rate)
{
    const float w = DSP_TAU * hz / rate;
    const float alpha = sinf(w) / (2.0f * q);
    const float c = cosf(w);
    biquad_set(f, (1.0f + c) / 2.0f, -(1.0f + c), (1.0f + c) / 2.0f,
               1.0f + alpha, -2.0f * c, 1.0f - alpha);
    f->z1 = f->z2 = 0.0f;
}

/* A band-pass with a peak gain of 1 at its centre (the "constant skirt" form
 * would peak at q); good for singing formants. */
static inline void biquad_bandpass(Biquad *f, float hz, float q, float rate)
{
    const float w = DSP_TAU * hz / rate;
    const float alpha = sinf(w) / (2.0f * q);
    const float c = cosf(w);
    biquad_set(f, alpha, 0.0f, -alpha, 1.0f + alpha, -2.0f * c, 1.0f - alpha);
    f->z1 = f->z2 = 0.0f;
}

/* A high shelf: boosts (or cuts) everything above `hz` by `db`, flat below. */
static inline void biquad_highshelf(Biquad *f, float hz, float db, float rate)
{
    const float a = powf(10.0f, db / 40.0f);
    const float w = DSP_TAU * hz / rate;
    const float c = cosf(w);
    const float beta = sinf(w) * sqrtf(a);      /* the shelf slope S = 1 */
    biquad_set(f, a * ((a + 1.0f) + (a - 1.0f) * c + beta),
               -2.0f * a * ((a - 1.0f) + (a + 1.0f) * c),
               a * ((a + 1.0f) + (a - 1.0f) * c - beta),
               (a + 1.0f) - (a - 1.0f) * c + beta,
               2.0f * ((a - 1.0f) - (a + 1.0f) * c),
               (a + 1.0f) - (a - 1.0f) * c - beta);
    f->z1 = f->z2 = 0.0f;
}

static inline float biquad_run(Biquad *f, float x)
{
    const float y = f->b0 * x + f->z1;
    f->z1 = f->b1 * x - f->a1 * y + f->z2;
    f->z2 = f->b2 * x - f->a2 * y;
    return y;
}

/* ---- Oscillators ------------------------------------------------------------ */

/*
 * PolyBLEP correction: subtracting it from a naive sawtooth rounds off the jump
 * so the wave does not alias. `t` is the phase in cycles (0..1), `dt` the phase
 * step per sample.
 */
static inline float dsp_polyblep(float t, float dt)
{
    if (t < dt) {
        const float x = t / dt;
        return x + x - x * x - 1.0f;
    }
    if (t > 1.0f - dt) {
        const float x = (t - 1.0f) / dt;
        return x * x + x + x + 1.0f;
    }
    return 0.0f;
}

/* A band-limited sawtooth, -1..1; advances `*phase` by `freq / rate` cycles. */
static inline float dsp_saw(float *phase, float freq, float rate)
{
    const float dt = freq / rate;
    float p = *phase + dt;
    p -= floorf(p);
    *phase = p;
    return 2.0f * p - 1.0f - dsp_polyblep(p, dt);
}

/* ---- Envelopes and levels --------------------------------------------------- */

/* A smooth 0 -> 1 ramp (raised cosine) over `x` in 0..1, clamped outside. */
static inline float dsp_smooth(float x)
{
    if (x <= 0.0f) {
        return 0.0f;
    }
    if (x >= 1.0f) {
        return 1.0f;
    }
    return 0.5f - 0.5f * cosf(DSP_PI * x);
}

/* Equal-power pan: `pan` -1 (left) .. +1 (right) to channel gains. */
static inline void dsp_pan(float pan, float *left, float *right)
{
    const float p = pan < -1.0f ? -1.0f : (pan > 1.0f ? 1.0f : pan);
    const float angle = (p + 1.0f) * (DSP_PI / 4.0f);
    *left = cosf(angle);
    *right = sinf(angle);
}

#endif /* BERNIE_DSP_H */

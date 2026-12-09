/*
 * chip.[ch] - The sound chip every voice runs on: its oscillators, noise
 *   channels and the building blocks (pulse, saw, sine, noise, fades, stepped
 *   pitch) the voices are made of.
 */
#ifndef BERNIE_CHIP_H
#define BERNIE_CHIP_H

#include "core/rng.h"

#define TAU 6.28318530717958647692f

enum {
    OSCILLATORS = 4,
    NOISE_CHANNELS = 3
};

/* Everything a voice needs to remember from one sample to the next. */
typedef struct Chip {
    Rng rng;
    float phase[OSCILLATORS];       /* in cycles, 0 .. 1 */
    float held[NOISE_CHANNELS];     /* the noise level being held */
    float clock[NOISE_CHANNELS];    /* cycles since it was last redrawn */
    float smooth;                   /* low-passed noise, for the growl */
    float smooth_slow;              /* ...and a slower one, for the whoosh */
} Chip;

typedef float (*VoiceFn)(Chip *chip, float t);

/* The time `t` snapped to the pitch step it falls in. */
float stepped(float t);

/* Moves oscillator `osc` on by one sample at `freq` Hz; returns its phase. */
float advance(Chip *chip, int osc, float freq);

float pulse(Chip *chip, int osc, float freq, float duty);

float saw(Chip *chip, int osc, float freq);

float sine(Chip *chip, int osc, float freq);

/* A pulse wave of a steady pitch, `t` seconds in: needs no remembered phase. */
float pulse_at(float freq, float t, float duty);

/* White noise, redrawn `rate` times a second (lower is a duller rumble). */
float noise(Chip *chip, int channel, float rate);

/* 1 at the start, 0 once `length` seconds have passed. */
float fade_out(float t, float length);

/* Climbs to 1 over the first `length` seconds. */
float fade_in(float t, float length);

#endif /* BERNIE_CHIP_H */

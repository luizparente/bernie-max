/*
 * audio.h - Sound output: opens the sound card and mixes the effects.
 *
 * Every effect is rendered once at start-up (synth.h) and kept in memory; a
 * play request starts a voice that reads it, panned and pitch-shifted, while
 * SDL's audio thread mixes all the voices that are sounding. A machine with no
 * sound card is not an error: the game just runs silent.
 *
 * The output is never digital silence: a whisper of dither (far below what the
 * ear can pick out) runs under everything from the moment the device opens.
 * Speaker amplifiers and codecs that power down or mute on exact silence fade
 * in the first sound that follows it, which on a game that is quiet until the
 * first jump swallowed that jump.
 */
#ifndef BERNIE_AUDIO_H
#define BERNIE_AUDIO_H

#include <SDL.h>
#include <stdbool.h>

#include "rng.h"
#include "sfx.h"
#include "synth.h"

enum {
    AUDIO_MAX_VOICES = 16   /* sounds playing at once; the oldest is cut off */
};

typedef struct Voice {
    const Sample *sample;   /* NULL when free */
    float position;         /* next sample to read, fractional for pitch shifts */
    float step;             /* samples read per output sample */
    float left, right;      /* gain for each channel */
} Voice;

typedef struct Audio {
    SDL_AudioDeviceID device;   /* 0 when there is no sound */
    int rate;                   /* the device's rate: samples are resampled to it */
    Sample bank[SOUND_COUNT];
    Voice voices[AUDIO_MAX_VOICES];
    int next_voice;             /* where the next voice goes if none are free */
    Rng dither;                 /* the keep-alive noise; the mixer thread's alone */
    bool muted;
} Audio;

/* Opens the output and renders the effects. False (no sound) if either fails. */
bool audio_init(Audio *audio);
void audio_shutdown(Audio *audio);

/* Starts a sound. Does nothing when there is no sound or it is muted. */
void audio_play(Audio *audio, const SoundEvent *event);

/* Silences everything (and keeps new sounds quiet) or brings sound back. */
void audio_toggle_mute(Audio *audio);

#endif /* BERNIE_AUDIO_H */

/*
 * audio.h - Sound output: opens the sound card and mixes the effects.
 *
 * Every effect is rendered once at start-up (synth.h) and kept in memory; a
 * play request starts a voice that reads it, panned and pitch-shifted, while
 * SDL's audio thread mixes all the voices that are sounding. A machine with no
 * sound card is not an error: the game just runs silent.
 *
 * The soundtrack (music.h) is rendered on a thread of its own while the game
 * starts, then loops by wrapping from its last frame to its first: nothing is
 * faded or skipped at the join, which is what keeps the seam inaudible. It
 * fades in over a quarter of a second, once, when it is ready.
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

#include "sound/music.h"
#include "core/rng.h"
#include "sound/sfx.h"
#include "sound/synth.h"

enum {
    AUDIO_MAX_VOICES = 16   /* sounds playing at once; the oldest is cut off */
};

typedef struct Voice {
    const Sample *sample;   /* NULL when free */
    float position;         /* next sample to read, fractional for pitch shifts */
    float step;             /* samples read per output sample */
    float left, right;      /* gain for each channel */
} Voice;

/*
 * A looping sound that follows something: its gain, pan and pitch are
 * targets that the mixer glides to (a few hundredths of a second), so a tick's
 * jump in any of them is not heard. It starts from its first sample when it
 * begins sounding, and fades out to nothing when its gain goes to zero.
 */
typedef struct LoopVoice {
    const Sample *sample;   /* NULL when this slot is unused */
    float position;
    float gain, pan, step;                      /* what is sounding now */
    float gain_target, pan_target, step_target; /* what it is gliding to */
} LoopVoice;

enum {
    AUDIO_MAX_LOOPS = 2
};

typedef struct Audio {
    SDL_AudioDeviceID device;   /* 0 when there is no sound */
    int rate;                   /* the device's rate: samples are resampled to it */
    Sample bank[SOUND_COUNT];
    Voice voices[AUDIO_MAX_VOICES];
    LoopVoice loops[AUDIO_MAX_LOOPS];
    int next_voice;             /* where the next voice goes if none are free */
    Rng dither;                 /* the keep-alive noise; the mixer thread's alone */

    SDL_Thread *music_thread;   /* renders the soundtrack; NULL once joined */
    Music music;                /* the loop: read by the mixer once music_ready */
    bool music_ready;
    int music_position;         /* the next frame of the loop to play */
    float music_gain;           /* the fade-in, 0 .. 1 */
} Audio;

/* Opens the output and renders the effects. False (no sound) if either fails. */
bool audio_init(Audio *audio);
void audio_shutdown(Audio *audio);

/* Starts a sound. Does nothing when there is no sound. */
void audio_play(Audio *audio, const SoundEvent *event);

/*
 * Sets what a looping sound should sound like from now on: call it every tick
 * with the loop's present state (gain 0 to let it fade away). `loop->sound`
 * must be one that synth_is_loop. Does nothing when there is no sound.
 */
void audio_set_loop(Audio *audio, const SoundLoop *loop);

#endif /* BERNIE_AUDIO_H */

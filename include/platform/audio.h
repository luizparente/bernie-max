/*
 * audio.h - Sound output: opens the sound card and mixes the effects.
 *
 * Every effect is rendered once at start-up (synth.h) and kept in memory; a
 * play request starts a voice that reads it, panned and pitch-shifted, while
 * SDL's audio thread mixes all the voices that are sounding. A machine with no
 * sound card is not an error: the game just runs silent.
 *
 * The four soundtracks (music_tracks.h) are rendered on a thread of their own, begun by the first audio_set_music and
 * making the track asked for first, then the others; each then loops by wrapping from its last frame to its first: nothing is faded or skipped at the join,
 * which is what keeps the seam inaudible. The one asked for fades in over a tenth of a second when it is ready, and the one before
 * fades out under it in three tenths: a new place's music starts at once.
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

#include "sound/music_tracks.h"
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
    AUDIO_MAX_LOOPS = 3     /* the boomerang's whirr, or the biplane's engine and its wind */
};

typedef struct Audio {
    SDL_AudioDeviceID device;   /* 0 when there is no sound */
    int rate;                   /* the device's rate: samples are resampled to it */
    Sample bank[SOUND_COUNT];
    Voice voices[AUDIO_MAX_VOICES];
    LoopVoice loops[AUDIO_MAX_LOOPS];
    int next_voice;             /* where the next voice goes if none are free */
    Rng dither;                 /* the keep-alive noise; the mixer thread's alone */

    SDL_Thread *music_thread;   /* renders the soundtracks; NULL before the first request and once joined */
    bool music_started;         /* the thread has been tried (once: a failure is not retried every tick) */
    Music tracks[MUSIC_TRACK_COUNT];        /* the loops: read by the mixer once track_ready */
    bool track_ready[MUSIC_TRACK_COUNT];
    int track_position[MUSIC_TRACK_COUNT];  /* the next frame of each loop to play */
    float track_gain[MUSIC_TRACK_COUNT];    /* each one's fade, 0 .. 1 */
    MusicTrack music_wanted;                /* the one that should be playing (the others fade out) */
} Audio;

/* Opens the output and renders the effects. False (no sound) if either fails. */
bool audio_init(Audio *audio);
void audio_shutdown(Audio *audio);

/*
 * Asks for a soundtrack: it fades in over a tenth of a second as the one before fades out over three tenths, from the top of its loop unless it is already playing. Call it every tick if it suits; asking for what already plays
 * does nothing. A track not yet rendered is waited for in silence (the first call starts the rendering and makes this track
 * first). Does nothing when there is no sound.
 */
void audio_set_music(Audio *audio, MusicTrack track);

/* Starts a sound. Does nothing when there is no sound. */
void audio_play(Audio *audio, const SoundEvent *event);

/*
 * Sets what a looping sound should sound like from now on: call it every tick
 * with the loop's present state (gain 0 to let it fade away). `loop->sound`
 * must be one that synth_is_loop. Does nothing when there is no sound.
 */
void audio_set_loop(Audio *audio, const SoundLoop *loop);

/* Lets every looping sound fade away (the pause menu, leaving a stage): audio_set_loop with gain 0 for each, without having to name them. */
void audio_silence_loops(Audio *audio);

#endif /* BERNIE_AUDIO_H */

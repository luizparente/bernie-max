/*
 * music.h - The game's soundtrack, composed and mixed in code.
 *
 * "Winter Magic": a hushed music-box waltz in E minor, 24 bars of 3/4 at 72 BPM,
 * which is exactly one minute (36750 samples a beat, so every bar line falls on
 * a whole sample). A celesta lullaby over a warm string pad, a glass-harmonica
 * voice, a soft bass and sleigh-bell shimmer; the middle eight lifts into G major
 * with a choir, a cello line and a frost-drum heartbeat, then it settles back
 * to the energy it began with. Wind and a scatter of falling stars run under it.
 * Like the sound effects it is rendered once from nothing (no files, no
 * randomness beyond fixed seeds), so it is the same on every run.
 *
 * It is built to loop with no seam:
 *   - the length is a whole number of bars, and every layer is periodic in it;
 *   - notes, echoes, the wind and the reverb tail are written circularly, so
 *     what rings past the last sample is what is already ringing at the first;
 *   - the filters and the reverb are run through the loop twice and only the
 *     second pass is kept, so their state at the end is the state at the start;
 *   - nothing is faded in or out and there is no final cadence: the harmony
 *     ends on the dominant (B7), which resolves into the E minor that begins it,
 *     the melody's last note (A) steps up to the B it begins on, and the energy
 *     at bar 24 is the energy of bar 1.
 * Play it by wrapping from the last frame to the first, with nothing in between.
 *
 * No SDL here.
 */
#ifndef BERNIE_MUSIC_H
#define BERNIE_MUSIC_H

#include <stdbool.h>
#include <stdint.h>

#include "sound/synth.h"

#define MUSIC_RATE SYNTH_RATE
#define MUSIC_BPM 72
#define MUSIC_BEATS_PER_BAR 3
#define MUSIC_BARS 24
#define MUSIC_SECONDS 60

/* Samples in one beat; the tempo is chosen so that this is a whole number. */
#define MUSIC_SAMPLES_PER_BEAT (MUSIC_RATE * 60 / MUSIC_BPM)

/* Frames in the whole loop: exactly MUSIC_SECONDS of audio. */
#define MUSIC_FRAMES (MUSIC_SAMPLES_PER_BEAT * MUSIC_BEATS_PER_BAR * MUSIC_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_BPM == 0,
               "a beat must be a whole number of samples");
_Static_assert(MUSIC_FRAMES == MUSIC_RATE * MUSIC_SECONDS,
               "the loop must last exactly one minute");

/* The layers of the arrangement, to render (or audition) one at a time. */
typedef enum MusicLayer {
    MUSIC_LAYER_PAD = 1 << 0,       /* warm strings */
    MUSIC_LAYER_BASS = 1 << 1,
    MUSIC_LAYER_ARP = 1 << 2,       /* the celesta's broken chords */
    MUSIC_LAYER_MELODY = 1 << 3,    /* the celesta tune and its echoes */
    MUSIC_LAYER_LEAD = 1 << 4,      /* a glass-harmonica voice under the tune */
    MUSIC_LAYER_CHOIR = 1 << 5,
    MUSIC_LAYER_CELLO = 1 << 6,
    MUSIC_LAYER_PERCUSSION = 1 << 7,    /* frost drum, sleigh bells, shaker */
    MUSIC_LAYER_SPARKLE = 1 << 8,   /* stars, and the harp sweeps */
    MUSIC_LAYER_WIND = 1 << 9,
    MUSIC_LAYER_ALL = (1 << 10) - 1
} MusicLayer;

/* The loop: interleaved stereo (left, right, left, ...), signed 16 bit. */
typedef struct Music {
    int16_t *data;
    int frames;         /* MUSIC_FRAMES when rendered */
} Music;

/*
 * Renders the whole soundtrack into `out`, which then owns its memory (release
 * it with music_free). Takes a second or two and some tens of megabytes while it
 * works. Returns false, leaving `out` empty, when memory runs out.
 */
bool music_render(Music *out);

/* The same, with only the layers in the `layers` mask (for tuning and tests). */
bool music_render_layers(unsigned layers, Music *out);

void music_free(Music *music);

#endif /* BERNIE_MUSIC_H */

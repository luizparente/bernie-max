/*
 * music_kit.h - What every soundtrack is built from: a looping mix bus, struck tones placed on it, a reverb
 * and a mastering stage.
 *
 * A soundtrack (music.h, music_map.h, music_house.h, music_cave.h) is a loop of a whole number of bars, written
 * into a Mix whose positions are circular: whatever runs past the end lands at the start, so the loop has no seam.
 * The reverb and the master run twice round the loop and keep the second pass, so their state at the end is their
 * state at the start. The kit knows nothing of any particular tune; each track brings its own instruments,
 * notes and levels. No SDL.
 */
#ifndef BERNIE_MUSIC_KIT_H
#define BERNIE_MUSIC_KIT_H

#include <stdbool.h>
#include <stdint.h>

#include "sound/synth.h"

#define KIT_RATE SYNTH_RATE

/* The mix bus: left, right, and a mono send that feeds the reverb. `loop` frames long, positions circular. */
typedef struct Mix {
    float *l;
    float *r;
    float *send;
    int loop;
} Mix;

/* Makes a bus of `loop` frames. False (everything released) when memory runs out. */
bool mix_init(Mix *mix, int loop);
void mix_free(Mix *mix);

/* A position in the loop, from any (also negative or past-the-end) position. */
int mix_wrap(const Mix *mix, long position);

/* The position after `at`, back at the start of the loop past its end. */
int mix_next(const Mix *mix, int at);

static inline void mix_put(Mix *mix, int at, float left, float right, float send)
{
    mix->l[at] += left;
    mix->r[at] += right;
    mix->send[at] += 0.5f * (left + right) * send;
}

/* A short sound rendered once per pitch and placed many times. */
typedef struct Tone {
    float *data;
    int length;
} Tone;

/* Gives `tone` `length` silent samples. False (tone empty) when memory runs out. */
bool kit_tone_alloc(Tone *tone, int length);

/* Adds a tone starting at `start`, panned (-1..1), with `send` of it to the reverb. */
void mix_place(Mix *mix, long start, const Tone *tone, float gain, float pan, float send);

/* A sine by rotation: one multiply-add per sample instead of a sinf(). */
typedef struct Rotor {
    double c, s, dc, ds;
} Rotor;

Rotor rotor_make(float freq);

static inline float rotor_next(Rotor *rotor)
{
    const float out = (float)rotor->s;
    const double c = rotor->c * rotor->dc - rotor->s * rotor->ds;
    const double s = rotor->s * rotor->dc + rotor->c * rotor->ds;
    rotor->c = c;
    rotor->s = s;
    return out;
}

/*
 * A struck tone built from partials: each has its own frequency ratio, level and decay (a share of `tau`, the
 * fundamental's decay time in seconds). It begins with a 1 ms ramp and ends with a 0.25 s taper, so it has no
 * edges. False (tone empty) when memory runs out.
 */
bool kit_additive_tone(Tone *tone, float freq, float seconds, int count, const float *ratio, const float *level,
                       const float *decay, float tau);

/* A burst of noise that dies away fast, added to the start of `tone`: the sound of a mallet striking. */
void kit_add_click(Tone *tone, float level, float seconds, uint32_t seed);

/*
 * A band of noise with a shaped envelope: it swells in over `attack` seconds (0: a hit), then dies with a decay
 * time of `tau` seconds. Band-limited between a 2-pole high-pass at `low_hz` and a 2-pole low-pass at `high_hz`:
 * brushes, rumbles, a breath of wind. False (tone empty) when memory runs out.
 */
bool kit_noise_tone(Tone *tone, float seconds, float low_hz, float high_hz, float attack, float tau, uint32_t seed);

/*
 * A drum: a sine whose pitch falls from `f_start` to `f_end` (a share `pitch_tau` seconds of the way each time
 * constant) under an exponential decay `tau`, plus a short click of noise. False (tone empty) when memory runs out.
 */
bool kit_drum_tone(Tone *tone, float f_start, float f_end, float pitch_tau, float seconds, float tau, float click);

/*
 * One string-pad note held for `span` samples. It fades in over 2 * `fade_half` samples centred on `start` and out
 * over the same centred on the end, so a chord handing over to the next crosses smoothly. Two slightly detuned
 * sawtooths (one to each side) and a steady one, warmed by a two-pole low-pass: `bright` (0..1) opens the filter.
 */
void mix_pad_note(Mix *mix, long start, int midi, float gain, float bright, float send, int span, int fade_half);

/* The character of a room. */
typedef struct ReverbSpec {
    float room_scale;       /* 1 the classic room, 1.5 a hall (at most 1.5) */
    float feedback;         /* how long it rings: 0.9 long, 0.8 short */
    float damp;             /* how fast the highs die in the tail (0 bright .. 1 dark) */
    float pre_delay;        /* seconds before the room answers */
    float input_gain;
    float highpass_hz;      /* the tail never rumbles below this */
} ReverbSpec;

/* Adds the reverb of the mono send to the mix, `wet_gain` of it. */
void mix_reverb(Mix *mix, const ReverbSpec *room, float wet_gain);

/* How the finished mix is levelled. */
typedef struct MasterSpec {
    float target_rms;       /* loudness before the limiter */
    float threshold;        /* where the compressor (2:1, 12 ms attack, 300 ms release) starts */
    float air_db;           /* the high shelf above 5.5 kHz */
} MasterSpec;

/* Levels, glues and limits the mix into interleaved stereo 16 bit (`mix->loop` frames). */
void mix_master(Mix *mix, const MasterSpec *spec, int16_t *out);

#endif /* BERNIE_MUSIC_KIT_H */

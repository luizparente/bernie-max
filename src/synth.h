/*
 * synth.h - The game's sound effects, painted as samples.
 *
 * Nothing is loaded from disk: every effect is built from a few oscillators
 * and noise, the way the 80's arcade and console chips did it (pulse and
 * triangle waves, a noise channel, stepped pitch slides). Rendering is
 * deterministic, so a sound is the same on every run and the unit tests can
 * check it. No SDL here; audio.c plays what this makes.
 */
#ifndef BERNIE_SYNTH_H
#define BERNIE_SYNTH_H

#include <stdbool.h>
#include <stdint.h>

/* Samples per second of every sound. */
#define SYNTH_RATE 44100

typedef enum SoundId {
    SOUND_JUMP,             /* a bright rising chirp, after Super Mario Bros */
    SOUND_PUNCH,            /* a snappy noise "pow" over a falling blip, after Alex Kidd */
    SOUND_SNOWMAN_AWAKE,    /* eyes zap on, a cracked bell tolls, an evil growl */
    SOUND_PRESENT_BREAK,    /* paper crunch, a pop, then a sparkling arpeggio */
    SOUND_CANE_BREAK,       /* a brittle snap and a spray of glassy tinkles */
    SOUND_PICKUP,           /* a bright three-note "got it" chime, for any item taken */
    SOUND_HURT,             /* a crunch of impact and a wobbling, sagging "ow" */
    SOUND_CANE_THROW,       /* a whoosh with a spinning whistle, for a cane let fly */
    SOUND_ENEMY_HIT,        /* the first blow, which it survives: a "bonk" and a squawk */
    SOUND_SNOW_SCOOP,       /* a mild scrape of a hand dragged through snow */
    SOUND_SNOWBALL_THROW,   /* an arcade "bwip" shot with a quiet echo */
    SOUND_SNOWBALL_HIT,     /* a mild soft "fump" as a ball bursts on anything */
    SOUND_ENEMY_BANISH,     /* the finishing blow, off the screen for good: a whack,
                             * a yell, a whistle sailing away, a twinkle */
    SOUND_COUNT
} SoundId;

/* One rendered sound: mono, signed 16-bit, SYNTH_RATE samples per second. */
typedef struct Sample {
    int16_t *data;
    int length;             /* in samples */
} Sample;

/*
 * Renders sound `id` into `out`, which then owns its memory (release it with
 * sample_free). Returns false, leaving `out` empty, for an unknown id or when
 * memory runs out.
 */
bool synth_render(SoundId id, Sample *out);

void sample_free(Sample *sample);

/* How long sound `id` lasts, in seconds (0 for an unknown id). */
float synth_duration(SoundId id);

#endif /* BERNIE_SYNTH_H */

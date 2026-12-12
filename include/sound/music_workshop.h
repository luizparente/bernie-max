/*
 * music_workshop.[ch] - "Clockwork Carol": the Elf Workshop's soundtrack, the toy factory at the start of its shift.
 *
 * A clockwork chiptune in C major, 16 bars of 4/4 at 126 BPM, about 30.5 s (21000 samples a beat). A music box sings a bright, hopping tune over a
 * square-wave pizzicato bass that bounces on the beat and a broken chord that ticks along the eighths; a woodblock's tick and tock keep the time like a
 * clock, with sixteenth-note hi-hat ticks between, and a soft kick on the beats. It builds through the loop (C, A minor, F, G; E minor and back). The
 * boiler hall has its own harder track (music_boiler.h). Seamless as music.h explains. No SDL.
 */
#ifndef BERNIE_MUSIC_WORKSHOP_H
#define BERNIE_MUSIC_WORKSHOP_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_WORKSHOP_BPM 126
#define MUSIC_WORKSHOP_BEATS_PER_BAR 4
#define MUSIC_WORKSHOP_BARS 16
#define MUSIC_WORKSHOP_SAMPLES_PER_BEAT (MUSIC_RATE * 60 / MUSIC_WORKSHOP_BPM)
#define MUSIC_WORKSHOP_FRAMES (MUSIC_WORKSHOP_SAMPLES_PER_BEAT * MUSIC_WORKSHOP_BEATS_PER_BAR * MUSIC_WORKSHOP_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_WORKSHOP_BPM == 0, "a beat must be a whole number of samples");

/* Renders the loop into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_workshop_render(Music *out);

#endif /* BERNIE_MUSIC_WORKSHOP_H */

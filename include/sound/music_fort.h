/*
 * music_fort.[ch] - The Snow Fort's soundtrack: "Gates of Frost", a bold marching chiptune in A minor in three intensities of the same score (the user's brief: "bold marching chiptune with snare rolls,
 * horn stabs and sleigh bells; tense in the battlement run; a heroic fanfare near the keep").
 *
 * Three loops of exactly the same length (16 bars of 4/4 at 120 BPM, 22050 samples a beat, 32 s), picked by where he is (`fort_music_level`): MARCH for the ramparts, the courtyard and the maze (a square
 * lead, a pulse bass, a kick on one and three, a snare on two and four with a roll at the end of every fourth bar, bells on the off-beats and a horn stab at the head of every fourth bar); TENSE for the
 * battlement run (the tune thinned to an octave down and half the bars, an eighth-note ostinato bass, a steady quiet snare roll, low horn stabs, no bells); and FANFARE from the keep ward to the roof (the tune an
 * octave up with the horns doubling it, horn stabs on one and three, a kick on every beat, bells on every eighth). The same tune plays in all three, so the loop can pass from one to the next
 * without the music breaking. Every layer is periodic in the loop (music.h): it opens at full presence and has no seam. No SDL.
 */
#ifndef BERNIE_MUSIC_FORT_H
#define BERNIE_MUSIC_FORT_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_FORT_BPM 120
#define MUSIC_FORT_BEATS_PER_BAR 4
#define MUSIC_FORT_BARS 16
#define MUSIC_FORT_SAMPLES_PER_BEAT (MUSIC_RATE * 60 / MUSIC_FORT_BPM)
#define MUSIC_FORT_FRAMES (MUSIC_FORT_SAMPLES_PER_BEAT * MUSIC_FORT_BEATS_PER_BAR * MUSIC_FORT_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_FORT_BPM == 0, "a beat must be a whole number of samples");

/* Renders the loop of `intensity` 0 (march), 1 (tense) or 2 (fanfare) into `out` (release it with music_free). False, `out` empty, when memory runs out or the intensity is unknown. */
bool music_fort_render(Music *out, int intensity);

/* The three tracks' renderers (music_tracks.c's table). */
bool music_fort_march_render(Music *out);
bool music_fort_tense_render(Music *out);
bool music_fort_fanfare_render(Music *out);

#endif /* BERNIE_MUSIC_FORT_H */

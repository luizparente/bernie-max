/*
 * music_slide.[ch] - Glacier Slide's soundtrack: "Downhill Rush", a fast chiptune in D major with sleigh bells for percussion, in three intensities of the same score.
 *
 * The brief: a fast chiptune whose sleigh-bell percussion rises with the slope's angle, and a sub-bass rumble that joins in the avalanche. So there are three loops of exactly the same length
 * (16 bars of 4/4 at 150 BPM, 17640 samples a beat, about 25.6 s), and the music asks for one by where on the mountain he is (`slide_music_level`): CALM for the gentle upper slopes
 * (a square lead, a pulse bass, bells on the off-beats), STEEP from the Icefall on (a driving kick, a snare, arpeggio sixteenths and bells on every eighth) and AVALANCHE for the last run
 * (all of it, double-time kicks, a sub-bass drone on whole cycles of the loop and a rumble that swells every four bars). The same lead plays in all three, so the loop can pass from one to the
 * next without the tune breaking. Every layer is periodic in the loop (music.h): it opens at full presence and has no seam. No SDL.
 */
#ifndef BERNIE_MUSIC_SLIDE_H
#define BERNIE_MUSIC_SLIDE_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_SLIDE_BPM 150
#define MUSIC_SLIDE_BEATS_PER_BAR 4
#define MUSIC_SLIDE_BARS 16
#define MUSIC_SLIDE_SAMPLES_PER_BEAT (MUSIC_RATE * 60 / MUSIC_SLIDE_BPM)
#define MUSIC_SLIDE_FRAMES (MUSIC_SLIDE_SAMPLES_PER_BEAT * MUSIC_SLIDE_BEATS_PER_BAR * MUSIC_SLIDE_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_SLIDE_BPM == 0, "a beat must be a whole number of samples");

/* Renders the loop of `intensity` 0 (calm), 1 (steep) or 2 (avalanche) into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_slide_render(Music *out, int intensity);

/* The three tracks' renderers (music_tracks.c's table). */
bool music_slide_calm_render(Music *out);
bool music_slide_steep_render(Music *out);
bool music_slide_avalanche_render(Music *out);

#endif /* BERNIE_MUSIC_SLIDE_H */

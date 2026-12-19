/*
 * music_wreck_score.[ch] - The one score of the Icebound Wreck's two tracks: "Frozen Shanty" (music_wreck.h) is it alone, and "Guns Awake" (music_wreck_guns.h) is the same score with a
 * sharper rhythm under it, played while a cannon's fuse is lit or cargo is rumbling down the deck ("a slow rolling rhythm that sharpens when the cannons wake").
 *
 * D minor, a stately sea shanty in 6/8: 16 bars at 54 BPM (a beat is a dotted quarter: two to the bar, three eighths each), about 35.5 s (49000 samples a beat). A reedy chiptune
 * accordion (two slightly detuned reeds, the musette shimmer) sings the tune; a slow string pad of Dm, B flat, A, Gm, F and C creaks under it, with long groans of noise like a hull
 * settling on the ice; a soft bass sways on the first and fourth eighths (the roll of the ship), and a ship's bell tolls twice a loop. The sharper version adds a cannon's boom on
 * every bar with a snare-like rattle on the eighths and a thud on the sway, and brings the accordion forward. Both open with the bass, the pad and the first melody note at full
 * weight. Seamless as music.h explains. No SDL.
 */
#ifndef BERNIE_MUSIC_WRECK_SCORE_H
#define BERNIE_MUSIC_WRECK_SCORE_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_WRECK_BPM 54
#define MUSIC_WRECK_BEATS_PER_BAR 2
#define MUSIC_WRECK_BARS 16
#define MUSIC_WRECK_SAMPLES_PER_BEAT (MUSIC_RATE * 60 / MUSIC_WRECK_BPM)
#define MUSIC_WRECK_FRAMES (MUSIC_WRECK_SAMPLES_PER_BEAT * MUSIC_WRECK_BEATS_PER_BAR * MUSIC_WRECK_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_WRECK_BPM == 0, "a beat must be a whole number of samples");

/* Renders the score (with its guns when `guns`) into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_wreck_score_render(Music *out, bool guns);

#endif /* BERNIE_MUSIC_WRECK_SCORE_H */

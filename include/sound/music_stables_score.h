/*
 * music_stables_score.[ch] - The one score of Reindeer Stables' two tracks: "Hay and Lanterns" (music_stables.h) is it alone, and "Hayloft Gallop" (music_stables_tense.h) is the same score with a driving beat under it,
 * played from the hayloft on ("a warm folksy chiptune with fiddle leads and sleigh bells... tightening into a tense, driving beat in the hayloft and paddock").
 *
 * G major, a barn-dance jig feel in 4/4: 16 bars at 108 BPM (24500 samples a beat), about 36.2 s. A bowed chiptune fiddle (two slightly detuned strings) sings the tune over a plucked oom-pah bass (the root on the first
 * beat, the fifth on the third), a strummed guitar chord on the off-beats, a slow pad of G, C, D and Em, and sleigh bells on every eighth. The tight version adds a kick on every beat, a snare on the second and fourth, an eighth-note
 * bass pulse and a droning fifth, and brings the fiddle forward. Both open with the bass, the pad and the first melody note at full weight. Seamless as music.h explains. No SDL.
 */
#ifndef BERNIE_MUSIC_STABLES_SCORE_H
#define BERNIE_MUSIC_STABLES_SCORE_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_STABLES_BPM 108
#define MUSIC_STABLES_BEATS_PER_BAR 4
#define MUSIC_STABLES_BARS 16
#define MUSIC_STABLES_SAMPLES_PER_BEAT (MUSIC_RATE * 60 / MUSIC_STABLES_BPM)
#define MUSIC_STABLES_FRAMES (MUSIC_STABLES_SAMPLES_PER_BEAT * MUSIC_STABLES_BEATS_PER_BAR * MUSIC_STABLES_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_STABLES_BPM == 0, "a beat must be a whole number of samples");

/* Renders the score (with its driving beat when `tight`) into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_stables_score_render(Music *out, bool tight);

#endif /* BERNIE_MUSIC_STABLES_SCORE_H */

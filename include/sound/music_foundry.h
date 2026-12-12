/*
 * music_foundry.h - "Caramel Foundry": the Sugar Plum Baron's foundry, the end of Gingerbread Village and its boss.
 *
 * The village's own sleigh-bell tune gone dark: F sharp minor, 16 bars of 4/4 at 90 BPM, about 42.7 s (29400 samples a beat). A low overdriven bass
 * chugs on the eighths and a sub note leans on the first and third beats; a kick pounds every beat and a metal clank answers on the second and the
 * fourth, with an anvil's clang on the bar; a slow, ominous tune tolls on a low bell over a dark string pad (F sharp minor, D, E and C sharp minor, B minor), and the
 * sleigh bells are still there, thin and out of tune with the rest, like a memory. Seamless as music.h explains. No SDL.
 */
#ifndef BERNIE_MUSIC_FOUNDRY_H
#define BERNIE_MUSIC_FOUNDRY_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_FOUNDRY_BPM 90
#define MUSIC_FOUNDRY_BEATS_PER_BAR 4
#define MUSIC_FOUNDRY_BARS 16
#define MUSIC_FOUNDRY_SAMPLES_PER_BEAT (MUSIC_RATE * 60 / MUSIC_FOUNDRY_BPM)
#define MUSIC_FOUNDRY_FRAMES (MUSIC_FOUNDRY_SAMPLES_PER_BEAT * MUSIC_FOUNDRY_BEATS_PER_BAR * MUSIC_FOUNDRY_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_FOUNDRY_BPM == 0, "a beat must be a whole number of samples");

/* Renders the loop into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_foundry_render(Music *out);

#endif /* BERNIE_MUSIC_FOUNDRY_H */

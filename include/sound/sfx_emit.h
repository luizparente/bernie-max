/*
 * sfx_emit.[ch] - Queueing a sound for the mixer, and the pitch spreads and
 *   timing shared by more than one observer.
 */
#ifndef BERNIE_SFX_EMIT_H
#define BERNIE_SFX_EMIT_H

#include "sound/sfx.h"

#define SFX_THROW_PITCH_SPREAD 0.04f

#define SFX_SCOOP_PITCH_SPREAD 0.08f

/* A snowman digs in every few ticks for a while; a gap this long between digs
 * means a new scoop, which is when the scrape sounds (once). */
#define SFX_SCOOP_GAP_TICKS 8

float sfx_player_x(const Game *game);

/* The same, then the pitch scaled by `base` (a big bird's voice is lower than a small one's). */
void sfx_emit_pitched(Sfx *sfx, const Game *game, SoundId sound, float x, float base, float pitch_spread);

/* Adds a sound heard from world position `x`; a full list drops the newest. */
void sfx_emit(Sfx *sfx, const Game *game, SoundId sound, float x,
              float pitch_spread);

#endif /* BERNIE_SFX_EMIT_H */

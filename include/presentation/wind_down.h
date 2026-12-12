/*
 * wind_down.[ch] - The Elf Workshop's machinery winding down once he is out (the user, 2026-12-12: "the machinery winding down as a visual").
 * Read-only: from the tick the stage is cleared, everything that turns for the eye (the belts' treads, the wall gears, the bulbs' chase) slows over
 * WORKSHOP_WIND_DOWN_SECONDS to a standstill and the lamps go out one by one; the sound of it already exists (SOUND_WORKSHOP_WIND_DOWN).
 * Nothing here feeds back into the simulation.
 */
#ifndef BERNIE_WIND_DOWN_H
#define BERNIE_WIND_DOWN_H

#include "world/game.h"

/* How fast the machinery runs, 1 (in full swing: everywhere but the ending) falling to 0 (stopped). */
float workshop_wind(const Game *game);

/* The clock the turning things read: `time` while it runs, slowing with the wind to a standstill, so it never goes backwards. */
float workshop_motion_time(const Game *game, float time);

#endif /* BERNIE_WIND_DOWN_H */

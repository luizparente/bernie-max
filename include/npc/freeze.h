/*
 * freeze.[ch] - Frozen enemies: what the Icy Sword's blow does to one.
 *
 * Every creature that can be struck has a `frozen` clock, in seconds left; the Icy Sword sets it to FREEZE_SECONDS and the creature's own
 * update asks `freeze_tick` first: while it is frozen nothing else about it moves, it does not shove or bite or peck or throw, and the
 * painter encases it in crystal ice (render/draw_frozen.h). It is let go when the clock runs out. A creature already frozen is
 * not frozen again (the clock is not restarted). No SDL.
 */
#ifndef BERNIE_FREEZE_H
#define BERNIE_FREEZE_H

#include <stdbool.h>

/* A creature held by stopped time (world/game_time_stop.h) has its clock set to this for the length of one tick; the Icy Sword still takes it. */
#define FREEZE_HELD 1.0e6f

/* Is it encased in ice? (A creature only held by stopped time is not.) */
bool freeze_iced(float frozen);

/* Freezes (sets the clock to FREEZE_SECONDS) unless already frozen. True when this is what froze it. */
bool freeze_start(float *frozen);

/* One tick of the clock: true while it is frozen (the creature must not move this tick). `thawed`, when not NULL, is set true on the tick it is let go. */
bool freeze_tick(float *frozen, bool *thawed);

/* How far it is through being frozen: 1 just frozen, falling to 0 as it thaws (for the painter: the ice thins and drips). */
float freeze_amount(float frozen);

#endif /* BERNIE_FREEZE_H */

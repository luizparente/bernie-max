/*
 * draw_boss_meter.[ch] - What a boss fight tells him, the same for every boss (the user, 2026-12-23: "be at least consistent"): at the top of the screen its name, one pip for every
 * blow it still takes to beat it, grouped by round, and one line that says whether a blow counts now. Nothing is drawn on or round the boss (the user: "remove the effects around the
 * witch"). A new boss gets this by calling it (draw_witch_meter.c, draw_tank_meter.c).
 */
#ifndef BERNIE_DRAW_BOSS_METER_H
#define BERNIE_DRAW_BOSS_METER_H

#include <SDL.h>
#include <stdbool.h>

typedef struct BossMeter {
    const char *name;
    int rounds, per_round;      /* pips: `rounds` groups of `per_round` */
    int left;                   /* blows still to be landed */
    bool open;                  /* a blow counts now */
    const char *wait;           /* the line while it does not... */
    const char *strike;         /* ...and while it does (it blinks) */
} BossMeter;

/* `view_w` is the screen's; `time` blinks the strike line. */
void draw_boss_meter(SDL_Renderer *renderer, const BossMeter *meter, int view_w, float time);

#endif /* BERNIE_DRAW_BOSS_METER_H */

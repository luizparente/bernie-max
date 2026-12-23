/*
 * game_time_stop.[ch] - The Chrono Pocket Watch's ring of stopped time, the same in every stage (the user, 2026-12-21: "every weapon should work across ALL stages the same way, no exceptions").
 *
 * Whatever is inside the ring takes no part in the tick, and is put back exactly as it was:
 *   - a creature is held by its own `frozen` clock (so it neither acts nor hurts, and every blow still strikes it), and is let go before anything is drawn: no ice shows. Unless something
 *     happened to it in the tick (a blow, the Icy Sword: its events say so), every byte of it is put back, its animation clocks included;
 *   - a shot hangs in the air, harmless;
 *   - a trap stands still, put back the same way (a spike or a jet he walks into still hurts, and a lever struck in the tick still answers);
 *   - the platforms are stopped by world/mover.h's own stop, and the Clocktower's works by theirs.
 * A new creature, shot or trap is one line in this file's .c (`make checks` asks it of every creature of tests/foes.h).
 */
#ifndef BERNIE_GAME_TIME_STOP_H
#define BERNIE_GAME_TIME_STOP_H

#include <stddef.h>

#include "core/geometry.h"
#include "world/game.h"

#define MAX_HELD 192
#define TIME_HOLD_BYTES 16384      /* the creatures' own structs, kept whole for the length of the tick */

typedef struct TimeHold {
    struct {
        float *frozen;              /* a creature's own clock, or NULL: a trap has none */
        void *item;                 /* the thing itself, and where its copy lies in `kept` */
        size_t at;
        size_t size;
        void *events;               /* NULL when it has none */
        size_t events_size;
        float was;
    } kept_things[MAX_HELD];
    struct {
        bool *active;
        void *events;               /* cleared on the way back: what happened last must not happen again */
        size_t events_size;
    } shots[MAX_HELD];
    unsigned char kept[TIME_HOLD_BYTES];
    size_t kept_used;
    int kept_count;
    int shot_count;
} TimeHold;

/* Is `box` inside the ring of stopped time? */
bool game_time_stopped(const Game *game, Rect box);

/* At the start of the tick: take hold of what is in the ring. */
void game_time_stop_begin(Game *game, TimeHold *hold);

/* After every rule that could touch him: what was held is put back. */
void game_time_stop_end(TimeHold *hold);

#endif /* BERNIE_GAME_TIME_STOP_H */

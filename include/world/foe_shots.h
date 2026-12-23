/*
 * foe_shots.[ch] - Every kind of shot the enemies of any stage throw, listed once, for the powers that act on all of them alike: the watch holds them (game_time_stop.h), the staff's
 * bubble and the fan's gust end them (game_ward.h). A new kind of shot is one line in the .c, and every weapon then works on it in every stage (the user, 2026-12-21: "every weapon should
 * work across ALL stages the same way, no exceptions").
 *
 * Snowmen's balls are not here: they live in a projectile pool with its own states (game->foe_balls), which each of those powers already handles.
 */
#ifndef BERNIE_FOE_SHOTS_H
#define BERNIE_FOE_SHOTS_H

#include <stddef.h>

#include "world/game.h"

typedef enum FoeShotKind {
    FOE_SHOT_ARROW,
    FOE_SHOT_ICING,
    FOE_SHOT_SHELL,
    FOE_SHOT_CANNONBALL,
    FOE_SHOT_KITE_BOMB,
    FOE_SHOT_SHOE,
    FOE_SHOT_GLOB,
    FOE_SHOT_LAVA,
    FOE_SHOT_HEX,           /* the Witch's green fire... */
    FOE_SHOT_SKULL          /* ...and the skulls she shakes down */
} FoeShotKind;

typedef struct FoeShot {
    FoeShotKind kind;
    bool *flying;           /* its own flag: false is gone */
    void *events;           /* its events, or NULL */
    size_t events_size;
    Rect box;
} FoeShot;

typedef void (*FoeShotFn)(void *context, const FoeShot *shot);

/* Calls `visit` for every shot now in flight. */
void foe_shots_each(Game *game, FoeShotFn visit, void *context);

#endif /* BERNIE_FOE_SHOTS_H */

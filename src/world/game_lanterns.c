/*
 * game_lanterns.c - See game_lanterns.h.
 */
#include "world/game_lanterns.h"

#include <math.h>
#include <stddef.h>

const FireLanternPickup *game_lantern_place(const Game *game, int i)
{
    return i == 0 ? &game->lantern_item : &game->lost_item;
}

FireLanternPickup *game_lantern_free(Game *game)
{
    return game->lantern_item.active ? &game->lost_item : &game->lantern_item;
}

FireLanternPickup *game_lantern_for_hand(Game *game)
{
    const Rect box = body_rect(&game->player.body);
    const float middle = box.x + box.w / 2.0f;
    FireLanternPickup *const places[GAME_LANTERNS] = { &game->lantern_item, &game->lost_item };
    FireLanternPickup *front = NULL;
    float nearest = 0.0f;
    for (int i = 0; i < GAME_LANTERNS; i++) {
        const float off = fabsf(places[i]->base.x - middle);
        if (fire_lantern_pickup_touching(places[i], box) && (front == NULL || off < nearest)) {
            front = places[i];
            nearest = off;
        }
    }
    const int cane = canes_touching(&game->canes, box);         /* (the nearest thing is the one he takes: player_try_pick_up) */
    const bool cane_first = cane >= 0 && fabsf(game->canes.items[cane].base.x - middle) <= nearest;
    const bool boomerang_first = boomerang_pickup_touching(&game->boomerang_item, box) && fabsf(game->boomerang_item.base.x - middle) <= nearest;
    return front == NULL || cane_first || boomerang_first ? game_lantern_free(game) : front;
}

/*
 * fire_lantern.[ch] - The Fire Lantern: the one lying on the floor of a cave.
 */
#include "items/fire_lantern.h"

#include <string.h>

#include "core/config.h"
#include "core/rng.h"
#include "items/candycane.h"

bool fire_lantern_pickup_place(FireLanternPickup *item, const TileMap *map, uint32_t seed, int first_col, int last_col)
{
    memset(item, 0, sizeof *item);
    if (last_col < first_col) {
        return false;
    }
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0xF12E41C6u));
    const int span = last_col - first_col + 1;
    const int start = rng_range(&rng, 0, span - 1);
    for (int i = 0; i < span; i++) {
        const int col = first_col + (start + i) % span;
        int row;
        if (cane_spot_is_good(map, col, &row)) {
            fire_lantern_pickup_set(item, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) });
            return true;
        }
    }
    return false;
}

void fire_lantern_pickup_set(FireLanternPickup *item, Vec2 base)
{
    *item = (FireLanternPickup){ .active = true, .base = base, .yoyo = item->yoyo, .cannon = item->cannon, .bell = item->bell, .bow = item->bow, .torch = item->torch, .shield = item->shield, .reins = item->reins, .harpoon = item->harpoon, .watch = item->watch, .fan = item->fan, .mirror = item->mirror };      /* which one it is stays with the place */
}

Rect fire_lantern_pickup_rect(const FireLanternPickup *item)
{
    return (Rect){ item->base.x - LANTERN_GRAB_WIDTH / 2.0f, item->base.y - LANTERN_HEIGHT, LANTERN_GRAB_WIDTH, LANTERN_HEIGHT };
}

bool fire_lantern_pickup_touching(const FireLanternPickup *item, Rect body)
{
    return item->active && rect_overlaps(fire_lantern_pickup_rect(item), body);
}

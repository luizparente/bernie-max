/*
 * fire_lantern.h - The Fire Lantern: the one lying on the floor of a cave, waiting to be taken.
 *
 * Every cave level has exactly one, on flat ground between LANTERN_FIRST_SHARE and LANTERN_LAST_SHARE of the way through
 * (the same ground a candy cane or the golden boomerang needs), the way the boomerang is guaranteed in the forest.
 * Standing in front of it and ducking takes it (player.h) and fills his one hand; from then on Shift casts fireballs
 * (fireball.h). A fall into the lava puts it back where it was taken from, as the boomerang is. No SDL.
 */
#ifndef BERNIE_FIRE_LANTERN_H
#define BERNIE_FIRE_LANTERN_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/tilemap.h"

typedef struct FireLanternPickup {
    bool active;        /* false once taken (or when a level has none) */
    Vec2 base;          /* where it meets the floor: x is its middle */
    bool yoyo;          /* it is the Clockwork Yo-Yo (a brass gift box), the Elf Workshop's: the same hand, the same rules (yoyo.h) */
    bool bell;          /* it is the Winter Staff (a silver staff planted in the snow), Blizzard Pass's: the same hand, the same rules (bell_staff.h) */
    bool bow;           /* it is the Ghost Bow (a bow and arrow glowing ghostly green, like the wreck's chests), the Icebound Wreck's: the same hand, the same rules (a FIREBALL_ARROW, fireball.h) */
    bool harpoon;       /* it is the Narwhal Harpoon (a long ivory tusk on a sled), Arctic Falls': the same hand, the same rules (harpoon.h) */
    bool torch;         /* it is the Miner's Torch (an iron-and-timber torch in a wall bracket), Abandoned Mine's: the same hand, the same rules (miners_torch.h) */
    bool shield;        /* it is the Holly Shield (a round wooden shield with a holly rim on a weapon rack), the Snow Fort's: the same hand, the same rules (player_shield.h) */
    bool reins;         /* it is the Golden Reins (a coil of golden lasso on a peg), Reindeer Stables': the same hand, the same rules (a FIREBALL_LASSO, ring.h) */
    bool fan;           /* it is the Silver Crane Fan (lying open on a flat rock), the Hot Springs': the same hand, the same rules (draw_fan.h) */
    bool mirror;        /* it is the Sunlight Hand Mirror (on a velvet cushion), the Snow Queen's Halls': the same hand, the same rules (sunbeam.h) */
    bool cannon;        /* it is the Peppermint Pop Cannon (a gift box), the village's, not the cave's lantern: the same hand, the same rules (player_lantern.h) */
    bool watch;         /* it is the Chrono Pocket Watch (hanging from a gear hub\'s hook), the Clocktower\'s: the same hand, the same rules */
} FireLanternPickup;

/*
 * Puts the level's lantern on the first suitable flat ground found from a random column between `first_col` and
 * `last_col` (searching on to the right, wrapping round the range). The place depends only on `seed`. Returns false,
 * leaving it inactive, when there is no such ground in the range.
 */
bool fire_lantern_pickup_place(FireLanternPickup *item, const TileMap *map, uint32_t seed, int first_col, int last_col);

/* Puts it down by hand (tests, a fall that returns it). */
void fire_lantern_pickup_set(FireLanternPickup *item, Vec2 base);

/* The box it takes up, for standing in front of it. */
Rect fire_lantern_pickup_rect(const FireLanternPickup *item);

/* True when `body` is in front of it (and it is still there). */
bool fire_lantern_pickup_touching(const FireLanternPickup *item, Rect body);

#endif /* BERNIE_FIRE_LANTERN_H */

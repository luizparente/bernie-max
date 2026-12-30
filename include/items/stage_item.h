/*
 * stage_item.[ch] - The items Bernie finds on his way, one in each stage that has one, and the bag he keeps them in.
 *
 * What he has once picked up is his for good (the user, 2026-12-29): it goes with him from stage to stage, no other
 * item takes its place and no fall loses it, and it is in the save file. One of them at a time is in his hand; the
 * others wait in the bag, and the ITEMS page of the options menu (ui/items_page.h) puts any of them in his hand.
 * A candy cane is not one of these: there are plenty, and it breaks.
 *
 * The save file names an item by its key, so adding or reordering them never changes what a player has; a key, once
 * shipped, stays. A new item is a row here (stage_item.c), and what holding it is (player/player_hands.c). No SDL.
 */
#ifndef BERNIE_STAGE_ITEM_H
#define BERNIE_STAGE_ITEM_H

#include <stdbool.h>

/* In the order the stages give them, which is the order of the ITEMS page. */
typedef enum StageItem {
    STAGE_ITEM_NONE,            /* nothing: his bare hands */
    STAGE_ITEM_BOOMERANG,       /* the golden boomerang, Frozen Forest's */
    STAGE_ITEM_LANTERN,         /* the Fire Lantern, Ember Caverns' */
    STAGE_ITEM_ICY_SWORD,       /* the Icy Sword, Glimmer Lake's */
    STAGE_ITEM_CANNON,          /* the Peppermint Pop Cannon, Gingerbread Village's */
    STAGE_ITEM_YOYO,            /* the Clockwork Yo-Yo, the Elf Workshop's */
    STAGE_ITEM_STAFF,           /* the Winter Staff, Blizzard Pass's */
    STAGE_ITEM_TORCH,           /* the Miner's Torch, Abandoned Mine's */
    STAGE_ITEM_BOW,             /* the Ghost Bow, the Icebound Wreck's */
    STAGE_ITEM_REINS,           /* the Golden Reins, Reindeer Stables' */
    STAGE_ITEM_SHIELD,          /* the Holly Shield, the Snow Fort's */
    STAGE_ITEM_HARPOON,         /* the Narwhal Harpoon, Arctic Falls' */
    STAGE_ITEM_WATCH,           /* the Chrono Pocket Watch, the Clocktower's */
    STAGE_ITEM_FAN,             /* the Silver Crane Fan, the Hot Springs' */
    STAGE_ITEM_MIRROR,          /* the Sunlight Hand Mirror, the Snow Queen's Halls' */
    STAGE_ITEM_COUNT
} StageItem;

/* What he has found, and which of it is in his hand. All zero is an empty bag and empty hands. */
typedef struct ItemBag {
    unsigned found;             /* a bit (1 << StageItem) for each; NONE's is never set */
    StageItem held;
} ItemBag;

/* Its name in the save file ("fire-lantern"), and on the ITEMS page ("FIRE LANTERN"); "" for no such item. */
const char *stage_item_key(int item);
const char *stage_item_name(int item);

/* The one with `key`, or -1. */
int stage_item_find(const char *key);

/* Whether he may take it in his hand: he has found it, or it is his bare hands. */
bool item_bag_has(const ItemBag *bag, int item);

/* Puts a found item in the bag (nothing, for NONE). What is in his hand stays there. */
void item_bag_add(ItemBag *bag, StageItem item);

#endif /* BERNIE_STAGE_ITEM_H */

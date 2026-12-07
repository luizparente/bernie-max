/*
 * player_hands.[ch] - What is in his hand: one item at most, taken or swapped
 *   by ducking in front of one.
 */
#include "player/player_hands.h"

#include <math.h>
#include <string.h>

#include "player/player_body.h"

bool player_has_sword(const Player *player)
{
    return player->sword_hits > 0;
}

/*
 * ---- Items in his hand -----------------------------------------------------------
 * He holds one thing at most. Ducking (Down) in front of an item stuck in the
 * ground takes it; with his hand full that is a swap: what he holds is stuck
 * back in the ground where the other stood, and the other is his. Every kind of
 * item goes through the same three steps, so a new one only has to say what
 * holding it is (`held_item_of`), how it is stuck in the ground (`put_down`) and
 * how it is picked up (`take_up`).
 */
typedef enum ItemKind {
    ITEM_NONE,
    ITEM_CANE,          /* a candy cane, wielded as a sword */
    ITEM_BOOMERANG      /* the golden boomerang, in his hand (not in the air) */
} ItemKind;

/* Where an item stands, and how it looks standing there. */
typedef struct Spot {
    Vec2 base;
    bool flipped;       /* a cane's crook turns left; the boomerang's free arm points left */
    float tilt;
    int hits_left;      /* a cane's wear (0: fresh) */
} Spot;

static ItemKind held_item_of(const Player *player)
{
    if (player_has_sword(player)) {
        return ITEM_CANE;
    }
    return player->has_boomerang ? ITEM_BOOMERANG : ITEM_NONE;
}

/* Sticks what he holds into the ground at `spot` (`avoid`: see canes_plant).
 * False, changing nothing, when there is nowhere to put it. */
static bool put_down(Player *player, ItemKind kind, Spot spot, int avoid,
                     CaneField *canes, BoomerangPickup *item)
{
    switch (kind) {
    case ITEM_CANE:
        if (canes == NULL || canes_plant(canes, spot.base, spot.flipped, spot.tilt,
                                         player->sword_hits, avoid) < 0) {
            return false;
        }
        player->sword_hits = 0;
        return true;
    case ITEM_BOOMERANG:
        if (item == NULL) {
            return false;
        }
        boomerang_pickup_set(item, spot.base, spot.flipped, spot.tilt);
        player->has_boomerang = false;
        memset(&player->boomerang, 0, sizeof player->boomerang);
        player->boom_catch_timer = 0.0f;
        return true;
    case ITEM_NONE:
        break;
    }
    return true;
}

/* Makes `kind` the thing in his hand (his hand is empty). */
static void take_up(Player *player, ItemKind kind, int hits_left)
{
    switch (kind) {
    case ITEM_CANE:
        player->sword_hits = hits_left > 0 ? hits_left : PLAYER_SWORD_HITS;
        break;
    case ITEM_BOOMERANG:
        player->has_boomerang = true;
        memset(&player->boomerang, 0, sizeof player->boomerang);
        break;
    case ITEM_NONE:
        break;
    }
}

void player_try_pick_up(Player *player, const Input *input, CaneField *canes,
                        BoomerangPickup *item)
{
    if (!input_is_held(input, BUTTON_DOWN)) {
        player->pickup_lock = false;
    }
    if (player->pickup_lock || !player->ducking ||
        !input_is_held(input, BUTTON_DOWN) || player_is_busy(player) ||
        (player->has_boomerang && player->boomerang.flying)) {
        return;
    }

    const Rect box = body_rect(&player->body);
    const float middle = box.x + box.w / 2.0f;
    const int cane = canes != NULL ? canes_touching(canes, box) : -1;
    const bool boomerang = item != NULL && boomerang_pickup_touching(item, box);
    if (cane < 0 && !boomerang) {
        return;
    }
    const bool take_boomerang = boomerang &&
        (cane < 0 || fabsf(item->base.x - middle) <
                         fabsf(canes->items[cane].base.x - middle));

    /* Lift it out of the ground, remembering how it stood... */
    const Cane planted = take_boomerang ? (Cane){ 0 } : canes->items[cane];
    Spot spot;
    if (take_boomerang) {
        spot = (Spot){ item->base, item->flipped, item->tilt, 0 };
        item->active = false;
    } else {
        spot = (Spot){ planted.base, planted.hook_left, planted.tilt,
                       planted.hits_left };
        canes_take(canes, cane);
    }

    /* ...stick what is in his hand where it stood... */
    if (!put_down(player, held_item_of(player), spot, take_boomerang ? -1 : cane,
                  canes, item)) {
        if (take_boomerang) {               /* nowhere to put it: nothing happens */
            item->active = true;
        } else {
            canes->items[cane] = planted;
        }
        return;
    }

    /* ...and the other is his. */
    take_up(player, take_boomerang ? ITEM_BOOMERANG : ITEM_CANE, spot.hits_left);
    player->pickup_lock = true;
}

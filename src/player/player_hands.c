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

bool player_sword_is_icy(const Player *player)
{
    return player->sword_hits >= ICY_SWORD_HITS;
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
    ITEM_BOOMERANG,     /* the golden boomerang, in his hand (not in the air) */
    ITEM_LANTERN           /* the Fire Lantern */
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
    if (player->has_lantern) {
        return ITEM_LANTERN;
    }
    return player->has_boomerang ? ITEM_BOOMERANG : ITEM_NONE;
}

/* Sticks what he holds into the ground at `spot` (`avoid`: see canes_plant).
 * False, changing nothing, when there is nowhere to put it. */
static bool put_down(Player *player, ItemKind kind, Spot spot, int avoid,
                     CaneField *canes, BoomerangPickup *item, FireLanternPickup *lantern)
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
    case ITEM_LANTERN:
        if (lantern == NULL || lantern->active) {               /* (never over another one: it would be gone for good) */
            return false;
        }
        fire_lantern_pickup_set(lantern, spot.base);
        lantern->cannon = player->lantern_is_cannon;       /* which of the three lies there now */
        lantern->yoyo = player->lantern_is_yoyo;
        lantern->bell = player->lantern_is_bell;
        lantern->bow = player->lantern_is_bow;
        lantern->torch = player->lantern_is_torch;
        lantern->harpoon = player->lantern_is_harpoon;
        lantern->shield = player->lantern_is_shield;
        lantern->reins = player->lantern_is_reins;
        lantern->watch = player->lantern_is_watch;
        lantern->fan = player->lantern_is_fan;
        lantern->mirror = player->lantern_is_mirror;
        player->has_lantern = false;
        player->lantern_cast = false;
        player->lantern_is_cannon = false;
        player->lantern_is_yoyo = false;
        player->lantern_is_bell = false;
        player->lantern_is_bow = false;
        player->lantern_is_torch = false;
        player->lantern_is_shield = false;
        player->shield_up = false;
        player->shield_dash = 0.0f;
        player->lantern_is_reins = false;
        player->lantern_is_harpoon = false;
        player->lantern_is_watch = false;
        player->watch_pulse = 0;
        player->lantern_is_fan = false;
        player->fan_gust = false;
        player->gliding = false;
        player->lantern_is_mirror = false;
        player->bell_ring = false;
        player->yoyo_throw = false;
        player->cannon_charging = false;
        player->cannon_charge = 0.0f;
        return true;
    case ITEM_NONE:
        break;
    }
    return true;
}

/* Makes `kind` (a cane with `hits_left` hits, the boomerang or the lantern) the thing in his hand (it is empty). */
static void take_up(Player *player, ItemKind kind, int hits_left, bool cannon, bool yoyo, bool bell, bool bow, bool torch, bool shield, bool reins, bool harpoon, bool watch, bool fan, bool mirror)
{
    switch (kind) {
    case ITEM_BOOMERANG:
        player->has_boomerang = true;
        memset(&player->boomerang, 0, sizeof player->boomerang);
        break;
    case ITEM_LANTERN:
        player->has_lantern = true;
        player->lantern_is_cannon = cannon;
        player->lantern_is_yoyo = yoyo;
        player->lantern_is_bell = bell;
        player->lantern_is_bow = bow;
        player->lantern_is_torch = torch;
        player->lantern_is_harpoon = harpoon;
        player->lantern_is_shield = shield;
        player->lantern_is_reins = reins;
        player->lantern_is_watch = watch;
        player->lantern_is_fan = fan;
        player->lantern_is_mirror = mirror;
        break;
    case ITEM_CANE:
    case ITEM_NONE:
    default:
        player->sword_hits = hits_left > 0 ? hits_left : PLAYER_SWORD_HITS;
        break;
    }
}

void player_try_pick_up(Player *player, const Input *input, CaneField *canes,
                        BoomerangPickup *item, FireLanternPickup *lantern)
{
    if (!input_is_held(input, BUTTON_DOWN)) {
        player->pickup_lock = false;
    }
    if (player->pickup_lock || !player->ducking ||
        !input_is_held(input, BUTTON_DOWN) || player_is_busy(player) ||
        (player->has_boomerang && player->boomerang.flying)) {
        return;
    }

    /* The nearest item he is in front of (a cane, the boomerang or the lantern). */
    const Rect box = body_rect(&player->body);
    const float middle = box.x + box.w / 2.0f;
    const int cane = canes != NULL ? canes_touching(canes, box) : -1;
    ItemKind target = ITEM_NONE;
    float nearest = 0.0f;
    const struct { ItemKind kind; bool there; float x; } candidates[] = {
        { ITEM_CANE, cane >= 0, cane >= 0 ? canes->items[cane].base.x : 0.0f },
        { ITEM_BOOMERANG, item != NULL && boomerang_pickup_touching(item, box), item != NULL ? item->base.x : 0.0f },
        { ITEM_LANTERN, lantern != NULL && fire_lantern_pickup_touching(lantern, box), lantern != NULL ? lantern->base.x : 0.0f },
    };
    for (size_t i = 0; i < sizeof candidates / sizeof candidates[0]; i++) {
        if (candidates[i].there &&
            (target == ITEM_NONE || fabsf(candidates[i].x - middle) < nearest)) {
            target = candidates[i].kind;
            nearest = fabsf(candidates[i].x - middle);
        }
    }
    if (target == ITEM_NONE) {
        return;
    }

    const bool lantern_is_cannon = lantern != NULL && lantern->cannon;      /* (put_down changes them: read them first) */
    const bool lantern_is_yoyo = lantern != NULL && lantern->yoyo;
    const bool lantern_is_bell = lantern != NULL && lantern->bell;
    const bool lantern_is_bow = lantern != NULL && lantern->bow;
    const bool lantern_is_torch = lantern != NULL && lantern->torch;
    const bool lantern_is_harpoon = lantern != NULL && lantern->harpoon;
    const bool lantern_is_shield = lantern != NULL && lantern->shield;
    const bool lantern_is_reins = lantern != NULL && lantern->reins;
    const bool lantern_is_watch = lantern != NULL && lantern->watch;
    const bool lantern_is_fan = lantern != NULL && lantern->fan;
    const bool lantern_is_mirror = lantern != NULL && lantern->mirror;

    /* Lift it out of the ground, remembering how it stood... */
    const Cane planted = target == ITEM_CANE ? canes->items[cane] : (Cane){ 0 };
    Spot spot = { 0 };
    switch (target) {
    case ITEM_BOOMERANG:
        spot = (Spot){ item->base, item->flipped, item->tilt, 0 };
        item->active = false;
        break;
    case ITEM_LANTERN:
        spot = (Spot){ lantern->base, false, 0.0f, 0 };
        lantern->active = false;
        break;
    case ITEM_CANE:
    case ITEM_NONE:
    default:
        spot = (Spot){ planted.base, planted.hook_left, planted.tilt, planted.hits_left };
        canes_take(canes, cane);
        break;
    }

    /* ...stick what is in his hand where it stood... */
    if (!put_down(player, held_item_of(player), spot, target == ITEM_CANE ? cane : -1, canes, item, lantern)) {
        switch (target) {                   /* nowhere to put it: nothing happens */
        case ITEM_BOOMERANG:
            item->active = true;
            break;
        case ITEM_LANTERN:
            lantern->active = true;
            break;
        case ITEM_CANE:
        case ITEM_NONE:
        default:
            canes->items[cane] = planted;
            break;
        }
        return;
    }

    /* ...and the other is his. */
    take_up(player, target, spot.hits_left, lantern_is_cannon, lantern_is_yoyo, lantern_is_bell, lantern_is_bow, lantern_is_torch, lantern_is_shield, lantern_is_reins, lantern_is_harpoon, lantern_is_watch, lantern_is_fan, lantern_is_mirror);
    player->pickup_lock = true;
}

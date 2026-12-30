/*
 * player_hands.[ch] - What is in his hand (see player_hands.h).
 */
#include "player/player_hands.h"

#include <math.h>
#include <stddef.h>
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
 * The items of the lantern's kind: which flag of the one lying there, and which of his, says it is that one. None set
 * is the Fire Lantern itself. A new item of the kind is a row here.
 */
static const struct { StageItem item; size_t lying; size_t held; } k_kinds[] = {
    { STAGE_ITEM_CANNON, offsetof(FireLanternPickup, cannon), offsetof(Player, lantern_is_cannon) },
    { STAGE_ITEM_YOYO, offsetof(FireLanternPickup, yoyo), offsetof(Player, lantern_is_yoyo) },
    { STAGE_ITEM_STAFF, offsetof(FireLanternPickup, bell), offsetof(Player, lantern_is_bell) },
    { STAGE_ITEM_TORCH, offsetof(FireLanternPickup, torch), offsetof(Player, lantern_is_torch) },
    { STAGE_ITEM_BOW, offsetof(FireLanternPickup, bow), offsetof(Player, lantern_is_bow) },
    { STAGE_ITEM_REINS, offsetof(FireLanternPickup, reins), offsetof(Player, lantern_is_reins) },
    { STAGE_ITEM_SHIELD, offsetof(FireLanternPickup, shield), offsetof(Player, lantern_is_shield) },
    { STAGE_ITEM_HARPOON, offsetof(FireLanternPickup, harpoon), offsetof(Player, lantern_is_harpoon) },
    { STAGE_ITEM_WATCH, offsetof(FireLanternPickup, watch), offsetof(Player, lantern_is_watch) },
    { STAGE_ITEM_FAN, offsetof(FireLanternPickup, fan), offsetof(Player, lantern_is_fan) },
    { STAGE_ITEM_MIRROR, offsetof(FireLanternPickup, mirror), offsetof(Player, lantern_is_mirror) },
};

#define KINDS (sizeof k_kinds / sizeof k_kinds[0])

StageItem player_item_lying(const FireLanternPickup *lantern)
{
    for (size_t i = 0; i < KINDS; i++) {
        if (*(const bool *)((const char *)lantern + k_kinds[i].lying)) {
            return k_kinds[i].item;
        }
    }
    return STAGE_ITEM_LANTERN;
}

int player_cane_hits(const Player *player)
{
    if (player_has_sword(player)) {
        return player->sword_hits;
    }
    const bool winding = player->snow_active && player->cane_throw && player->cane_grabbed && !player->snow_thrown;
    return winding ? player->grabbed_hits : 0;      /* taken from the ground, not yet thrown */
}

StageItem player_item(const Player *player)
{
    if (player_cane_hits(player) >= ICY_SWORD_HITS) {
        return STAGE_ITEM_ICY_SWORD;
    }
    if (player->has_lantern) {
        for (size_t i = 0; i < KINDS; i++) {
            if (*(const bool *)((const char *)player + k_kinds[i].held)) {
                return k_kinds[i].item;
            }
        }
        return STAGE_ITEM_LANTERN;
    }
    return player->has_boomerang && !player->boom_to_bag ? STAGE_ITEM_BOOMERANG : STAGE_ITEM_NONE;
}

/* Nothing in his hand, and nothing he was doing with it still going on. */
static void empty_hands(Player *player)
{
    if (player->lantern_cast) {
        player->punch_timer = 0.0f;                 /* (it would go on as a blow of the fist) */
    }
    if (player->cane_throw) {
        player->snow_active = false;
    }
    player->cane_throw = false;
    player->cane_grabbed = false;
    player->sword_hits = 0;
    player->grabbed_hits = 0;

    player->boom_active = false;
    player->boom_catch_timer = 0.0f;
    player->has_boomerang = player->boomerang.flying;
    player->boom_to_bag = player->boomerang.flying;
    if (!player->boomerang.flying) {
        memset(&player->boomerang, 0, sizeof player->boomerang);
    }

    player->has_lantern = false;
    for (size_t i = 0; i < KINDS; i++) {
        *(bool *)((char *)player + k_kinds[i].held) = false;
    }
    player->lantern_cast = false;
    player->shield_up = false;
    player->shield_dash = 0.0f;
    player->watch_pulse = 0;
    player->fan_gust = false;
    player->gliding = false;
    player->bell_ring = false;
    player->yoyo_throw = false;
    player->cannon_charging = false;
    player->cannon_charge = 0.0f;
}

void player_hold_item(Player *player, StageItem item)
{
    empty_hands(player);
    if (item == STAGE_ITEM_BOOMERANG) {
        player->has_boomerang = true;
        player->boom_to_bag = false;
    } else if (item == STAGE_ITEM_ICY_SWORD) {
        player->sword_hits = ICY_SWORD_HITS;
    } else if (item != STAGE_ITEM_NONE) {
        player->has_lantern = true;
        for (size_t i = 0; i < KINDS; i++) {
            *(bool *)((char *)player + k_kinds[i].held) = k_kinds[i].item == item;
        }
    }
}

/* What he can take by ducking. */
typedef enum Target {
    TARGET_NONE,
    TARGET_CANE,        /* a candy cane, or the Icy Sword */
    TARGET_BOOMERANG,
    TARGET_LANTERN      /* the Fire Lantern, or another of its kind */
} Target;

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

    /* The nearest item he is in front of. */
    const Rect box = body_rect(&player->body);
    const float middle = box.x + box.w / 2.0f;
    const int cane = canes != NULL ? canes_touching(canes, box) : -1;
    const struct { Target kind; bool there; Vec2 base; } candidates[] = {
        { TARGET_CANE, cane >= 0, cane >= 0 ? canes->items[cane].base : (Vec2){ 0 } },
        { TARGET_BOOMERANG, item != NULL && boomerang_pickup_touching(item, box), item != NULL ? item->base : (Vec2){ 0 } },
        { TARGET_LANTERN, lantern != NULL && fire_lantern_pickup_touching(lantern, box), lantern != NULL ? lantern->base : (Vec2){ 0 } },
    };
    Target target = TARGET_NONE;
    Vec2 spot = { 0 };
    for (size_t i = 0; i < sizeof candidates / sizeof candidates[0]; i++) {
        if (candidates[i].there && (target == TARGET_NONE || fabsf(candidates[i].base.x - middle) < fabsf(spot.x - middle))) {
            target = candidates[i].kind;
            spot = candidates[i].base;
        }
    }
    if (target == TARGET_NONE) {
        return;
    }

    /* Lift it out of the ground; a candy cane in his hand is stuck where it stood (with nowhere to put it, nothing happens). */
    const Cane lifted = target == TARGET_CANE ? canes->items[cane] : (Cane){ .hook_left = target == TARGET_BOOMERANG && item->flipped, .tilt = target == TARGET_BOOMERANG ? item->tilt : 0.0f };
    if (target == TARGET_CANE) {
        canes_take(canes, cane);
    }
    if (player_has_sword(player) && !player_sword_is_icy(player) &&
        (canes == NULL || canes_plant(canes, spot, lifted.hook_left, lifted.tilt, player->sword_hits, target == TARGET_CANE ? cane : -1) < 0)) {
        return;
    }

    if (target == TARGET_BOOMERANG) {
        item->active = false;
        player_hold_item(player, STAGE_ITEM_BOOMERANG);
    } else if (target == TARGET_LANTERN) {
        lantern->active = false;
        player_hold_item(player, player_item_lying(lantern));
    } else {
        player_hold_item(player, STAGE_ITEM_NONE);
        player->sword_hits = lifted.hits_left > 0 ? lifted.hits_left : PLAYER_SWORD_HITS;
    }
    player->pickup_lock = true;
}

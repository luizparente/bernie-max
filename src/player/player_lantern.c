/*
 * player_lantern.[ch] - The Fire Lantern in his hand: casting a fireball.
 */
#include "player/player_lantern.h"

#include <stddef.h>

#include "core/config.h"
#include "items/sunbeam.h"
#include "player/player_body.h"

Vec2 player_lantern_origin(const Player *player)
{
    const Body *body = &player->body;
    const float top = player->ducking ? PLAYER_FIST_TOP_DUCK : PLAYER_FIST_TOP_STAND;
    return (Vec2){
        /* Starts a pixel inside the fist so it leaves from it. */
        player->facing == FACING_RIGHT ? body->pos.x + body->size.x - 1.0f : body->pos.x - FIREBALL_SIZE + 1.0f,
        player_feet_y(player) - top + (PLAYER_FIST_HEIGHT - FIREBALL_SIZE) / 2.0f
    };
}

Vec2 player_lantern_hand(const Player *player)
{
    const Vec2 origin = player_lantern_origin(player);
    return (Vec2){ origin.x + FIREBALL_SIZE / 2.0f, origin.y + FIREBALL_SIZE / 2.0f };
}

/* The torch's burning patch does not hold the next throw back; any other fireball does (one at a time). */
static bool fireball_in_the_way(const Player *player, const Fireball *fireball)
{
    if (fireball == NULL) {
        return false;
    }
    return player->lantern_is_torch ? (fireball_present(fireball) && fireball->state != FIREBALL_BURN) : fireball_present(fireball);
}

static bool may_cast(const Player *player, const Fireball *fireball)
{
    return !player->climbing && !player_is_busy(player) && player->stagger_timer <= 0.0f && (player->lantern_is_watch || !fireball_in_the_way(player, fireball)) &&
           (!player->lantern_is_torch || player->torch_cooldown <= 0.0f) && (!player->lantern_is_harpoon || player->harpoon_cooldown <= 0.0f) && (!player->lantern_is_watch || player->watch_cooldown <= 0.0f) &&
           (!player->lantern_is_fan || player->fan_cooldown <= 0.0f) && (!player->lantern_is_mirror || player->mirror_cooldown <= 0.0f);
}

static void start_cast(Player *player, bool swirl)
{
    player->punch_timer = PLAYER_PUNCH_DURATION;
    player->lantern_cast = true;
    player->lantern_released = false;
    player->cannon_swirl = swirl;
}

/* The cannon: the press starts a charge, letting go fires (a swirl if it was held long enough, else a disc); anything that stops him ends it. */
static void cannon_try_cast(Player *player, const Input *input, const Fireball *fireball)
{
    const float full = player->lantern_is_mirror ? MIRROR_CHARGE_TIME : (player->lantern_is_bell ? BELL_CHARGE_TIME : (player->lantern_is_torch ? TORCH_CHARGE_TIME : (player->lantern_is_harpoon ? HARPOON_CHARGE_TIME : (player->lantern_is_watch ? WATCH_CHARGE_TIME : (player->lantern_is_fan ? FAN_CHARGE_TIME : CANNON_CHARGE_TIME)))));
    if (player->cannon_charging) {
        if (!may_cast(player, NULL)) {
            player->cannon_charging = false;
            player->cannon_charge = 0.0f;
        } else if (input_is_held(input, BUTTON_FIRE)) {
            player->cannon_charge += TICK_DT;
        } else {
            player->cannon_charging = false;
            if (may_cast(player, fireball)) {
                start_cast(player, player->cannon_charge >= full);
            }
            player->cannon_charge = 0.0f;
        }
        return;
    }
    if (input_was_pressed(input, BUTTON_FIRE) && may_cast(player, fireball)) {
        player->cannon_charging = true;
        player->cannon_charge = 0.0f;
    }
}

void player_lantern_try_cast(Player *player, const Input *input, const Fireball *fireball)
{
    player->torch_cooldown = player->torch_cooldown > TICK_DT ? player->torch_cooldown - TICK_DT : 0.0f;
    player->harpoon_cooldown = player->harpoon_cooldown > TICK_DT ? player->harpoon_cooldown - TICK_DT : 0.0f;
    player->watch_cooldown = player->watch_cooldown > TICK_DT ? player->watch_cooldown - TICK_DT : 0.0f;
    player->fan_cooldown = player->fan_cooldown > TICK_DT ? player->fan_cooldown - TICK_DT : 0.0f;
    player->mirror_cooldown = player->mirror_cooldown > TICK_DT ? player->mirror_cooldown - TICK_DT : 0.0f;
    player->mirror_aim = input_is_held(input, BUTTON_UP) ? -1 : (input_is_held(input, BUTTON_DOWN) && !player->on_ground ? 1 : 0);
    if (!player->has_lantern) {
        player->cannon_charging = false;
        player->cannon_charge = 0.0f;
    } else if (player->lantern_is_shield) {
        return;                                     /* the shield casts nothing: it is raised and dashed with (player_shield.h) */
    } else if (player->lantern_is_cannon || player->lantern_is_bell || player->lantern_is_torch || player->lantern_is_harpoon || player->lantern_is_watch || player->lantern_is_fan || player->lantern_is_mirror) {
        cannon_try_cast(player, input, fireball);
    } else if (input_was_pressed(input, BUTTON_FIRE) && may_cast(player, fireball)) {
        start_cast(player, false);
    }
}

void player_lantern_advance(Player *player, Fireball *fireball)
{
    if (!player->lantern_cast) {
        return;
    }
    if (player->punch_timer <= 0.0f) {
        player->lantern_cast = false;      /* over, or cut short */
        return;
    }
    if (!player->lantern_released && PLAYER_PUNCH_DURATION - player->punch_timer >= PLAYER_LANTERN_RELEASE) {
        player->lantern_released = true;
        if (player->lantern_is_fan) {
            player->fan_gust = true;               /* the fan snaps open and blows (game_fan.h): wide when cannon_swirl says so */
            player->fan_cooldown = FAN_COOLDOWN;
        } else if (player->lantern_is_bell) {
            player->bell_ring = true;              /* the bell rings (game_bell.h): charged when cannon_swirl says so */
        } else if (player->lantern_is_yoyo) {
            player->yoyo_throw = true;             /* the yo-yo leaves his fist (game_yoyo.h) */
        } else if (player->lantern_is_watch) {
            player->watch_pulse = player->cannon_swirl ? 2 : 1;      /* the watch opens (game_watch.h) */
            player->watch_cooldown = WATCH_COOLDOWN;
        } else if (fireball != NULL) {
            FireballKind kind = player->lantern_is_reins ? FIREBALL_LASSO : player->lantern_is_bow ? FIREBALL_ARROW : !player->lantern_is_cannon ? FIREBALL_FLAME : (player->cannon_swirl ? FIREBALL_SWIRL : FIREBALL_DISC);
            if (player->lantern_is_torch) {
                kind = player->cannon_swirl ? FIREBALL_STREAM : FIREBALL_TORCH;
                player->torch_cooldown = TORCH_COOLDOWN;
            }
            if (player->lantern_is_harpoon) {
                kind = player->cannon_swirl ? FIREBALL_HARPOON_LONG : FIREBALL_HARPOON;
                player->harpoon_cooldown = HARPOON_COOLDOWN;
            }
            if (player->lantern_is_mirror) {
                kind = player->cannon_swirl ? FIREBALL_SUNBEAM_WIDE : FIREBALL_SUNBEAM;
                player->mirror_cooldown = MIRROR_COOLDOWN;
            }
            if (fireball_launch_kind(fireball, player_lantern_origin(player), (int)player->facing, kind) && player->lantern_is_mirror) {
                sunbeam_aim(fireball, player->mirror_aim);
            }
        }
    }
}

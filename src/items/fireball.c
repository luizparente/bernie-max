/*
 * fireball.[ch] - The Fire Lantern's fireball.
 */
#include "items/fireball.h"

#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/tuning.h"
#include "items/harpoon.h"
#include "items/sunbeam.h"
#include "items/shot_break.h"
#include "player/player_punch.h"

void fireball_clear(Fireball *fireball)
{
    *fireball = (Fireball){ 0 };
}

bool fireball_present(const Fireball *fireball)
{
    return fireball->state != FIREBALL_NONE;
}

bool fireball_flying(const Fireball *fireball)
{
    return fireball->state == FIREBALL_FLYING || fireball->state == FIREBALL_BURN;
}

bool fireball_launch_kind(Fireball *fireball, Vec2 origin, int dir, FireballKind kind)
{
    const bool torch = kind == FIREBALL_TORCH || kind == FIREBALL_STREAM;
    if (fireball_present(fireball) && !(torch && fireball->state == FIREBALL_BURN)) {            /* a burning patch of the torch's does not hold the next throw back */
        return false;
    }
    const float grow = kind == FIREBALL_SWIRL ? (CANNON_SWIRL_SIZE - FIREBALL_SIZE) / 2.0f : 0.0f;
    const bool harpoon = kind == FIREBALL_HARPOON || kind == FIREBALL_HARPOON_LONG;
    const float grow_x = kind == FIREBALL_ARROW ? (BOW_ARROW_W - FIREBALL_SIZE) / 2.0f : (kind == FIREBALL_LASSO ? (REINS_LASSO_W - FIREBALL_SIZE) / 2.0f : (harpoon ? (HARPOON_W - FIREBALL_SIZE) / 2.0f : grow));      /* (a box is centred on the flame's) */
    const float grow_y = kind == FIREBALL_ARROW ? (BOW_ARROW_H - FIREBALL_SIZE) / 2.0f : (kind == FIREBALL_LASSO ? (REINS_LASSO_H - FIREBALL_SIZE) / 2.0f : (harpoon ? (HARPOON_H - FIREBALL_SIZE) / 2.0f : grow));
    *fireball = (Fireball){ .state = FIREBALL_FLYING, .kind = kind, .dir = dir < 0 ? -1 : 1, .pos = { origin.x - grow_x, origin.y - grow_y },
                            .fresh = true, .events = FIREBALL_EVENT_LAUNCHED, .start_x = origin.x, .vy = kind == FIREBALL_TORCH ? -TORCH_BALL_RISE : 0.0f };
    if (sunbeam_is(kind)) {
        sunbeam_aim(fireball, 0);                                        /* level, until the caster aims it */
    }
    if (kind == FIREBALL_STREAM && fireball->dir < 0) {
        fireball->pos.x -= TORCH_STREAM_LEN_PX - FIREBALL_SIZE;      /* the jet runs out from his fist: to the left, its box starts that much further back */
    }
    return true;
}

bool fireball_launch(Fireball *fireball, Vec2 origin, int dir)
{
    return fireball_launch_kind(fireball, origin, dir, FIREBALL_FLAME);
}

Rect fireball_rect(const Fireball *fireball)
{
    if (sunbeam_is(fireball->kind)) {
        return fireball->sun.sweep;
    }
    if (fireball->kind == FIREBALL_ARROW) {
        return (Rect){ fireball->pos.x, fireball->pos.y, BOW_ARROW_W, BOW_ARROW_H };
    }
    if (fireball->kind == FIREBALL_LASSO) {
        return (Rect){ fireball->pos.x, fireball->pos.y, REINS_LASSO_W, REINS_LASSO_H };
    }
    if (fireball->kind == FIREBALL_HARPOON || fireball->kind == FIREBALL_HARPOON_LONG) {
        return (Rect){ fireball->pos.x, fireball->pos.y, HARPOON_W, HARPOON_H };
    }
    if (fireball->kind == FIREBALL_STREAM) {
        return (Rect){ fireball->pos.x, fireball->pos.y - (TORCH_STREAM_H_PX - FIREBALL_SIZE) / 2.0f, TORCH_STREAM_LEN_PX, TORCH_STREAM_H_PX };
    }
    if (fireball->state == FIREBALL_BURN) {
        return (Rect){ fireball->pos.x + FIREBALL_SIZE / 2.0f - TORCH_BURN_W / 2.0f, fireball->pos.y + FIREBALL_SIZE - TORCH_BURN_H, TORCH_BURN_W, TORCH_BURN_H };
    }
    const float size = fireball->kind == FIREBALL_SWIRL ? CANNON_SWIRL_SIZE : FIREBALL_SIZE;
    return (Rect){ fireball->pos.x, fireball->pos.y, size, size };
}

/* Whatever it is passing through that breaks, breaks: presents, and the breakable walls. */
static void burn(Fireball *fireball, TileMap *map, DebrisPool *debris)
{
    if (player_break_tiles(map, fireball_rect(fireball), debris) > 0) {
        fireball->events |= FIREBALL_EVENT_BURNED;
    }
    if (shot_break_walls(map, fireball_rect(fireball), debris) > 0) {
        fireball->events |= FIREBALL_EVENT_SMASHED;
    }
}

void fireball_update(Fireball *fireball, TileMap *map, DebrisPool *debris, float screen_left, float screen_right)
{
    if (fireball->fresh) {
        fireball->fresh = false;            /* the launch tick: it is only shown, at his fist */
        return;
    }
    fireball->events = 0;
    if (fireball->state == FIREBALL_FLARE) {
        fireball->age += TICK_DT;
        if (fireball->age >= (sunbeam_is(fireball->kind) ? SUN_BEAM_LINGER_TIME : FIREBALL_BURST_TIME)) {
            fireball_clear(fireball);
        }
        return;
    }
    if (fireball->state == FIREBALL_BURN) {
        fireball->age += TICK_DT;
        if (fireball->age >= TORCH_BURN_TIME) {
            fireball_clear(fireball);
        }
        return;
    }
    if (fireball->state != FIREBALL_FLYING) {
        return;
    }
    if (sunbeam_is(fireball->kind)) {
        sunbeam_fly(fireball, map, debris, NULL, 0, screen_left, screen_right);      /* (the game gives it the crystals: game_fireball.c) */
        return;
    }
    if (fireball->kind == FIREBALL_HARPOON || fireball->kind == FIREBALL_HARPOON_LONG) {
        harpoon_fly(fireball, map, debris, screen_left, screen_right);
        return;
    }
    if (fireball->kind == FIREBALL_STREAM) {
        fireball->age += TICK_DT;                                         /* a jet stays where it was shot, and burns presents in it, until it is spent */
        burn(fireball, map, debris);
        if (fireball->age >= TORCH_STREAM_TIME) {
            fireball_clear(fireball);
            fireball->events = FIREBALL_EVENT_GONE;
        }
        return;
    }
    if (fireball->kind == FIREBALL_TORCH) {
        fireball->pos.x += (float)fireball->dir * TORCH_BALL_SPEED * TICK_DT;
        fireball->vy += TORCH_BALL_GRAVITY * TICK_DT;
        fireball->pos.y += fireball->vy * TICK_DT;
        fireball->age += TICK_DT;
        burn(fireball, map, debris);
        if (tilemap_rect_is_blocked(map, fireball_rect(fireball))) {
            fireball->pos.y = floorf((fireball->pos.y + FIREBALL_SIZE) / (float)TILE_SIZE) * (float)TILE_SIZE - FIREBALL_SIZE;        /* down on the floor it hit (or beside a wall, fallen to the floor at its foot) */
            while (tilemap_rect_is_blocked(map, fireball_rect(fireball)) && fireball->pos.y > 0.0f) {
                fireball->pos.y -= (float)TILE_SIZE;
            }
            fireball->state = FIREBALL_BURN;
            fireball->age = 0.0f;
            fireball->vy = 0.0f;
            fireball->events |= FIREBALL_EVENT_LANDED;
        } else if (fireball->pos.x + FIREBALL_SIZE < screen_left - FIREBALL_EXIT_MARGIN_PX || fireball->pos.x > screen_right + FIREBALL_EXIT_MARGIN_PX ||
                   fireball->pos.y > (float)SCREEN_H) {
            fireball_clear(fireball);
            fireball->events = FIREBALL_EVENT_GONE;
        }
        return;
    }

    const float speed = fireball->kind == FIREBALL_ARROW ? BOW_ARROW_SPEED : (fireball->kind == FIREBALL_LASSO ? REINS_LASSO_SPEED : FIREBALL_SPEED);
    fireball->pos.x += (float)fireball->dir * speed * TICK_DT;
    if (fireball->kind == FIREBALL_LASSO) {
        fireball->pos.y += fireball->vy * TICK_DT;                        /* climbing to a ring, if the Reins aimed it at one */
    }
    fireball->age += TICK_DT;
    /* Presents in its way are burned open and no longer in it; what is left that is solid ends it. */
    burn(fireball, map, debris);
    if (fireball->kind == FIREBALL_LASSO && fireball->age * speed >= REINS_LASSO_RANGE_PX) {
        fireball_clear(fireball);                                         /* the rope is all out: it is drawn back */
        fireball->events = FIREBALL_EVENT_GONE;
    } else if (fireball->kind == FIREBALL_DISC && fireball->bounces < CANNON_DISC_BOUNCES && tilemap_rect_is_blocked(map, fireball_rect(fireball))) {
        fireball->pos.x -= (float)fireball->dir * speed * TICK_DT;      /* back out of the wall... */
        fireball->dir = -fireball->dir;                                          /* ...and away from it */
        fireball->bounces++;
        fireball->events |= FIREBALL_EVENT_BOUNCED;
    } else if (tilemap_rect_is_blocked(map, fireball_rect(fireball))) {
        fireball->state = FIREBALL_FLARE;
        fireball->age = 0.0f;
        fireball->events |= FIREBALL_EVENT_FLARED;
    } else if (fireball->pos.x + FIREBALL_SIZE < screen_left - FIREBALL_EXIT_MARGIN_PX ||
               fireball->pos.x > screen_right + FIREBALL_EXIT_MARGIN_PX) {
        fireball_clear(fireball);
        fireball->events = FIREBALL_EVENT_GONE;
    }
}

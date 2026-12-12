/*
 * fireball.[ch] - The Fire Lantern's fireball.
 */
#include "items/fireball.h"

#include "core/config.h"
#include "core/tuning.h"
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
    return fireball->state == FIREBALL_FLYING;
}

bool fireball_launch_kind(Fireball *fireball, Vec2 origin, int dir, FireballKind kind)
{
    if (fireball_present(fireball)) {
        return false;
    }
    const float grow = kind == FIREBALL_SWIRL ? (CANNON_SWIRL_SIZE - FIREBALL_SIZE) / 2.0f : 0.0f;
    *fireball = (Fireball){ .state = FIREBALL_FLYING, .kind = kind, .dir = dir < 0 ? -1 : 1, .pos = { origin.x - grow, origin.y - grow },
                            .fresh = true, .events = FIREBALL_EVENT_LAUNCHED };
    return true;
}

bool fireball_launch(Fireball *fireball, Vec2 origin, int dir)
{
    return fireball_launch_kind(fireball, origin, dir, FIREBALL_FLAME);
}

Rect fireball_rect(const Fireball *fireball)
{
    const float size = fireball->kind == FIREBALL_SWIRL ? CANNON_SWIRL_SIZE : FIREBALL_SIZE;
    return (Rect){ fireball->pos.x, fireball->pos.y, size, size };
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
        if (fireball->age >= FIREBALL_BURST_TIME) {
            fireball_clear(fireball);
        }
        return;
    }
    if (fireball->state != FIREBALL_FLYING) {
        return;
    }

    fireball->pos.x += (float)fireball->dir * FIREBALL_SPEED * TICK_DT;
    fireball->age += TICK_DT;
    /* Presents in its way are burned open and no longer in it; what is left that is solid ends it. */
    if (fireball->kind != FIREBALL_DISC && player_break_tiles(map, fireball_rect(fireball), debris) > 0) {
        fireball->events |= FIREBALL_EVENT_BURNED;
    }
    if (fireball->kind == FIREBALL_DISC && fireball->bounces < CANNON_DISC_BOUNCES && tilemap_rect_is_blocked(map, fireball_rect(fireball))) {
        fireball->pos.x -= (float)fireball->dir * FIREBALL_SPEED * TICK_DT;      /* back out of the wall... */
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

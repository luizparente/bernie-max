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

bool fireball_launch(Fireball *fireball, Vec2 origin, int dir)
{
    if (fireball_present(fireball)) {
        return false;
    }
    *fireball = (Fireball){ FIREBALL_FLYING, dir < 0 ? -1 : 1, origin, 0.0f, true, FIREBALL_EVENT_LAUNCHED };
    return true;
}

Rect fireball_rect(const Fireball *fireball)
{
    return (Rect){ fireball->pos.x, fireball->pos.y, FIREBALL_SIZE, FIREBALL_SIZE };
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
    if (player_break_tiles(map, fireball_rect(fireball), debris) > 0) {
        fireball->events |= FIREBALL_EVENT_BURNED;
    }
    if (tilemap_rect_is_blocked(map, fireball_rect(fireball))) {
        fireball->state = FIREBALL_FLARE;
        fireball->age = 0.0f;
        fireball->events |= FIREBALL_EVENT_FLARED;
    } else if (fireball->pos.x + FIREBALL_SIZE < screen_left - FIREBALL_EXIT_MARGIN_PX ||
               fireball->pos.x > screen_right + FIREBALL_EXIT_MARGIN_PX) {
        fireball_clear(fireball);
        fireball->events = FIREBALL_EVENT_GONE;
    }
}

/*
 * sunbeam.c - The Sunlight Hand Mirror's beam (see sunbeam.h).
 */
#include "items/sunbeam.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"
#include "items/shot_break.h"
#include "player/player_punch.h"

#define STEP_PX     2.0f            /* the head is walked this far at a time */
#define DIAGONAL    0.70710678f

bool sunbeam_is(FireballKind kind)
{
    return kind == FIREBALL_SUNBEAM || kind == FIREBALL_SUNBEAM_WIDE;
}

static float thickness(const Fireball *fireball)
{
    return fireball->kind == FIREBALL_SUNBEAM_WIDE ? SUN_BEAM_WIDE_THICK_PX : SUN_BEAM_THICK_PX;
}

static Rect around(Vec2 at, float size)
{
    return (Rect){ at.x - size / 2.0f, at.y - size / 2.0f, size, size };
}

/* Grows `box` to take in `more`. */
static Rect joined(Rect box, Rect more)
{
    const float x0 = minf(box.x, more.x), y0 = minf(box.y, more.y);
    const float x1 = maxf(box.x + box.w, more.x + more.w), y1 = maxf(box.y + box.h, more.y + more.h);
    return (Rect){ x0, y0, x1 - x0, y1 - y0 };
}

void sunbeam_aim(Fireball *fireball, int up)
{
    SunTrail *trail = &fireball->sun;
    const Vec2 from = { fireball->pos.x + FIREBALL_SIZE / 2.0f, fireball->pos.y + FIREBALL_SIZE / 2.0f };
    const float along = up == 0 ? 1.0f : DIAGONAL;
    trail->way = (Vec2){ (float)fireball->dir * along, up == 0 ? 0.0f : (up < 0 ? -DIAGONAL : DIAGONAL) };
    trail->point[0] = from;
    trail->point[1] = from;
    trail->count = 2;
    trail->left = fireball->kind == FIREBALL_SUNBEAM_WIDE ? SUN_BEAM_WIDE_RANGE_PX : SUN_BEAM_RANGE_PX;
    trail->sweep = around(from, thickness(fireball));
    trail->spent = false;
}

static bool solid_at(const TileMap *map, const Rect *crystals, int count, float x, float y)
{
    if (tilemap_is_solid(map, (int)floorf(x / (float)TILE_SIZE), (int)floorf(y / (float)TILE_SIZE))) {
        return true;
    }
    for (int i = 0; i < count; i++) {
        if (x >= crystals[i].x && x < crystals[i].x + crystals[i].w && y >= crystals[i].y && y < crystals[i].y + crystals[i].h) {
            return true;
        }
    }
    return false;
}

static void flare(Fireball *fireball)
{
    fireball->state = FIREBALL_FLARE;
    fireball->age = 0.0f;
    fireball->events |= FIREBALL_EVENT_FLARED;
}

/* The head has met something at `hit`: turns it off the face it came to. False when it has no glance left. */
static bool glance(Fireball *fireball, const TileMap *map, const Rect *crystals, int count, Vec2 head, Vec2 hit)
{
    SunTrail *trail = &fireball->sun;
    if (trail->count >= SUN_BEAM_BOUNCES + 2 || fireball->bounces >= SUN_BEAM_BOUNCES) {
        return false;
    }
    const bool across = solid_at(map, crystals, count, hit.x, head.y);      /* met going across */
    const bool down = solid_at(map, crystals, count, head.x, hit.y);        /* ...or going up or down */
    if (across) {
        trail->way.x = -trail->way.x;
        fireball->dir = -fireball->dir;
    }
    if (down) {
        trail->way.y = -trail->way.y;
    }
    if (!across && !down) {                                                  /* a corner, dead on: straight back */
        trail->way.x = -trail->way.x;
        trail->way.y = -trail->way.y;
        fireball->dir = -fireball->dir;
    }
    fireball->bounces++;
    if (fireball->kind == FIREBALL_SUNBEAM) {
        trail->left -= SUN_BEAM_BOUNCE_LOSS_PX;
    }
    trail->point[trail->count - 1] = head;          /* the corner of the path... */
    trail->point[trail->count] = head;              /* ...and a new head */
    trail->count++;
    fireball->events |= FIREBALL_EVENT_BOUNCED;
    return true;
}

void sunbeam_fly(Fireball *fireball, TileMap *map, DebrisPool *debris, const Rect *crystals, int crystal_count, float screen_left, float screen_right)
{
    SunTrail *trail = &fireball->sun;
    fireball->age += TICK_DT;
    if (trail->spent) {
        flare(fireball);
        return;
    }
    Vec2 head = trail->point[trail->count - 1];
    Rect sweep = around(head, thickness(fireball));
    float run = SUN_BEAM_SPEED * TICK_DT;
    while (run > 0.0f && trail->left > 0.0f) {
        const float step = minf(minf(run, STEP_PX), trail->left);
        const Vec2 next = { head.x + trail->way.x * step, head.y + trail->way.y * step };
        run -= step;
        trail->left -= step;
        if (player_break_tiles(map, around(next, thickness(fireball)), debris) > 0) {
            fireball->events |= FIREBALL_EVENT_BURNED;
        }
        if (shot_break_walls(map, around(next, thickness(fireball)), debris) > 0) {
            fireball->events |= FIREBALL_EVENT_SMASHED;
        }
        if (solid_at(map, crystals, crystal_count, next.x, next.y)) {
            if (!glance(fireball, map, crystals, crystal_count, head, next)) {
                trail->left = 0.0f;
            }
            continue;
        }
        head = next;
        sweep = joined(sweep, around(head, thickness(fireball)));
    }
    trail->point[trail->count - 1] = head;
    trail->sweep = sweep;
    fireball->pos = (Vec2){ head.x - FIREBALL_SIZE / 2.0f, head.y - FIREBALL_SIZE / 2.0f };
    const bool gone = head.x < screen_left - FIREBALL_EXIT_MARGIN_PX || head.x > screen_right + FIREBALL_EXIT_MARGIN_PX || head.y < 0.0f || head.y > (float)SCREEN_H;
    trail->spent = trail->left <= 0.0f || gone;
}

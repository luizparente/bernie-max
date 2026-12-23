/*
 * mover.c - The Elf Workshop's moving movers (see mover.h).
 */
#include "world/mover.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "world/clock_machines.h"

#define TAU_F 6.2831853f

void movers_clear(MoverField *movers)
{
    memset(movers, 0, sizeof *movers);
}

static Vec2 position_at(const Mover *mover)
{
    if (mover->kind == MOVER_DRIVEN) {
        return mover->from;
    }
    if (mover->kind == MOVER_GEAR) {
        const float angle = TAU_F * mover->phase / mover->period - TAU_F / 4.0f;       /* 0 s = the top of the turn */
        return (Vec2){ mover->from.x + cosf(angle) * mover->radius - mover->width / 2.0f, mover->from.y + sinf(angle) * mover->radius };
    }
    const float u = 0.5f - 0.5f * cosf(TAU_F * mover->phase / mover->period);      /* 0 .. 1 .. 0 */
    return (Vec2){ mover->from.x + (mover->to.x - mover->from.x) * u, mover->from.y + (mover->to.y - mover->from.y) * u };
}

bool movers_add(MoverField *movers, MoverKind kind, Vec2 from, Vec2 to, float width, float phase)
{
    for (int i = 0; i < MAX_MOVERS; i++) {
        if (!movers->items[i].active) {
            const float period = kind == MOVER_CATWALK ? MOVER_CATWALK_PERIOD : (kind == MOVER_LIFT ? MOVER_LIFT_PERIOD : MOVER_PISTON_PERIOD);
            Mover *mover = &movers->items[i];
            *mover = (Mover){ .active = true, .kind = kind, .from = from, .to = to, .width = width, .period = period, .phase = fmodf(phase, period) };
            mover->pos = position_at(mover);
            return true;
        }
    }
    return false;
}

bool movers_add_gear(MoverField *movers, Vec2 centre, float radius, float width, float phase)
{
    for (int i = 0; i < MAX_MOVERS; i++) {
        if (!movers->items[i].active) {
            Mover *mover = &movers->items[i];
            *mover = (Mover){ .active = true, .kind = MOVER_GEAR, .from = centre, .to = centre, .width = width, .radius = radius,
                              .period = MOVER_GEAR_PERIOD, .phase = fmodf(phase, MOVER_GEAR_PERIOD) };
            mover->pos = position_at(mover);
            return true;
        }
    }
    return false;
}

void movers_update(MoverField *movers)
{
    for (int i = 0; i < MAX_MOVERS; i++) {
        Mover *mover = &movers->items[i];
        mover->events = 0;
        if (mover->active && clock_in_ring(mover_rect(mover), movers->stop_at, movers->stop_radius)) {
            mover->delta = (Vec2){ 0.0f, 0.0f };
            continue;
        }
        if (!mover->active || mover->kind == MOVER_DRIVEN) {       /* (a driven one is moved by its owner, pos and delta both) */
            continue;
        }
        const float half = mover->period / 2.0f;
        const float was = mover->phase;
        const bool before = was < half;
        mover->phase += TICK_DT;
        if (mover->phase >= mover->period) {
            mover->phase -= mover->period;
        }
        if (mover->kind == MOVER_GEAR) {
            const float step = mover->period / (float)MOVER_GEAR_TICKS_PER_TURN;
            mover->events |= (int)(was / step) != (int)(mover->phase / step) ? MOVER_EVENT_CLICK : 0;
        } else if (before != (mover->phase < half)) {
            mover->events |= MOVER_EVENT_REVERSE;
        }
        const Vec2 now = position_at(mover);
        mover->delta = (Vec2){ now.x - mover->pos.x, now.y - mover->pos.y };
        mover->pos = now;
    }
}

int movers_clear_paths(const MoverField *movers, TileMap *map)
{
    int cleared = 0;
    for (int i = 0; i < MAX_MOVERS; i++) {
        const Mover *mover = &movers->items[i];
        if (!mover->active) {
            continue;
        }
        const bool gear = mover->kind == MOVER_GEAR;
        const float x0 = gear ? mover->from.x - mover->radius : minf(mover->from.x, mover->to.x);
        const float x1 = (gear ? mover->from.x + mover->radius : maxf(mover->from.x, mover->to.x)) + mover->width;
        const float y0 = gear ? mover->from.y - mover->radius : minf(mover->from.y, mover->to.y);
        const float y1 = (gear ? mover->from.y + mover->radius : maxf(mover->from.y, mover->to.y)) + MOVER_THICK;
        for (int row = tile_first_overlapped(y0); row <= tile_last_overlapped(y1); row++) {
            for (int col = tile_first_overlapped(x0); col <= tile_last_overlapped(x1); col++) {
                const TileType tile = tilemap_get(map, col, row);
                if (tile != TILE_EMPTY && tile != TILE_LADDER) {
                    tilemap_set(map, col, row, TILE_EMPTY);
                    cleared++;
                }
            }
        }
    }
    return cleared;
}

Rect mover_rect(const Mover *mover)
{
    return (Rect){ mover->pos.x, mover->pos.y, mover->width, MOVER_THICK };
}

static bool over(const Mover *mover, Rect body)
{
    return body.x + body.w > mover->pos.x && body.x < mover->pos.x + mover->width;
}

int movers_landed_on(const MoverField *movers, Rect body, float prev_bottom)
{
    const float bottom = body.y + body.h;
    for (int i = 0; i < MAX_MOVERS; i++) {
        const Mover *mover = &movers->items[i];
        if (!mover->active || !over(mover, body)) {
            continue;
        }
        const float before = prev_bottom - (mover->pos.y - mover->delta.y);      /* his bottom against its top a tick ago: <= 0 is above it */
        const float now = bottom - mover->pos.y;
        const float reach = MOVER_THICK + MOVER_CARRY_SLACK + maxf(bottom - prev_bottom, 0.0f) + fabsf(mover->delta.y);
        if (before <= MOVER_CARRY_SLACK && now >= -MOVER_CARRY_SLACK && now <= reach) {
            return i;
        }
    }
    return -1;
}

int movers_count(const MoverField *movers)
{
    int count = 0;
    for (int i = 0; i < MAX_MOVERS; i++) {
        count += movers->items[i].active ? 1 : 0;
    }
    return count;
}

bool movers_reach_x(const MoverField *movers, float x0, float x1)
{
    for (int i = 0; i < MAX_MOVERS; i++) {
        const Mover *mover = &movers->items[i];
        if (!mover->active) {
            continue;
        }
        const float left = mover->kind == MOVER_GEAR ? mover->from.x - mover->radius - mover->width / 2.0f : minf(mover->from.x, mover->to.x);
        const float right = mover->kind == MOVER_GEAR ? mover->from.x + mover->radius + mover->width / 2.0f : maxf(mover->from.x, mover->to.x) + mover->width;
        if (x0 < right && x1 > left) {
            return true;
        }
    }
    return false;
}

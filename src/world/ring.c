/*
 * ring.[ch] - The iron rings and the swing on one (see ring.h).
 */
#include "world/ring.h"

#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/mathutil.h"

void rings_clear(RingField *field)
{
    *field = (RingField){ 0 };
}

bool rings_add(RingField *field, Vec2 pos, float post_x, float post_base_y)
{
    if (field == NULL || field->count >= MAX_RINGS) {
        return false;
    }
    field->items[field->count++] = (Ring){ pos, post_x, post_base_y };
    return true;
}

static float distance(Vec2 a, Vec2 b)
{
    return sqrtf((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y));
}

int rings_near(const RingField *field, Vec2 point)
{
    for (int i = 0; i < field->count; i++) {
        if (distance(field->items[i].pos, point) <= RING_HIT_RADIUS_PX) {
            return i;
        }
    }
    return -1;
}

int rings_ahead(const RingField *field, Vec2 hand, int dir)
{
    int best = -1;
    float best_dx = 0.0f;
    for (int i = 0; i < field->count; i++) {
        const float dx = ((float)dir) * (field->items[i].pos.x - hand.x);
        const float up = hand.y - field->items[i].pos.y;
        if (dx > 0.0f && dx <= REINS_RING_REACH_X_PX && up <= REINS_RING_REACH_UP_PX && up >= -REINS_RING_REACH_DOWN_PX && (best < 0 || dx < best_dx)) {
            best = i;
            best_dx = dx;
        }
    }
    return best;
}

bool rings_latch(RingField *field, int index, Vec2 hand, Vec2 vel)
{
    if (index < 0 || index >= field->count || field->latched) {
        return false;
    }
    const Vec2 ring = field->items[index].pos;
    field->latched = true;
    field->hooked = index;
    field->length = clampf(distance(ring, hand), RING_ROPE_MIN_PX, RING_ROPE_MAX_PX);
    field->theta = clampf(atan2f(hand.x - ring.x, hand.y - ring.y), -SWING_MAX_ANGLE, SWING_MAX_ANGLE);
    field->omega = (vel.x * cosf(field->theta) - vel.y * sinf(field->theta)) / field->length;      /* the speed along the arc: the derivative's direction is (cos, -sin) */
    field->events |= RING_EVENT_HOOKED;
    return true;
}

bool rings_swinging(const RingField *field)
{
    return field->latched;
}

Vec2 rings_hands(const RingField *field)
{
    const Vec2 ring = field->items[field->hooked].pos;
    return (Vec2){ ring.x + field->length * sinf(field->theta), ring.y + field->length * cosf(field->theta) };
}

Vec2 rings_velocity(const RingField *field)
{
    return (Vec2){ field->omega * field->length * cosf(field->theta), -field->omega * field->length * sinf(field->theta) };
}

void rings_step(RingField *field, int dir)
{
    if (!field->latched) {
        return;
    }
    float alpha = -(SWING_GRAVITY / field->length) * sinf(field->theta);
    if (dir != 0 && (float)dir * field->omega >= 0.0f) {
        alpha += (float)dir * SWING_PUMP;                                   /* he pumps the way he is going (from rest, either way) */
    }
    field->omega += alpha * TICK_DT;
    field->omega -= field->omega * SWING_DAMP * TICK_DT;
    field->theta += field->omega * TICK_DT;
    if (field->theta > SWING_MAX_ANGLE || field->theta < -SWING_MAX_ANGLE) {
        field->theta = clampf(field->theta, -SWING_MAX_ANGLE, SWING_MAX_ANGLE);
        field->omega = 0.0f;
    }
}

void rings_release(RingField *field)
{
    field->latched = false;
    field->omega = 0.0f;
    field->cooldown = SWING_HOOK_COOLDOWN;
    field->events |= RING_EVENT_RELEASED;
}

void rings_tick(RingField *field)
{
    field->events = 0;
    field->cooldown = field->cooldown > TICK_DT ? field->cooldown - TICK_DT : 0.0f;
}

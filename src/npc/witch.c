/*
 * witch.[ch] - The witch on her broom (see witch.h).
 */
#include "npc/witch.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"

#define TAU_F 6.2831853f
#define PI_F 3.14159265f
#define PATH_EASE 0.45f             /* how much faster she is at the two ends of the sky than at its middle (1 +- this) */
#define HEADING_STEP 0.01f          /* seconds either side of now the way she flies is worked out over */

static float smooth(float x)
{
    const float u = clampf(x, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

/* Her size at `u` through the pass: far, near in the middle, far again. */
static float scale_at(float u)
{
    return WITCH_SCALE_FAR + (WITCH_SCALE_NEAR - WITCH_SCALE_FAR) * powf(fmaxf(sinf(PI_F * clampf(u, 0.0f, 1.0f)), 0.0f), 1.4f);
}

/* Her middle at `u` (0 .. 1) through the pass. */
static Vec2 position_at(float u, float view_w)
{
    const float along = u + PATH_EASE / TAU_F * sinf(TAU_F * u);                            /* slower in the middle, where she is looked at */
    const float x = (view_w + WITCH_FROM_X_MARGIN) + (-WITCH_FROM_X_MARGIN - (view_w + WITCH_FROM_X_MARGIN)) * along;
    const float dip = (2.0f * u - 1.0f) * (2.0f * u - 1.0f);
    const float y = WITCH_LOW_Y - (WITCH_LOW_Y - WITCH_HIGH_Y) * dip;                       /* high, sweeping down by the plane, high again */
    /* The loop: a circle added to the way along, turned all the way round once (she pulls up and over, flying left). */
    const float turn = TAU_F * smooth((u - WITCH_LOOP_FROM) / (WITCH_LOOP_TO - WITCH_LOOP_FROM));
    const float radius = WITCH_LOOP_RADIUS * scale_at(u);
    return (Vec2){ x - radius * sinf(turn), y + radius * (cosf(turn) - 1.0f) };
}

WitchPath witch_path(float seconds, float view_w)
{
    const float u = clampf(seconds / WITCH_SECONDS, 0.0f, 1.0f);
    const float u0 = clampf((seconds - HEADING_STEP) / WITCH_SECONDS, 0.0f, 1.0f);
    const float u1 = clampf((seconds + HEADING_STEP) / WITCH_SECONDS, 0.0f, 1.0f);
    const Vec2 before = position_at(u0, view_w);
    const Vec2 after = position_at(u1, view_w);
    return (WitchPath){ position_at(u, view_w), atan2f(after.y - before.y, after.x - before.x), scale_at(u) };
}

Vec2 witch_point(const Witch *witch, float dx, float dy)
{
    const float c = cosf(witch->heading);
    const float s = sinf(witch->heading);
    /* The picture's y is flipped (she flies left, upright) and then turned by her heading. */
    return (Vec2){ witch->pos.x + witch->scale * (dx * c + dy * s), witch->pos.y + witch->scale * (dx * s - dy * c) };
}

void witch_init(Witch *witch)
{
    *witch = (Witch){ .heading = PI_F };
}

void witch_start(Witch *witch)
{
    if (witch->started) {
        return;
    }
    witch_init(witch);
    witch->started = true;
}

bool witch_flying(const Witch *witch)
{
    return witch->started && !witch->gone;
}

float witch_laugh_clock(const Witch *witch)
{
    return witch->time - WITCH_LAUGH_FROM * WITCH_SECONDS;
}

void witch_update(Witch *witch, float view_w)
{
    if (!witch_flying(witch)) {
        witch->events = 0;
        return;
    }
    const float before = witch->time;
    witch->events = before == 0.0f ? WITCH_EVENT_ENTER : 0;                         /* (her first tick) */
    witch->time += TICK_DT;

    const WitchPath path = witch_path(witch->time, view_w);
    witch->pos = path.pos;
    witch->scale = path.scale;
    /* Her heading as a turn that goes on, not an angle that wraps back round (a loop is a whole turn). */
    float step = path.heading - fmodf(witch->heading, TAU_F);
    step = step > PI_F ? step - TAU_F : (step < -PI_F ? step + TAU_F : step);
    witch->heading += step;

    if (before < 0.5f * WITCH_SECONDS && witch->time >= 0.5f * WITCH_SECONDS) {
        witch->events |= WITCH_EVENT_PASS;
    }
    /* The laugh: it comes on quickly, holds, and lets go. */
    const float clock = witch_laugh_clock(witch);
    const float length = WITCH_LAUGH_SECONDS;
    if (clock >= 0.0f && clock - TICK_DT < 0.0f) {
        witch->events |= WITCH_EVENT_LAUGH;
    }
    witch->laugh = clock < 0.0f || clock > length ? 0.0f : sqrtf(sinf(PI_F * clock / length));
    /* The "ha"s: each pulse of the heave, from the first to the last of the cackle. */
    const float beat = (clock - WITCH_HA_FROM_SECONDS) * WITCH_HA_HZ;
    const bool in_cackle = clock >= WITCH_HA_FROM_SECONDS && clock < WITCH_HA_TO_SECONDS;
    if (in_cackle && (int)floorf(beat) != (int)floorf(beat - TICK_DT * WITCH_HA_HZ)) {
        witch->events |= WITCH_EVENT_HA;
        witch->has++;
        witch->ha = 1.0f;
    }
    witch->ha = fmaxf(witch->ha - TICK_DT * WITCH_HA_HZ * 1.1f, 0.0f);

    if (witch->time >= WITCH_SECONDS) {
        witch->gone = true;
        witch->events |= WITCH_EVENT_GONE;
    }
}

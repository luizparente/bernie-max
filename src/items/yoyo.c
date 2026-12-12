/*
 * yoyo.c - The Clockwork Yo-Yo (see yoyo.h).
 */
#include "items/yoyo.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"

#define PI_F 3.14159265f

void yoyo_clear(Yoyo *yoyo)
{
    memset(yoyo, 0, sizeof *yoyo);
}

bool yoyo_throw(Yoyo *yoyo, Vec2 hand, int dir)
{
    if (yoyo->state != YOYO_HELD || yoyo->cooldown > 0.0f) {
        return false;
    }
    yoyo->state = YOYO_OUT;
    yoyo->hand = hand;
    yoyo->pos = hand;
    yoyo->dir = dir < 0 ? -1 : 1;
    yoyo->reach = 0.0f;
    yoyo->held = 0.0f;
    yoyo->events |= YOYO_EVENT_THROW;
    return true;
}

static void place(Yoyo *yoyo)
{
    if (yoyo->state == YOYO_SPIN) {
        yoyo->pos = (Vec2){ yoyo->hand.x + cosf(yoyo->angle) * yoyo->reach, yoyo->hand.y + sinf(yoyo->angle) * yoyo->reach };
    } else {
        yoyo->pos = (Vec2){ yoyo->hand.x + (float)yoyo->dir * yoyo->reach, yoyo->hand.y };
    }
}

void yoyo_update(Yoyo *yoyo, Vec2 hand, bool held)
{
    yoyo->hand = hand;
    yoyo->cooldown = maxf(yoyo->cooldown - TICK_DT, 0.0f);
    if (yoyo->state == YOYO_HELD) {
        yoyo->pos = hand;
        return;
    }
    yoyo->held = held ? yoyo->held + TICK_DT : 0.0f;
    if (yoyo->state != YOYO_SPIN && yoyo->held >= YOYO_SPIN_HOLD) {
        yoyo->state = YOYO_SPIN;
        yoyo->spin_time = 0.0f;
        yoyo->angle = yoyo->dir > 0 ? 0.0f : PI_F;
        yoyo->reach = YOYO_SPIN_RADIUS_PX;
        yoyo->events |= YOYO_EVENT_SPIN;
    }
    if (yoyo->state == YOYO_OUT) {
        yoyo->reach += YOYO_OUT_SPEED * TICK_DT;
        if (yoyo->reach >= YOYO_RANGE_PX) {
            yoyo->reach = YOYO_RANGE_PX;
            yoyo->state = YOYO_BACK;
        }
    } else if (yoyo->state == YOYO_BACK) {
        yoyo->reach -= YOYO_BACK_SPEED * TICK_DT;
        if (yoyo->reach <= 0.0f) {
            yoyo->reach = 0.0f;
            yoyo->state = YOYO_HELD;
            yoyo->cooldown = YOYO_COOLDOWN;
            yoyo->events |= YOYO_EVENT_CATCH;
        }
    } else {
        yoyo->spin_time += TICK_DT;
        yoyo->angle += (float)yoyo->dir * YOYO_SPIN_SPEED * TICK_DT;
        if (!held || yoyo->spin_time >= YOYO_SPIN_MAX_TIME) {
            yoyo->state = YOYO_BACK;                    /* let go, or it has wound down: it snaps back along the tether */
            yoyo->held = 0.0f;                          /* (a spin that wound down while he still held fire does not start again by itself) */
            yoyo->dir = yoyo->pos.x < hand.x ? -1 : 1;
        }
    }
    place(yoyo);
}

bool yoyo_striking(const Yoyo *yoyo)
{
    return yoyo->state != YOYO_HELD;
}

Rect yoyo_rect(const Yoyo *yoyo)
{
    return (Rect){ yoyo->pos.x - YOYO_SIZE / 2.0f, yoyo->pos.y - YOYO_SIZE / 2.0f, YOYO_SIZE, YOYO_SIZE };
}

int yoyo_direction(const Yoyo *yoyo)
{
    return yoyo->state == YOYO_BACK ? -yoyo->dir : yoyo->dir;
}

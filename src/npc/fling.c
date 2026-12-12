/*
 * fling.c - How a struck creature leaves the screen (see fling.h).
 */
#include "npc/fling.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"

Vec2 fling_launch(float centre_x, int dir, FlingScreen screen)
{
    const int toward = dir < 0 ? -1 : 1;
    const float flight = 2.0f * FLING_SPEED_Y / FLING_GRAVITY;          /* seconds to come back down to the height it left from */
    float range = FLING_DEFAULT_RANGE_PX;
    if (screen.right > screen.left) {
        const float edge = toward > 0 ? screen.right : screen.left;
        range = maxf((edge - centre_x) * (float)toward + FLING_MARGIN_PX, FLING_MIN_RANGE_PX);
    }
    return (Vec2){ (float)toward * range / flight, -FLING_SPEED_Y };
}

bool fling_step(Body *body, float *timer, FlingScreen screen)
{
    *timer += TICK_DT;
    body->vel.y = minf(body->vel.y + FLING_GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    body->pos.x += body->vel.x * TICK_DT;
    body->pos.y += body->vel.y * TICK_DT;
    const float centre = body->pos.x + body->size.x / 2.0f;
    const bool known = screen.right > screen.left;
    const bool left_screen = known && (centre < screen.left - body->size.x || centre > screen.right + body->size.x);
    const bool fallen = screen.bottom > 0.0f && body->pos.y > screen.bottom + body->size.y;
    const bool no_screen_done = !known && *timer >= 2.0f * FLING_SPEED_Y / FLING_GRAVITY;           /* with no screen to leave it flies the one arc, as a penguin does */
    return !(left_screen || fallen || no_screen_done || *timer > FLING_MAX_TIME);
}

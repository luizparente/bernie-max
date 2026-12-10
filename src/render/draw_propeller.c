/*
 * draw_propeller.[ch] - The biplane's propeller (see draw_propeller.h).
 */
#include "render/draw_propeller.h"

#include <math.h>
#include <stdlib.h>

#include "render/draw_util.h"
#include "render/paint.h"
#include "world/plane.h"

#define DISC_RX          3.8f        /* the disc's half thickness across the plane's nose (it is turned a little towards us)... */
#define DISC_RY          11.5f       /* ...and its half height: the blade's reach */
#define PROP_TIP         0xffd23f    /* the yellow warning tips */
#define PROP_BLUR        0xd2dcee
#define PROP_RIM         0xf4f8ff
#define PROP_STREAK      0x7d869a    /* the crisp blade, darker than the blur it swings through */
#define PROP_RUN_FLICKER 30.0f       /* dither phases per second once it runs */
#define PROP_SWING_HZ    3.7f        /* the crisp blade's apparent swing, per second (slower than the real spin: it aliases) */
#define SPINNER_RX       3.2f        /* the red spinner shows through the middle of the blur: its own half width and height */
#define SPINNER_RY       4.6f
#define PROP_TIP_SHARE   0.78f       /* from this share of the reach outwards the blur is the yellow tips */

float propeller_blade_reach(float time)
{
    return (float)PROPELLER_REACH * fabsf(cosf(6.2831853f * PROP_SWING_HZ * time));
}

/* The screen pixel a point `(u, v)` of the level propeller (u across the plane's nose, v along the blade) falls on for tilt `step`. */
static void put(SDL_Renderer *renderer, uint32_t rgb, int hub_x, int hub_y, int step, float u, float v)
{
    const Vec2 turned = plane_turn(step, u, v);
    fill_square(renderer, rgb, hub_x + to_pixel(turned.x), hub_y + to_pixel(turned.y), 1);
}

static void draw_blur(SDL_Renderer *renderer, int hub_x, int hub_y, float time, int step)
{
    const int phase = (int)(time * PROP_RUN_FLICKER);
    const int box = PROPELLER_REACH + 4;
    for (int py = hub_y - box; py <= hub_y + box; py++) {
        for (int px = hub_x - box; px <= hub_x + box; px++) {
            const Vec2 at = plane_turn(-step, (float)(px - hub_x), (float)(py - hub_y));      /* back into the level propeller's own axes */
            const float e = (at.x / DISC_RX) * (at.x / DISC_RX) + (at.y / DISC_RY) * (at.y / DISC_RY);
            if (e > 1.0f) {
                continue;
            }
            if ((at.x / SPINNER_RX) * (at.x / SPINNER_RX) + (at.y / SPINNER_RY) * (at.y / SPINNER_RY) < 1.0f) {
                continue;                                    /* the blades turn behind the spinner */
            }
            const float along = fabsf(at.y) / DISC_RY;
            const bool tip = along > PROP_TIP_SHARE;
            const bool rim = e > 0.68f;
            const int density = tip ? 12 : (rim ? 14 : 17 - (int)(5.0f * along));            /* a veil, dense by the hub, thinning outwards */
            if (bayer4(px + phase, py + 2 * phase) >= density) {
                continue;
            }
            uint32_t rgb = PROP_BLUR;
            if (tip) {
                rgb = PROP_TIP;
            } else if (rim) {
                rgb = PROP_RIM;
            }
            fill_square(renderer, rgb, px, py, 1);
        }
    }
    /* The crisp blade, swinging through the blur: a line along the axis from tip to tip that shortens and grows. */
    const int reach = (int)floorf(propeller_blade_reach(time) + 0.5f);
    for (int k = -reach; k <= reach; k++) {
        if ((float)abs(k) < SPINNER_RY) {
            continue;                                        /* (behind the spinner) */
        }
        put(renderer, abs(k) > reach - 2 && reach > 4 ? PROP_TIP : PROP_STREAK, hub_x, hub_y, step, 0.0f, (float)k);
    }
}

void draw_propeller(SDL_Renderer *renderer, int hub_x, int hub_y, float time, int step)
{
    draw_blur(renderer, hub_x, hub_y, time, step);
}

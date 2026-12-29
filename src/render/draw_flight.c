/*
 * draw_flight.[ch] - The red biplane Bernie flies (see draw_flight.h).
 */
#include "render/draw_flight.h"

#include <math.h>

#include "core/mathutil.h"
#include "core/rng.h"
#include "render/draw_plane_trim.h"
#include "render/draw_plane_tumble.h"
#include "render/draw_propeller.h"
#include "render/draw_scarf.h"
#include "render/draw_hat.h"
#include "render/draw_tuft.h"
#include "render/draw_util.h"
#include "render/sprite_biplane.h"
#include "world/plane.h"

#define SHUDDER_RATE        50.0f   /* engine beats a second the airframe is shaken at */
#define WHEEL_SPIN_IDLE      3.0f   /* turns a second of the wheel in still air... */
#define WHEEL_SPIN_PER_SPEED 6.0f   /* ...and more at full throttle */

int flight_shudder(float time, float thrust)
{
    const uint32_t beat = rng_hash((uint32_t)(time * SHUDDER_RATE));
    const int chance = 18 + (int)(thrust * 60.0f);                 /* percent of the beats that shake it: a mutter at idle, a rattle under power */
    return (int)(beat % 100u) < chance ? 1 : 0;
}

void draw_flight(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const Fx *fx, int origin_x, float time)
{
    const Plane *plane = &game->plane;
    if (!plane_visible(plane) || plane_blink_off(plane)) {          /* thrown out of the screen, or a blink of coming back */
        return;
    }
    const int step = plane_pitch_step(plane);
    const float throttle = plane_throttle(plane);
    const int shake = flight_shudder(time, fabsf(throttle));
    const int mx = origin_x + to_pixel(plane->pos.x);
    const int my = to_pixel(plane->pos.y) + shake;

    /* Bernie: his head where the tilt puts the neck, blinking and breathing like the standing one. */
    const Vec2 neck = plane_neck(plane);
    const PlayerFrame frame = fx->bernie.frame;
    const bool blink = frame == PF_IDLE_BLINK_0 || frame == PF_IDLE_BLINK_1;
    const bool breath = frame == PF_IDLE_1 || frame == PF_IDLE_BLINK_1;
    const int head_x = origin_x + to_pixel(neck.x) - 7;
    const int head_y = to_pixel(neck.y) + shake - 12;
    const Hat hat = outfit_hat(&sheet->outfit);
    if (plane->state == PLANE_KNOCKED) {
        /* Thrown: his head turns with the plane, the tuft left out of it, and the dead plane tumbles over it; the scarf streams on. */
        const float degrees = plane_angle_degrees(plane);
        draw_sprite_turned(renderer, sheet, SPRITE_BERNIE_HEAD, head_x, head_y, degrees);
        if (hat != HAT_NONE) {
            draw_hat_on_turned(renderer, sheet, hat, head_x, head_y, degrees);
        }
        draw_plane_tumble(renderer, mx, my, degrees);
        draw_scarf(renderer, &fx->bernie, &sheet->outfit, origin_x, SCARF_NODES);
        return;
    }
    draw_sprite(renderer, sheet, blink ? SPRITE_BERNIE_HEAD_BLINK : SPRITE_BERNIE_HEAD, head_x, head_y + (breath ? 1 : 0), false);
    if (hat != HAT_NONE) {
        draw_hat_on(renderer, sheet, hat, HAT_SIDE, head_x, head_y + (breath ? 1 : 0));
    } else {
        draw_tuft(renderer, &fx->bernie, false, head_x - 6, head_y);
    }

    /* The plane over his neck. */
    draw_sprite(renderer, sheet, sprite_biplane(step), mx - BIPLANE_MIDDLE_X, my - BIPLANE_MIDDLE_Y, false);

    draw_plane_trim(renderer, step, mx, my, time, time * (WHEEL_SPIN_IDLE + WHEEL_SPIN_PER_SPEED * fmaxf(throttle, 0.0f)));
    const Vec2 hub = plane_turn(step, BIPLANE_HUB_DX, BIPLANE_HUB_DY);
    draw_propeller(renderer, mx + to_pixel(hub.x), my + to_pixel(hub.y), time, step);

    /* His scarf, blowing back over the body. */
    draw_scarf(renderer, &fx->bernie, &sheet->outfit, origin_x, SCARF_NODES);
}

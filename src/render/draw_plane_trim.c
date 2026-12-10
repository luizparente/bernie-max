/*
 * draw_plane_trim.[ch] - The wheel hub and the cowl's gleam (see draw_plane_trim.h).
 */
#include "render/draw_plane_trim.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/sprite_biplane.h"
#include "world/plane.h"

#define WHEEL_LIGHT         0xeafaff
#define WHEEL_DARK          0x211e28
#define GLEAM_EVERY          2.6f   /* seconds between gleams sliding over the gold cowling... */
#define GLEAM_SWEEP          0.5f   /* ...each taking this long */
#define GLEAM_FROM_DX       23.0f   /* from the plane's middle: the cowl's left edge... */
#define GLEAM_SPAN_DX       13.0f   /* ...and how far across it the gleam travels */
#define GLEAM_DY            -8.0f   /* its top, a little under the cowl's top edge */
#define GLEAM_LENGTH         6      /* px tall, leaning back as it goes down */
#define GLEAM_LIGHT         0xfff6c8

/* A pale slanted streak that slides across the gold cowling every few seconds, riding the tilt of the plane. */
static void draw_cowl_gleam(SDL_Renderer *renderer, int step, int mx, int my, float time)
{
    const float phase = fmodf(time, GLEAM_EVERY);
    if (phase >= GLEAM_SWEEP) {
        return;
    }
    const float across = GLEAM_FROM_DX + GLEAM_SPAN_DX * phase / GLEAM_SWEEP;
    for (int j = 0; j < GLEAM_LENGTH; j++) {
        const Vec2 at = plane_turn(step, across - 0.5f * (float)j, GLEAM_DY + (float)j);
        fill_square(renderer, GLEAM_LIGHT, mx + to_pixel(at.x), my + to_pixel(at.y), 1);
    }
}

/* The two dots of the wheel's hub, turning: one bright, one dark, either side of the centre. */
static void draw_wheel_spin(SDL_Renderer *renderer, int cx, int cy, float turns)
{
    const float angle = turns * 6.2831853f;
    const int dx = (int)lroundf(cosf(angle) * 1.4f);
    const int dy = (int)lroundf(sinf(angle) * 1.4f);
    fill_square(renderer, WHEEL_DARK, cx - dx, cy - dy, 1);
    fill_square(renderer, WHEEL_LIGHT, cx + dx, cy + dy, 1);
}

void draw_plane_trim(SDL_Renderer *renderer, int step, int mx, int my, float time, float wheel_turns)
{
    const Vec2 wheel = plane_turn(step, BIPLANE_WHEEL_DX, BIPLANE_WHEEL_DY);
    draw_wheel_spin(renderer, mx + to_pixel(wheel.x), my + to_pixel(wheel.y), wheel_turns);
    draw_cowl_gleam(renderer, step, mx, my, time);
}

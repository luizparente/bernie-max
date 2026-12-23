/*
 * draw_watch_pulse.[ch] - The time pulse (see draw_watch_pulse.h).
 */
#include "render/draw_watch_pulse.h"

#include <math.h>

#include "render/draw_util.h"
#include "render/paint.h"
#include "render/text.h"

#define TAU_F     6.28318531f
#define RING_HI   0xfffbe0
#define RING_LIT  0xffd860
#define RING_DIM  0xc88a20
#define TIME_BLUE 0x6aa8ff
#define TIME_PALE 0xbfe0ff
#define EDGE_DASHES 48
#define BLINK_RATE  10.0f

static const int k_radius[2][WATCH_PULSE_FRAMES] = { { 11, 24, 38, 52, 64 }, { 16, 36, 57, 78, 96 } };
static const int k_weave[WATCH_PULSE_FRAMES] = { 8, 6, 5, 3, 2 };      /* of 16: the blue inside */
static const int k_solid[WATCH_PULSE_FRAMES] = { 16, 16, 16, 11, 6 };  /* of 16: the ring itself, breaking up as it fades */

static void dot(SDL_Renderer *renderer, uint32_t rgb, int x, int y, int level)
{
    if (bayer4(x, y) < level) {
        fill_square(renderer, rgb, x, y, 1);
    }
}

static void spoke(SDL_Renderer *renderer, int cx, int cy, float angle, int from, int to, uint32_t rgb, int level)
{
    for (int r = from; r <= to; r++) {
        dot(renderer, rgb, cx + (int)lroundf(sinf(angle) * (float)r), cy - (int)lroundf(cosf(angle) * (float)r), level);
    }
}

void draw_watch_pulse_at(SDL_Renderer *renderer, int cx, int cy, int frame, bool wide)
{
    const int f = frame < 0 ? 0 : (frame >= WATCH_PULSE_FRAMES ? WATCH_PULSE_FRAMES - 1 : frame);
    const int radius = k_radius[wide ? 1 : 0][f];
    const int thick = wide ? 3 : 2;
    const float inner = (float)radius * 0.5f;
    for (int y = -radius - 2; y <= radius + 2; y++) {
        for (int x = -radius - 2; x <= radius + 2; x++) {
            const float d = sqrtf((float)(x * x + y * y));
            const int px = cx + x;
            const int py = cy + y;
            if (d > (float)radius + 2.0f) {
                continue;
            }
            if (d > (float)radius) {
                dot(renderer, TIME_BLUE, px, py, k_solid[f] / 2);
            } else if (d > (float)(radius - thick)) {
                dot(renderer, x - y > 0 ? RING_LIT : RING_DIM, px, py, k_solid[f]);
            } else if (d > (float)(radius - thick - 1)) {
                dot(renderer, RING_HI, px, py, k_solid[f]);
            } else if (d > inner) {
                const float u = (d - inner) / ((float)radius - inner);
                dot(renderer, u > 0.7f ? TIME_PALE : TIME_BLUE, px, py, (int)(u * (float)k_weave[f] + 0.5f));
            }
        }
    }
    if (wide) {                                                 /* the charged pulse carries a second ring */
        for (int i = 0; i < 360; i++) {
            const float a = TAU_F * (float)i / 360.0f;
            const float r = (float)radius * 0.78f;
            dot(renderer, RING_LIT, cx + (int)lroundf(sinf(a) * r), cy - (int)lroundf(cosf(a) * r), k_solid[f] * 3 / 4);
        }
    }
    for (int k = 0; k < 12; k++) {                              /* the minutes: ticks just inside the ring */
        const float a = TAU_F * (float)k / 12.0f;
        if (radius >= 20) {
            spoke(renderer, cx, cy, a, radius - (k % 3 == 0 ? 8 : 6), radius - 3, k % 3 == 0 ? RING_HI : RING_LIT, k_solid[f]);
        }
    }
    if (f >= 2 && f <= 3) {                                     /* fading clock-face marks, once the ring is wide of him */
        static const char *const k_numeral[4] = { "XII", "III", "VI", "IX" };
        const TextStyle style = text_style_plain(0x3a2408, f < 3 ? 0xffe9a0 : 0xc8a860, f < 3 ? 0xfffbe0 : 0xd8c080);
        const int at = radius - (f == 2 ? 13 : 15);
        for (int k = 0; k < 4; k++) {
            const float a = TAU_F * (float)k / 4.0f;
            text_draw(renderer, k_numeral[k], cx + (int)lroundf(sinf(a) * (float)at) - text_width(k_numeral[k], 1) / 2,
                      cy - (int)lroundf(cosf(a) * (float)at) - 3, 1, &style);
        }
    }
    if (f < 3) {                                                /* the ghost hands, running backwards */
        const float a = -(float)f * 0.9f;
        spoke(renderer, cx, cy, a, 3, radius * 2 / 3, RING_HI, 10 - f * 3);
        spoke(renderer, cx, cy, a * 0.3f - 2.1f, 3, radius * 2 / 5, TIME_PALE, 12 - f * 3);
    }
}

/* After the pulse, while time is still stopped: the ring's edge stays where it reached, a broken line standing still as everything in it does, and blinks in its last second. */
static void draw_stopped_edge(SDL_Renderer *renderer, int cx, int cy, int radius, float left)
{
    if (left < 1.0f && ((int)(left * BLINK_RATE) & 1) != 0) {
        return;
    }
    for (int k = 0; k < EDGE_DASHES; k++) {
        const float a = TAU_F * ((float)k / (float)EDGE_DASHES);
        const int x = cx + (int)lroundf(sinf(a) * (float)radius);
        const int y = cy - (int)lroundf(cosf(a) * (float)radius);
        fill_square(renderer, k % 3 == 0 ? RING_LIT : TIME_PALE, x, y, 1);
        fill_square(renderer, TIME_BLUE, x + 1, y + 1, 1);
    }
}

void draw_watch_pulse(SDL_Renderer *renderer, const Game *game, int origin_x)
{
    const Clocktower *tower = &game->clocktower;
    if (tower->pulse <= 0.0f) {
        return;
    }
    if (tower->pulse >= (float)WATCH_PULSE_FRAMES * WATCH_PULSE_FRAME_TIME) {
        if (tower->stop_left > 0.0f) {
            draw_stopped_edge(renderer, origin_x + to_pixel(tower->pulse_at.x), to_pixel(tower->pulse_at.y),
                           k_radius[tower->pulse_wide ? 1 : 0][WATCH_PULSE_FRAMES - 1], tower->stop_left);
        }
        return;
    }
    draw_watch_pulse_at(renderer, origin_x + to_pixel(tower->pulse_at.x), to_pixel(tower->pulse_at.y), (int)(tower->pulse / WATCH_PULSE_FRAME_TIME), tower->pulse_wide);
}

/*
 * draw_clocktower_peek.[ch] - The tower seen from outside (see draw_clocktower_peek.h). Everything is placed by its height `h` over the floor and its column `x` from the middle.
 */
#include "render/draw_clocktower_peek.h"

#include <math.h>

#include "render/clock_art.h"
#include "render/clock_paint.h"
#include "render/draw_util.h"
#include "render/lighting.h"
#include "render/shape_canvas.h"
#include "render/text.h"

#define MIDDLE_H   44                       /* the canvas's middle stands this high */
#define TAU_F      6.28318531f
#define NAME       "CLOCKTOWER"

/* Canvas row of a height over the floor: h 0 is the bottom row. */
#define ROW(h)     (MIDDLE_H - 1 - (h))

static void block(int x0, int x1, int h0, int h1, ClockMetal metal, int depth, int group)
{
    clock_box((float)x0, (float)ROW(h1), (float)x1, (float)ROW(h0) + 1.0f, metal, depth, group);
}

/* A pixel at (x, h). */
static void spot(int x, int h, ClockMetal metal, int tone, int depth, int group)
{
    clock_dot((float)x, (float)ROW(h), metal, tone, depth, group);
}

static void courses(int x0, int x1, int h0, int h1, int depth, int group)
{
    for (int h = h0 + 1; h < h1 - 1; h++) {
        for (int x = x0 + 1; x < x1 - 1; x++) {
            if ((h - h0) % 6 == 5) {
                spot(x, h, METAL_STONE, TONE_SHADE, depth, group);
            } else if ((x + 64 + ((h - h0) / 6) % 2 * 5) % 11 == 0) {
                spot(x, h, METAL_STONE, TONE_SHADE, depth, group);
            }
        }
    }
}

static void cog(float cx, float h, float r, float turn, int depth, int group)
{
    const float y = (float)ROW(0) - h;
    for (int k = 0; k < 8; k++) {
        const float a = turn + TAU_F * (float)k / 8.0f;
        clock_disc(cx + cosf(a) * r, y + sinf(a) * r, 1.2f, METAL_GOLD, depth, group);
    }
    clock_disc(cx, y, r, METAL_GOLD, depth, group);
    clock_disc(cx, y, 1.3f, METAL_WALNUT, depth - 1, group);
}

static void door(float time)
{
    for (int h = 6; h <= 38; h++) {                             /* the arch: brass frame, amber dark within */
        for (int x = -15; x <= 15; x++) {
            const float dy = h > 24 ? (float)(h - 24) : 0.0f;
            const float d = sqrtf((float)(x * x) + dy * dy);
            if (d > 14.5f) {
                continue;
            }
            if (d > 11.0f) {
                spot(x, h, METAL_BRASS, d > 13.4f ? TONE_SHADE : (x > 0 ? TONE_LIT : TONE_MID), 3, 7);
            } else {
                const int glow = d > 7.5f ? TONE_DEEP : (h < 16 ? TONE_MID : TONE_SHADE);
                spot(x, h, d > 9.0f ? METAL_WALNUT : METAL_BRONZE, glow, 3, 7);
            }
        }
    }
    cog(-3.0f, 27.0f, 4.5f, time * 1.4f, 2, 8);
    cog(5.0f, 22.0f, 3.5f, -time * 1.8f, 2, 9);
}

static void face(float time)
{
    const float y = (float)ROW(55);
    clock_disc(0.0f, y, 13.5f, METAL_GOLD, 2, 10);
    clock_disc(0.0f, y, 11.0f, METAL_CREAM, 1, 11);
    for (int k = 0; k < 12; k++) {
        const float a = TAU_F * (float)k / 12.0f;
        clock_dot(floorf(sinf(a) * 9.2f), floorf(y - cosf(a) * 9.2f), METAL_WALNUT, k % 3 == 0 ? TONE_DEEP : TONE_MID, 0, 11);
        if (k % 3 == 0) {
            clock_dot(floorf(sinf(a) * 8.0f), floorf(y - cosf(a) * 8.0f), METAL_WALNUT, TONE_DEEP, 0, 11);
        }
    }
    const float strain = fmodf(time, 1.0f) < 0.08f ? 0.06f : 0.0f;          /* the jammed minute hand kicks and falls back */
    const float minute = -TAU_F * 2.0f / 60.0f + strain;                   /* two minutes to midnight */
    clock_bar(0.0f, y, sinf(minute) * 8.5f, y - cosf(minute) * 8.5f, 2.0f, 1.0f, METAL_BLUED, -1, 12);
    clock_bar(0.0f, y, sinf(-0.5f) * 5.5f, y - cosf(-0.5f) * 5.5f, 2.6f, 1.4f, METAL_BLUED, -1, 12);
    clock_disc(0.0f, y, 1.6f, METAL_GOLD, -2, 13);
}

static void tower(float time)
{
    block(-33, 33, 0, 6, METAL_STONE, 4, 1);                    /* the plinth */
    block(-25, 25, 6, 42, METAL_STONE, 5, 2);                   /* the body */
    courses(-25, 25, 6, 42, 5, 2);
    for (int side = -1; side <= 1; side += 2) {                 /* buttresses, each with a brass pinnacle */
        const int x = side * 29;
        block(x - 4, x + 4, 4, 40, METAL_STONE, 3, 3);
        courses(x - 4, x + 4, 4, 40, 3, 3);
        block(x - 5, x + 5, 40, 43, METAL_BRASS, 2, 4);
        clock_bar((float)x, (float)ROW(43), (float)x, (float)ROW(54), 6.0f, 1.0f, METAL_TEAL, 3, 5);
        clock_disc((float)x, (float)ROW(55), 1.8f, METAL_GOLD, 2, 4);
        spot(x, 26, METAL_GOLD, TONE_LIT, 2, 3);                /* a slit window, lit */
        block(x - 1, x + 1, 19, 26, METAL_GOLD, 2, 6);
    }
    block(-28, 28, 41, 45, METAL_BRASS, 2, 4);                  /* the cornice */
    block(-19, 19, 45, 67, METAL_STONE, 4, 2);                  /* the clock stage */
    courses(-19, 19, 45, 67, 4, 2);
    block(-23, 23, 68, 71, METAL_BRASS, 2, 4);
    for (int h = 71; h <= 83; h++) {                            /* the roof: verdigris copper */
        const int half = 21 - (h - 71) * 20 / 12;
        for (int x = -half; x <= half; x++) {
            const int tone = x > half - 3 ? TONE_LIT : (x < -half + 3 ? TONE_DEEP : ((x + 40) % 6 == 0 ? TONE_SHADE : TONE_MID));
            spot(x, h, METAL_TEAL, tone, 3, 14);
        }
    }
    for (int h = 71; h <= 76; h++) {                            /* snow lying on its lower slopes, dripping over the eaves */
        const int half = 21 - (h - 71) * 20 / 12;
        for (int x = -half; x <= half; x++) {
            const int edge = 71 + 2 + (int)(2.0f * sinf((float)x * 0.55f)) + (x > 8 || x < -10 ? 2 : 0);
            if (h <= edge) {
                spot(x, h, METAL_SNOW, h == edge ? TONE_GLINT : (x > 6 ? TONE_LIT : TONE_MID), 1, 15);
            }
        }
    }
    static const int k_drip[5] = { -19, -11, -2, 9, 17 };
    for (int i = 0; i < 5; i++) {
        for (int h = 70; h >= 69 - i % 3; h--) {
            spot(k_drip[i], h, METAL_SNOW, TONE_LIT, 0, 15);
        }
    }
    clock_disc(0.0f, (float)ROW(84), 2.0f, METAL_GOLD, 2, 16);  /* the finial */
    spot(0, 87, METAL_GOLD, TONE_GLINT, 1, 16);
    spot(0, 86, METAL_GOLD, TONE_LIT, 1, 16);
    for (int x = -32; x <= 31; x++) {                           /* snow on the plinth's shoulders */
        if (x < -17 || x > 16) {
            spot(x, 6, METAL_SNOW, TONE_GLINT, 0, 17);
            if (x % 3 != 0) {
                spot(x, 5, METAL_SNOW, TONE_MID, 0, 17);
            }
        }
    }
    face(time);
    door(time);
}

static void sign(SDL_Renderer *renderer, int mid, int floor_y)
{
    const int tw = text_width(NAME, 1);
    const int w = tw + 6;
    const int x0 = mid - w / 2;
    const int y = floor_y - 17;
    for (int side = 0; side < 2; side++) {                      /* two brass posts */
        const int px = side == 0 ? x0 + 2 : x0 + w - 6;
        fill_square(renderer, CLOCK_INK, px, y + 10, 4);
        for (int row = y + 9; row < floor_y; row++) {
            fill_row(renderer, px, row, 4, CLOCK_INK);
            fill_square(renderer, 0x8e581a, px + 1, row, 1);
            fill_square(renderer, 0xf4c652, px + 2, row, 1);
        }
    }
    for (int row = -1; row <= 10; row++) {                      /* the plate: walnut in a brass edge */
        fill_row(renderer, x0 - 1, y + row, w + 2, CLOCK_INK);
    }
    for (int row = 0; row < 10; row++) {
        fill_row(renderer, x0, y + row, w, row == 0 ? 0xfff4bc : (row == 9 ? 0x8e581a : 0x34180c));
        fill_square(renderer, 0xca8c28, x0, y + row, 1);
        fill_square(renderer, 0xf4c652, x0 + w - 1, y + row, 1);
    }
    fill_row(renderer, x0 + 2, y - 3, w - 5, 0xffffff);         /* snow along its top */
    fill_row(renderer, x0 + 1, y - 2, w - 2, 0xd8ecf8);
    const TextStyle style = text_style_plain(0x1c0e0a, 0xf4c652, 0xfff4bc);
    text_draw(renderer, NAME, mid - tw / 2, y + 2, 1, &style);
}

void draw_clocktower_peek(SDL_Renderer *renderer, const SpriteSheet *sheet, int left_x, int floor_y, float time)
{
    const int mid = left_x + CLOCKTOWER_PEEK_WIDTH / 2;
    shape_begin(MIDDLE_H + 2);
    tower(time);
    shape_end(renderer, mid, floor_y - MIDDLE_H, CLOCK_INK, CLOCK_RIM);
    sign(renderer, mid, floor_y);
    lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, mid, floor_y - 55, 70 + (int)(8.0f * sinf(time * 1.5f)));
    lighting_glow(renderer, &sheet->lighting, GLOW_WARM, mid, floor_y - 24, 90);
}

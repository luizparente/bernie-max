/*
 * clock_paint.[ch] - The tower's brush (see clock_paint.h).
 */
#include "render/clock_paint.h"

#include <math.h>

#include "render/draw_util.h"
#include "render/shape_canvas.h"

static const uint32_t k_metals[METAL_COUNT][TONE_COUNT] = {
    { 0xfff4bc, 0xf4c652, 0xca8c28, 0x8e581a, 0x502e0e },      /* brass */
    { 0xfffcdc, 0xffdc66, 0xe6a620, 0xa86c10, 0x623a08 },      /* gold */
    { 0xf6c891, 0xd28a54, 0xa25e34, 0x6e3a22, 0x421e14 },      /* bronze */
    { 0xf4f8ff, 0xc3cbdc, 0x8b93ab, 0x596079, 0x31364b },      /* steel */
    { 0xbfe0ff, 0x5a8ee0, 0x335cb0, 0x223a7a, 0x141f48 },      /* blued steel */
    { 0xbcc0d0, 0x8d8fa4, 0x66667c, 0x454358, 0x2a2838 },      /* iron */
    { 0xd69a64, 0xac6c3a, 0x824a26, 0x582e18, 0x34180c },      /* walnut */
    { 0xccfff0, 0x66d4bc, 0x30a291, 0x197064, 0x0c423e },      /* teal */
    { 0xff9a84, 0xe4483a, 0xb42028, 0x7c101e, 0x480812 },      /* crimson */
    { 0xfffdf0, 0xf8ebc8, 0xdcc394, 0xae9066, 0x74583e },      /* cream enamel */
    { 0xfaf2dc, 0xcec2ac, 0x9a9092, 0x675c78, 0x423656 },      /* the tower's stone */
    { 0xffffff, 0xf0f8ff, 0xd8ecf8, 0xa8c4e4, 0x7090c0 },      /* snow */
};

uint32_t clock_tone(ClockMetal metal, int tone)
{
    const int m = (int)metal < 0 || metal >= METAL_COUNT ? 0 : (int)metal;
    const int t = tone < 0 ? 0 : (tone >= TONE_COUNT ? TONE_COUNT - 1 : tone);
    return k_metals[m][t];
}

bool clock_in_disc(float x, float y, const void *shape)
{
    const ClockDisc *d = shape;
    return (x - d->x) * (x - d->x) + (y - d->y) * (y - d->y) <= d->r * d->r;
}

bool clock_in_bar(float x, float y, const void *shape)
{
    const ClockBar *b = shape;
    const float dx = b->x1 - b->x0;
    const float dy = b->y1 - b->y0;
    const float len2 = dx * dx + dy * dy;
    float u = len2 > 0.0f ? ((x - b->x0) * dx + (y - b->y0) * dy) / len2 : 0.0f;
    u = u < 0.0f ? 0.0f : (u > 1.0f ? 1.0f : u);
    const float half = (b->w0 + (b->w1 - b->w0) * u) / 2.0f;
    const float ex = x - (b->x0 + dx * u);
    const float ey = y - (b->y0 + dy * u);
    return ex * ex + ey * ey <= half * half;
}

bool clock_in_box(float x, float y, const void *shape)
{
    const ClockBox *b = shape;
    return x >= b->x0 && x < b->x1 && y >= b->y0 && y < b->y1;
}

void clock_fill(ClockInside inside, const void *shape, ClockBox bounds, ClockMetal metal, int depth, int group)
{
    for (int y = (int)floorf(bounds.y0); y <= (int)ceilf(bounds.y1); y++) {
        for (int x = (int)floorf(bounds.x0); x <= (int)ceilf(bounds.x1); x++) {
            const float px = (float)x + 0.5f;
            const float py = (float)y + 0.5f;
            if (!inside(px, py, shape)) {
                continue;
            }
            int tone = TONE_MID;                                    /* the face; its rim lit up and right, shaded down and left */
            if (!inside(px, py - 1.0f, shape) || !inside(px + 1.0f, py, shape)) {
                tone = TONE_LIT;
            } else if (!inside(px, py + 1.0f, shape) || !inside(px - 1.0f, py, shape)) {
                tone = TONE_DEEP;
            } else if (!inside(px, py - 2.0f, shape) || !inside(px + 2.0f, py, shape)) {
                tone = TONE_LIT;
            } else if (!inside(px, py + 2.0f, shape) || !inside(px - 2.0f, py, shape)) {
                tone = TONE_SHADE;
            }
            shape_set(x, y, (int)clock_tone(metal, tone), depth, group);
        }
    }
}

void clock_disc(float x, float y, float r, ClockMetal metal, int depth, int group)
{
    const ClockDisc disc = { x, y, r };
    clock_fill(clock_in_disc, &disc, (ClockBox){ x - r, y - r, x + r, y + r }, metal, depth, group);
}

void clock_bar(float x0, float y0, float x1, float y1, float w0, float w1, ClockMetal metal, int depth, int group)
{
    const ClockBar bar = { x0, y0, x1, y1, w0, w1 };
    const float pad = (w0 > w1 ? w0 : w1) / 2.0f + 1.0f;
    clock_fill(clock_in_bar, &bar, (ClockBox){ fminf(x0, x1) - pad, fminf(y0, y1) - pad, fmaxf(x0, x1) + pad, fmaxf(y0, y1) + pad }, metal, depth, group);
}

void clock_box(float x0, float y0, float x1, float y1, ClockMetal metal, int depth, int group)
{
    const ClockBox box = { x0, y0, x1, y1 };
    clock_fill(clock_in_box, &box, box, metal, depth, group);
}

void clock_dot(float x, float y, ClockMetal metal, int tone, int depth, int group)
{
    shape_set((int)floorf(x), (int)floorf(y), (int)clock_tone(metal, tone), depth, group);
}

void clock_post(SDL_Renderer *renderer, int x, int y0, int y1)
{
    static const uint32_t k_across[5] = { 0x140c10, 0x34242c, 0x46323a, 0x7a5640, 0x140c10 };
    for (int y = y0; y < y1; y++) {
        for (int i = 0; i < 5; i++) {
            fill_square(renderer, k_across[i], x - 2 + i, y, 1);
        }
        if (y % 14 == 6) {                                      /* a collar with a rivet */
            fill_row(renderer, x - 3, y, 7, 0x8a6240);
            fill_row(renderer, x - 3, y + 1, 7, 0x140c10);
        }
    }
}

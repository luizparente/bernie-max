/*
 * draw_night_cottage.c - See draw_night_cottage.h.
 */
#include "render/draw_night_cottage.h"

#include <math.h>
#include <stdbool.h>

#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/soft_glow.h"

#define AIR 0x2a3a78u
#define INK 0x0e0c22u
#define SNOW_TOP 0xf8fbffu
#define SNOW_MID 0xd2def8u
#define SNOW_LOW 0x93a6da
#define TIMBER 0x3e2418u
#define TIMBER_LIT 0x6a4228u
#define ICE 0xbfe2ffu

uint32_t night_haze(uint32_t rgb, int haze)
{
    return rgb_mix(rgb, AIR, clampi(haze, 0, 256));
}

static void box(SDL_Renderer *renderer, uint32_t colour, int x, int y, int w, int h)
{
    for (int row = 0; row < h; row++) {
        fill_row(renderer, x, y + row, w, colour);
    }
}

/* The glow of a thing that shines here, dimmed by the air between (`haze`, 0..256). */
static void shed(SDL_Renderer *renderer, SDL_Rect lit, int reach, uint32_t rgb, int haze)
{
    soft_glow_draw(renderer, lit, reach, rgb, SOFT_GLOW_PEAK * (float)(384 - haze) / 384.0f);
}

/* How far a window of this width sheds its light. */
static int near_reach(int w)
{
    return w > 6 ? 8 : 6;
}

/* A lit window: its frame, the warm glass (brightest at the top), a cross of glazing bars, a sill of snow, and its glow (soft_glow.h). */
static void window(SDL_Renderer *renderer, int x, int y, int w, int h, int haze)
{
    box(renderer, night_haze(INK, haze), x - 1, y - 1, w + 2, h + 2);
    for (int row = 0; row < h; row++) {
        fill_row(renderer, x, y + row, w, night_haze(row < h / 3 ? 0xfff2b0u : (row < h * 2 / 3 ? 0xffd468u : 0xf8a83cu), haze / 3));
    }
    box(renderer, night_haze(TIMBER, haze), x + w / 2, y, 1, h);
    fill_row(renderer, x, y + h / 2, w, night_haze(TIMBER, haze));
    fill_row(renderer, x - 2, y + h + 1, w + 4, night_haze(SNOW_TOP, haze));
    fill_row(renderer, x - 1, y + h + 2, w + 2, night_haze(SNOW_LOW, haze));
    shed(renderer, (SDL_Rect){ x, y, w, h }, near_reach(w), 0xffb048u, haze);
}

static void wreath(SDL_Renderer *renderer, int cx, int cy, int haze)
{
    static const signed char k_ring[12][2] = { { -1, -3 }, { 0, -3 }, { 1, -3 }, { 2, -2 }, { 3, -1 }, { 3, 0 }, { 2, 2 }, { 0, 3 }, { -2, 2 }, { -3, 0 }, { -3, -1 }, { -2, -2 } };
    for (int i = 0; i < 12; i++) {
        fill_square(renderer, night_haze(i % 3 == 0 ? 0x58c058u : 0x2c7a3cu, haze), cx + k_ring[i][0] - 1, cy + k_ring[i][1], 2);
    }
    box(renderer, night_haze(0xe0343cu, haze), cx - 2, cy + 3, 4, 2);
    fill_square(renderer, night_haze(0xffd850u, haze), cx + 1, cy - 2, 1);
}

static void door(SDL_Renderer *renderer, int x, int base, int haze)
{
    const int w = 10, h = 15;
    box(renderer, night_haze(INK, haze), x - 1, base - h, w + 2, h);
    fill_row(renderer, x + 1, base - h - 1, w - 2, night_haze(INK, haze));
    for (int row = 0; row < h; row++) {
        const int inset = row == 0 ? 1 : 0;
        fill_row(renderer, x + inset, base - h + row, w - 2 * inset, night_haze(0x7a3c28u, haze));
    }
    box(renderer, night_haze(0x9c5434u, haze), x + 1, base - h + 1, 1, h - 1);
    box(renderer, night_haze(TIMBER, haze), x + w / 2, base - h, 1, h);
    wreath(renderer, x + w / 2, base - h + 5, haze);
    fill_square(renderer, night_haze(0xffd850u, haze), x + w - 3, base - 6, 1);
    fill_row(renderer, x - 3, base - 1, w + 6, night_haze(SNOW_MID, haze));
    fill_row(renderer, x - 2, base - 2, w + 4, night_haze(SNOW_TOP, haze));
}

/* One bulb of a string of lights: they take turns to flare. */
static void bulb(SDL_Renderer *renderer, int x, int y, int i, float time, int haze)
{
    static const uint32_t k_colour[4] = { 0xff5058u, 0xffd848u, 0x50f078u, 0x60b0ffu };
    const bool flare = (i + (int)(time * 3.0f)) % 4 == 0;
    const uint32_t colour = night_haze(k_colour[i % 4], haze / 2);
    shed(renderer, (SDL_Rect){ x, y, 2, 2 }, flare ? 5 : 3, colour, haze);
    fill_square(renderer, colour, x, y, 2);
    if (flare) {
        fill_square(renderer, night_haze(0xffffffu, haze / 2), x, y, 1);
        fill_square(renderer, colour, x - 1, y, 1);
        fill_square(renderer, colour, x + 2, y + 1, 1);
        fill_square(renderer, colour, x, y + 2, 1);
    }
}

static void smoke(SDL_Renderer *renderer, int x, int y, float time, uint32_t seed, int haze)
{
    for (int i = 0; i < 5; i++) {
        const float u = fmodf(time * 0.22f + (float)i / 5.0f + (float)(seed % 10u) / 10.0f, 1.0f);
        const int r = 1 + (int)(u * 4.0f), cx = x - (int)(u * u * 18.0f) + (int)lroundf(sinf(u * 9.0f) * 2.0f), cy = y - 2 - (int)(u * 22.0f);
        for (int dy = -r; dy <= r; dy++) {
            for (int dx = -r; dx <= r; dx++) {
                if (dx * dx + dy * dy <= r * r && dither_level((1.0f - u) * 0.75f, cx + dx, cy + dy) > 0) {
                    fill_square(renderer, night_haze(dy < 0 ? 0xaab4dcu : 0x7884b4u, haze), cx + dx, cy + dy, 1);
                }
            }
        }
    }
}

/* The roof seen end on: two slopes meeting over the middle, a thick blanket of snow on them with a soft lumpy top, the eave's timber under it, icicles and (near) lights. */
static void roof(SDL_Renderer *renderer, int x, int base, const Cottage *c, float time)
{
    const int eave = base - c->wall, half = c->wide / 2 + 5, mid = x + c->wide / 2;
    const bool near = c->haze < 40;
    for (int i = -half; i <= half; i++) {
        const int away = i < 0 ? -i : i;
        const int line = eave - c->rise + away * (c->rise + 2) / half;
        const int lump = (int)(hash2((mid + i) / 4, 1, c->seed) % 2u);
        const int cap = away > half - 3 ? 3 : 5 + lump;                                   /* rounded at the ends */
        if (away < half - 4) {
            box(renderer, night_haze(rgb_mix(0x54303au, 0x241830u, (int)(c->seed % 256u)), c->haze), mid + i, line + 2, 1, eave - line - 1);     /* the gable under it */
        }
        fill_square(renderer, night_haze(INK, c->haze), mid + i, line - cap, 1);
        fill_square(renderer, night_haze(SNOW_TOP, c->haze), mid + i, line - cap + 1, 1);
        box(renderer, night_haze(i > 0 ? SNOW_TOP : SNOW_MID, c->haze), mid + i, line - cap + 2, 1, cap - 3);
        fill_square(renderer, night_haze(SNOW_LOW, c->haze), mid + i, line - 1, 1);
        box(renderer, night_haze(TIMBER_LIT, c->haze), mid + i, line, 1, 1);
        box(renderer, night_haze(TIMBER, c->haze), mid + i, line + 1, 1, 2);
        const uint32_t h = hash2(mid + i, 3, c->seed);
        if (near && i % 3 == 0 && h % 3u != 0u) {
            const int drip = 2 + (int)(h % 4u);
            box(renderer, night_haze(ICE, c->haze), mid + i, line + 3, 1, drip);
            fill_square(renderer, night_haze(SNOW_TOP, c->haze), mid + i, line + 3 + drip, 1);
        }
    }
    fill_square(renderer, night_haze(INK, c->haze), mid - half - 1, eave + 1, 1);
    fill_square(renderer, night_haze(INK, c->haze), mid + half + 1, eave + 1, 1);
    if (near) {
        for (int i = -half + 4, n = 0; i <= half - 4; i += 5, n++) {
            const int away = i < 0 ? -i : i;
            bulb(renderer, mid + i, eave - c->rise + away * (c->rise + 2) / half + 4 + (n % 2), n + (int)c->seed % 4, time, c->haze);
        }
    }
}

void draw_night_cottage(SDL_Renderer *renderer, int x, int base, const Cottage *cottage, float time)
{
    if (cottage == NULL || cottage->wide < 12) {
        return;
    }
    static const uint32_t k_walls[5] = { 0x8a3c40u, 0x2e6470u, 0x5a4278u, 0x8a6238u, 0x35606au };
    const Cottage c = *cottage;
    const uint32_t wall = k_walls[c.seed % 5u], shade = rgb_mix(wall, INK, 110), lit = rgb_mix(wall, 0xc8d4ffu, 56);
    const int top = base - c.wall, mid = x + c.wide / 2;
    const bool near = c.haze < 40;

    /* The chimney first: the roof covers its foot. */
    const int chimney = c.seed % 2u == 0u ? x + c.wide / 5 : x + c.wide * 4 / 5 - 6;
    const int chimney_top = top - c.rise * 3 / 4 - 9;
    box(renderer, night_haze(INK, c.haze), chimney - 1, chimney_top, 9, c.rise);
    box(renderer, night_haze(0x8c4438u, c.haze), chimney, chimney_top, 7, c.rise);
    box(renderer, night_haze(0x5e2c2cu, c.haze), chimney + 4, chimney_top, 3, c.rise);
    for (int row = 2; row < c.rise; row += 3) {
        fill_row(renderer, chimney, chimney_top + row, 7, night_haze(0x4a2024u, c.haze));
    }
    box(renderer, night_haze(SNOW_TOP, c.haze), chimney - 2, chimney_top - 3, 11, 3);
    fill_row(renderer, chimney - 1, chimney_top - 4, 9, night_haze(INK, c.haze));
    fill_row(renderer, chimney - 1, chimney_top, 9, night_haze(SNOW_LOW, c.haze));
    smoke(renderer, chimney + 3, chimney_top - 4, time, c.seed, c.haze);

    /* The walls: boards, lit on the left, shaded on the right, between timber posts. */
    box(renderer, night_haze(INK, c.haze), x - 1, top, c.wide + 2, c.wall);
    box(renderer, night_haze(wall, c.haze), x, top, c.wide, c.wall);
    box(renderer, night_haze(lit, c.haze), x, top, 4, c.wall);
    box(renderer, night_haze(shade, c.haze), x + c.wide - 6, top, 6, c.wall);
    for (int row = top + 6; row < base - 2; row += 4) {
        fill_row(renderer, x, row, c.wide, night_haze(shade, c.haze));
    }
    box(renderer, night_haze(TIMBER, c.haze), x, top, 2, c.wall);
    box(renderer, night_haze(TIMBER, c.haze), x + c.wide - 2, top, 2, c.wall);
    fill_row(renderer, x, top + 3, c.wide, night_haze(shade, c.haze));

    roof(renderer, x, base, &c, time);

    /* A round window in the gable. */
    if (c.rise >= 12) {
        const int gy = top - c.rise / 3, r = near ? 3 : 2;
        for (int dy = -r - 1; dy <= r + 1; dy++) {
            for (int dx = -r - 1; dx <= r + 1; dx++) {
                const int d2 = dx * dx + dy * dy;
                if (d2 <= (r + 1) * (r + 1) + 1) {
                    fill_square(renderer, night_haze(d2 > r * r ? TIMBER_LIT : (dx == 0 || dy == 0 ? TIMBER : (dy < 0 ? 0xfff2b0u : 0xffbc48u)), c.haze / 2), mid + dx, gy + dy, 1);
                }
            }
        }
        shed(renderer, (SDL_Rect){ mid - r, gy - r, 2 * r + 1, 2 * r + 1 }, 5, 0xffbc48u, c.haze);
    }

    const int sill = top + c.wall / 2 - 4, pane = near ? 8 : 5, tall = near ? 9 : 6;
    if (c.wide >= 40) {                                             /* a window either side of the door */
        window(renderer, x + 5, sill, pane, tall, c.haze);
        window(renderer, x + c.wide - 5 - pane, sill, pane, tall, c.haze);
        if (near) {
            door(renderer, mid - 5, base, c.haze);
            const uint32_t shutter = night_haze(c.seed % 2u == 0u ? 0x2c7a48u : 0xb03440u, c.haze);
            box(renderer, shutter, x + c.wide - 8 - pane, sill, 2, tall);
            box(renderer, shutter, x + 5 + pane + 1, sill, 2, tall);
        }
    } else {
        window(renderer, x + 4, sill, pane, tall, c.haze);
        if (near && c.wide >= 28) {
            door(renderer, x + c.wide - 14, base, c.haze);
        } else {
            window(renderer, x + c.wide - 4 - pane, sill, pane, tall, c.haze);
        }
    }
    for (int i = -3; i < c.wide + 3; i++) {                        /* snow drifted against the foot of it */
        const int deep = 2 + (int)(hash2((x + i) / 5, 9, c.seed) % 3u);
        if (!near || i < mid - x - 7 || i > mid - x + 7) {
            box(renderer, night_haze(SNOW_MID, c.haze), x + i, base - deep + 1, 1, deep);
            fill_square(renderer, night_haze(SNOW_TOP, c.haze), x + i, base - deep + 1, 1);
        }
    }
}

/* A pointed snow-laden roof from its apex down. */
static void spire(SDL_Renderer *renderer, int mid, int apex, int eave, int half, int haze)
{
    for (int y = apex; y <= eave; y++) {
        const int wide = (y - apex) * half / (eave - apex);
        fill_row(renderer, mid - wide - 1, y, 2 * wide + 3, night_haze(INK, haze));
        fill_row(renderer, mid - wide, y, wide + 1, night_haze(SNOW_MID, haze));
        fill_row(renderer, mid + 1, y, wide, night_haze(SNOW_TOP, haze));
        if ((y - apex) % 6 == 5) {
            fill_row(renderer, mid - wide + 1, y, 2 * wide - 1, night_haze(SNOW_LOW, haze));
        }
    }
    fill_row(renderer, mid - half - 2, eave + 1, 2 * half + 5, night_haze(TIMBER, haze));
}

/* A tall arched window of coloured glass. */
static void lancet(SDL_Renderer *renderer, int x, int y, int h, int haze)
{
    fill_row(renderer, x + 1, y - 2, 3, night_haze(INK, haze));
    box(renderer, night_haze(INK, haze), x - 1, y - 1, 7, h + 2);
    for (int row = 0; row < h; row++) {
        const int inset = row == 0 ? 1 : 0;
        fill_row(renderer, x + inset, y + row, 5 - 2 * inset, night_haze(row < h / 3 ? 0xffe488u : (row < h * 2 / 3 ? 0xff9a50u : 0xe85c60u), haze / 3));
    }
    box(renderer, night_haze(TIMBER, haze), x + 2, y, 1, h);
    fill_row(renderer, x - 1, y + h + 1, 7, night_haze(SNOW_TOP, haze));
    shed(renderer, (SDL_Rect){ x, y, 5, h }, 6, 0xff9a50u, haze);
}

void draw_night_church(SDL_Renderer *renderer, int x, int base, int haze, float time)
{
    const uint32_t stone = 0x6a6c9au, dark = 0x44456eu, lit = 0x8c90c0u;
    /* The nave. */
    box(renderer, night_haze(INK, haze), x + 17, base - 27, 40, 27);
    box(renderer, night_haze(stone, haze), x + 18, base - 26, 38, 26);
    box(renderer, night_haze(dark, haze), x + 49, base - 26, 7, 26);
    for (int row = base - 21; row < base - 2; row += 5) {
        for (int i = 18 + (row % 10); i < 54; i += 9) {
            fill_row(renderer, x + i, row, 3, night_haze(dark, haze));
        }
    }
    for (int i = -2; i <= 42; i++) {                                /* its long roof, deep in snow */
        const int lump = (int)(hash2(i / 4, 5, 0x44u) % 2u);
        box(renderer, night_haze(INK, haze), x + 16 + i, base - 36 - lump, 1, 1);
        box(renderer, night_haze(SNOW_TOP, haze), x + 16 + i, base - 35 - lump, 1, 3 + lump);
        box(renderer, night_haze(SNOW_MID, haze), x + 16 + i, base - 32, 1, 4);
        box(renderer, night_haze(SNOW_LOW, haze), x + 16 + i, base - 28, 1, 1);
        box(renderer, night_haze(TIMBER, haze), x + 16 + i, base - 27, 1, 2);
    }
    for (int i = 0; i < 3; i++) {
        lancet(renderer, x + 24 + i * 11, base - 20, 13, haze);
    }
    /* The tower, its clock and its spire. */
    box(renderer, night_haze(INK, haze), x - 1, base - 51, 20, 51);
    box(renderer, night_haze(stone, haze), x, base - 50, 18, 50);
    box(renderer, night_haze(lit, haze), x, base - 50, 3, 50);
    box(renderer, night_haze(dark, haze), x + 13, base - 50, 5, 50);
    for (int dy = -5; dy <= 5; dy++) {
        for (int dx = -5; dx <= 5; dx++) {
            const int d2 = dx * dx + dy * dy;
            if (d2 <= 27) {
                fill_square(renderer, night_haze(d2 > 16 ? 0xc89838u : 0xfff4ccu, haze / 2), x + 9 + dx, base - 40 + dy, 1);
            }
        }
    }
    shed(renderer, (SDL_Rect){ x + 5, base - 44, 9, 9 }, 7, 0xffe0a0u, haze);
    box(renderer, night_haze(INK, haze), x + 9, base - 43, 1, 4);
    fill_row(renderer, x + 9, base - 40, 3, night_haze(INK, haze));
    lancet(renderer, x + 7, base - 29, 10, haze);
    door(renderer, x + 4, base, haze);
    spire(renderer, x + 9, base - 76, base - 52, 12, haze);
    box(renderer, night_haze(0xffd860u, haze / 2), x + 9, base - 84, 1, 8);
    fill_row(renderer, x + 7, base - 82, 5, night_haze(0xffd860u, haze / 2));
    shed(renderer, (SDL_Rect){ x + 8, base - 83, 3, 3 }, 9, 0xffd860u, haze);
    if ((int)(time * 2.0f) % 3 == 0) {
        fill_square(renderer, night_haze(0xffffffu, haze / 2), x + 9, base - 84, 1);
    }
    fill_row(renderer, x + 14, base, 46, night_haze(SNOW_MID, haze));
}

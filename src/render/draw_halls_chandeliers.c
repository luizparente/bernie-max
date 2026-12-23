/*
 * draw_halls_chandeliers.[ch] - The crystal chandeliers (see draw_halls_chandeliers.h).
 */
#include "render/draw_halls_chandeliers.h"

#include <math.h>
#include <stdlib.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/lighting.h"

#define INK       0x1c1640
#define GOLD_HI   0xfff0a0
#define GOLD      0xe6ae32
#define GOLD_DEEP 0x94601a
#define SILVER_HI 0xf6f9ff
#define SILVER    0xb8c4e0
#define SILVER_SH 0x6c76a2
#define SWING_PX  18

int halls_chandelier_offset(int step)
{
    static const int k_offset[CHANDELIER_SWING_FRAMES] = { 0, 13, SWING_PX, 13, 0, -13, -SWING_PX, -13 };
    return k_offset[((step % CHANDELIER_SWING_FRAMES) + CHANDELIER_SWING_FRAMES) % CHANDELIER_SWING_FRAMES];
}

/* A chain of alternate flat and edge-on silver links from (x0, y0) down to (x1, y1). */
static void chain(SDL_Renderer *renderer, int x0, int y0, int x1, int y1)
{
    const int height = y1 - y0;
    for (int dy = 0; dy <= height; dy++) {
        const int x = x0 + (height ? (x1 - x0) * dy / height : 0), y = y0 + dy;
        const int link = dy % 6;
        if (link < 4) {
            const bool end = link == 0 || link == 3;
            fill_row(renderer, x - 2, y, 5, INK);
            fill_square(renderer, end ? SILVER : SILVER_HI, x + 1, y, 1);
            fill_square(renderer, end ? SILVER_SH : SILVER, x - 1, y, 1);
            if (end) {
                fill_square(renderer, SILVER, x, y, 1);
            }
        } else {
            fill_row(renderer, x - 1, y, 3, INK);
            fill_square(renderer, SILVER_SH, x, y, 1);
        }
    }
}

/* One prism drop: a thread of beads `len` long from (x, y), a faceted diamond at its end, `tone` its colour. */
static void drop(SDL_Renderer *renderer, int x, int y, int len, int lag, int tone, bool flash)
{
    static const uint32_t k_lit[3] = { 0xe4faff, 0xf0e4ff, 0xffdcec };
    static const uint32_t k_mid[3] = { 0x8cd0f4, 0xb49cec, 0xf684b4 };
    static const uint32_t k_deep[3] = { 0x4a84cc, 0x7458c0, 0xb83c78 };
    for (int i = 0; i < len; i++) {
        fill_square(renderer, i % 3 == 2 ? 0xffffff : SILVER, x + lag * i / (len + 1), y + i, 1);
    }
    const int cx = x + lag, top = y + len;
    static const int k_half[7] = { 0, 1, 2, 2, 1, 1, 0 };
    for (int r = 0; r < 7; r++) {
        const int half = k_half[r];
        fill_row(renderer, cx - half - 1, top + r, 2 * half + 3, INK);
        for (int dx = -half; dx <= half; dx++) {
            fill_square(renderer, dx > 0 ? k_lit[tone] : (dx < 0 ? k_deep[tone] : k_mid[tone]), cx + dx, top + r, 1);
        }
    }
    fill_square(renderer, INK, cx, top + 7, 1);
    if (flash) {
        for (int i = -3; i <= 3; i++) {
            fill_square(renderer, 0xffffff, cx + i, top + 2, 1);
            fill_square(renderer, 0xffffff, cx, top + 2 + i, 1);
        }
    }
}

/* A candle with a blue flame, its cup's underside at (x, y). */
static void candle(SDL_Renderer *renderer, const SpriteSheet *sheet, int x, int y, float time, float phase)
{
    const int lick = (int)(time * 9.0f + phase) % 3;
    lighting_glow(renderer, &sheet->lighting, GLOW_ICE, x, y - 10, 100 + lick * 20);
    fill_row(renderer, x - 3, y - 1, 7, INK);
    fill_row(renderer, x - 2, y - 2, 5, GOLD);
    for (int i = 3; i <= 6; i++) {
        fill_row(renderer, x - 2, y - i, 5, INK);
        fill_row(renderer, x - 1, y - i, 3, 0xd4ccf0);
        fill_square(renderer, 0xffffff, x + 1, y - i, 1);
    }
    fill_row(renderer, x - 1, y - 7, 3, 0x3c90ff);
    fill_row(renderer, x - 1, y - 8, 3, 0x9ceaff);
    fill_square(renderer, 0xffffff, x, y - 8, 1);
    fill_square(renderer, 0x9ceaff, x, y - 9, 1);
    if (lick > 0) {
        fill_square(renderer, 0x3c90ff, x + lick - 2, y - 10, 1);
    }
}

/* The chandelier with its deck's middle at `cx`, its chain hung from screen column `x`, its prisms `lag` px behind. */
static void hung(SDL_Renderer *renderer, const SpriteSheet *sheet, int x, int cx, int deck_y, int w, int lag, float time)
{
    const int half = w / 2;
    lighting_glow(renderer, &sheet->lighting, GLOW_ICE, cx, deck_y + 20, 150);
    chain(renderer, x, -2, cx, deck_y - 24);
    /* the crown over the deck: a silver stem with gold knops and two S arms sweeping down to the ends */
    for (int dy = -24; dy < 0; dy++) {
        const int knop = dy == -22 || dy == -21 ? 4 : (dy >= -13 && dy <= -10 ? 3 : (dy >= -3 ? 4 : 1));
        fill_row(renderer, cx - knop - 1, deck_y + dy, 2 * knop + 3, INK);
        fill_row(renderer, cx - knop, deck_y + dy, 2 * knop + 1, knop > 1 ? GOLD : SILVER);
        fill_square(renderer, knop > 1 ? GOLD_HI : SILVER_HI, cx + knop, deck_y + dy, 1);
        fill_square(renderer, knop > 1 ? GOLD_DEEP : SILVER_SH, cx - knop, deck_y + dy, 1);
    }
    for (int side = -1; side <= 1; side += 2) {
        for (int i = 0; i <= half - 4; i++) {
            const float t = (float)i / (float)(half - 4);
            const int px = cx + side * i;
            const int py = deck_y - 2 - (int)lroundf(14.0f * (1.0f - t) * (1.0f - t) + 5.0f * sinf(3.1416f * t));
            fill_square(renderer, INK, px, py - 1, 1);
            fill_square(renderer, side > 0 ? GOLD_HI : GOLD, px, py, 1);
            fill_square(renderer, GOLD_DEEP, px, py + 1, 1);
            fill_square(renderer, INK, px, py + 2, 1);
        }
    }
    /* the deck: a bright gold rail to stand on, a silver band set with beads under it */
    fill_row(renderer, cx - half, deck_y, w, GOLD_HI);
    fill_row(renderer, cx - half - 1, deck_y + 1, w + 2, GOLD);
    for (int r = 2; r < 6; r++) {
        fill_row(renderer, cx - half - 1, deck_y + r, w + 2, r == 2 ? SILVER_HI : (r == 5 ? SILVER_SH : SILVER));
    }
    for (int i = cx - half + 2; i < cx + half - 1; i += 6) {
        fill_row(renderer, i, deck_y + 3, 2, 0xf684b4);
        fill_row(renderer, i, deck_y + 4, 2, 0xb83c78);
    }
    fill_row(renderer, cx - half - 1, deck_y + 6, w + 2, GOLD_DEEP);
    fill_row(renderer, cx - half, deck_y + 7, w, INK);
    for (int r = 0; r < 7; r++) {
        fill_square(renderer, INK, cx - half - 2, deck_y + r, 1);
        fill_square(renderer, INK, cx + half + 1, deck_y + r, 1);
    }
    /* the drops: long and short along the deck, then a second tier about the middle */
    const int count = w / 8;
    for (int i = 0; i <= count; i++) {
        const int px = cx - half + 3 + i * (w - 6) / count;
        const int len = 3 + ((i % 2) ? 9 : 3) + (abs(2 * i - count) < 2 ? 4 : 0);
        const bool flash = (int)(time * 6.0f + (float)(i * 5)) % 13 == 0;
        drop(renderer, px, deck_y + 8, len, lag * len / 14, i % 3, flash);
    }
    const int low = deck_y + 30;
    for (int y = deck_y + 8; y < low; y++) {                            /* the turned stem to the lower tier: gold knops on a rod of crystal */
        const int at = y - deck_y - 8;
        const int knop = at % 8 < 3 ? (at % 8 == 1 ? 3 : 2) : 1;
        const int sx = cx + lag * at / (low - deck_y - 8);
        fill_row(renderer, sx - knop - 1, y, 2 * knop + 3, INK);
        fill_row(renderer, sx - knop, y, 2 * knop + 1, knop > 1 ? GOLD : 0x9cc8f4);
        fill_square(renderer, knop > 1 ? GOLD_HI : 0xffffff, sx + knop, y, 1);
        fill_square(renderer, knop > 1 ? GOLD_DEEP : 0x5c80c8, sx - knop, y, 1);
    }
    fill_row(renderer, cx + lag - 10, low, 21, INK);
    fill_row(renderer, cx + lag - 9, low + 1, 19, GOLD_HI);
    fill_row(renderer, cx + lag - 9, low + 2, 19, GOLD);
    fill_row(renderer, cx + lag - 8, low + 3, 17, GOLD_DEEP);
    fill_row(renderer, cx + lag - 7, low + 4, 15, INK);
    for (int i = -1; i <= 1; i++) {
        drop(renderer, cx + lag + i * 7, low + 5, i == 0 ? 7 : 2, lag / 4, (i + 3) % 3, (int)(time * 5.0f) % 7 == i + 1);
    }
    for (int side = -1; side <= 1; side += 2) {                          /* candles on brackets past the deck's ends, under his feet */
        const int px = cx + side * (half + 6);
        for (int i = 0; i <= 6; i++) {
            fill_square(renderer, GOLD, cx + side * (half + i), deck_y + 10 + (i < 3 ? 0 : 1), 1);
            fill_square(renderer, INK, cx + side * (half + i), deck_y + 11 + (i < 3 ? 0 : 1), 1);
        }
        candle(renderer, sheet, px, deck_y + 11, time, (float)side);
    }
}

void draw_halls_chandelier(SDL_Renderer *renderer, const SpriteSheet *sheet, int x, int deck_y, int w, int step, float time)
{
    const int off = halls_chandelier_offset(step);
    const int before = halls_chandelier_offset(step - 1);
    hung(renderer, sheet, x, x + off, deck_y, w, (before - off) * 2 / 5, time);      /* the prisms hang back behind the swing */
}

/* The cluster of icicles hung from the vault: a silver rosette on a chain and spears of ice of many lengths under it. */
static void icicles(SDL_Renderer *renderer, const SpriteSheet *sheet, int x, int bottom_y, int w, int h, float time)
{
    const int top = bottom_y - h;
    lighting_glow(renderer, &sheet->lighting, GLOW_ICE, x, top + h / 2, 90);
    chain(renderer, x, -2, x, top);
    for (int r = 0; r < 6; r++) {
        const int half = r < 2 ? 5 + r * 3 : w / 2 - (r - 2);
        fill_row(renderer, x - half - 1, top + r, 2 * half + 3, INK);
        fill_row(renderer, x - half, top + r, 2 * half + 1, r < 2 ? SILVER_HI : (r < 4 ? SILVER : SILVER_SH));
    }
    static const int k_len[9] = { 14, 22, 17, 29, 34, 26, 19, 24, 12 };
    const int spread = w / 9 + 1;
    for (int i = 0; i < 9; i++) {
        const int px = x - 4 * spread + i * spread;
        const int len = k_len[i] * (h - 6) / 34;
        for (int r = 0; r < len; r++) {
            const int half = r < len / 3 ? 2 : (r < 2 * len / 3 ? 1 : 0);
            fill_row(renderer, px - half - 1, top + 6 + r, 2 * half + 3, INK);
            for (int dx = -half; dx <= half; dx++) {
                fill_square(renderer, dx > 0 ? 0xe4faff : (dx < 0 ? 0x4476c0 : (i % 2 ? 0xa4e0fa : 0x64aee8)), px + dx, top + 6 + r, 1);
            }
        }
        fill_square(renderer, INK, px, top + 6 + len, 1);
    }
    if ((int)(time * 4.0f) % 5 == 0) {
        for (int i = -3; i <= 3; i++) {
            fill_square(renderer, 0xffffff, x + 4 + i, top + 12, 1);
            fill_square(renderer, 0xffffff, x + 4, top + 12 + i, 1);
        }
    }
}

void draw_halls_chandeliers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_HALLS_PROPS; i++) {
        const HallsProp *p = &game->halls.props.items[i];
        if (!p->active || (p->kind != QPROP_CHANDELIER && p->kind != QPROP_ICICLES)) {
            continue;
        }
        const int x = origin_x + to_pixel(p->x);
        if (x < -80 || x > view_w + 80) {
            continue;
        }
        if (p->kind == QPROP_CHANDELIER && p->anchor > 0.0f) {          /* in play it is where the engine puts it, its chain leaning from the vault */
            const int lag = p->state == 1 ? -5 : (p->state == 5 ? 5 : 0);
            hung(renderer, sheet, origin_x + to_pixel(p->anchor), x, to_pixel(p->y), (int)p->w, lag, time);
        } else if (p->kind == QPROP_CHANDELIER) {
            draw_halls_chandelier(renderer, sheet, x, to_pixel(p->y), (int)p->w, p->state, time);
        } else {
            icicles(renderer, sheet, x, to_pixel(p->y), (int)p->w, (int)p->h, time);
        }
    }
}

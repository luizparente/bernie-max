/*
 * draw_halls_platforms.[ch] - What he rides or crosses in the halls (see draw_halls_platforms.h).
 */
#include "render/draw_halls_platforms.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/lighting.h"
#include "render/paint.h"

#define INK       0x1c1640
#define GOLD_HI   0xfff0a0
#define GOLD      0xe6ae32
#define GOLD_DEEP 0x94601a
#define SILVER_HI 0xf6f9ff
#define SILVER    0xb8c4e0
#define SILVER_SH 0x6c76a2

/* One crystal hanging point down from (cx, top): `half` wide, `deep` long, its tip set `skew` px off its middle; a dark facet on the left, a mid one, a bright sliver on the right (the light's side). */
static void point(SDL_Renderer *renderer, int cx, int top, int half, int deep, int skew, uint32_t dark, uint32_t mid, uint32_t lit)
{
    for (int dy = 0; dy <= deep; dy++) {
        const int span = dy < deep / 4 ? half : (half * (deep - dy)) / (deep - deep / 4);
        const int c = cx + skew * dy / (deep > 0 ? deep : 1);
        fill_row(renderer, c - span - 1, top + dy, 2 * span + 3, INK);
        if (span > 0) {
            fill_row(renderer, c - span, top + dy, span, dark);
            fill_row(renderer, c, top + dy, span + 1, mid);
            fill_row(renderer, c + span - span / 3, top + dy, span / 3 + 1, lit);
            fill_square(renderer, 0xffffff, c, top + dy, 1);
        }
    }
    fill_square(renderer, INK, cx + skew, top + deep + 1, 1);
}

/* A floating platform of crystal: a level slab cut in uneven facets, rough points of many lengths grown under it like a piece broken off the vault, and motes rising to it. */
static void crystal(SDL_Renderer *renderer, const SpriteSheet *sheet, int x, int y, int w, float time)
{
    const int half = w / 2;
    lighting_glow(renderer, &sheet->lighting, GLOW_ICE, x, y + 16, 150);
    point(renderer, x - half + 5, y + 6, 3, 7, -2, 0x2c3c8c, 0x4c78cc, 0x9cd4f8);
    point(renderer, x + half - 4, y + 6, 3, 10, 2, 0x4c2c84, 0x8c64cc, 0xd8c0fc);
    point(renderer, x - half + 12, y + 7, 4, 14, -1, 0x4c2c84, 0x8c64cc, 0xd8c0fc);
    point(renderer, x + half - 11, y + 7, 4, 11, 1, 0x2c3c8c, 0x4c78cc, 0x9cd4f8);
    point(renderer, x + 1, y + 7, 6, 21, 1, 0x243890, 0x3c80d8, 0x90e0ff);
    /* the slab: a white top, a face of facets that lean, a broken lower edge */
    static const int k_low[8] = { 8, 9, 10, 9, 8, 9, 11, 9 };
    for (int dx = -half; dx < half; dx++) {
        const int low = k_low[((dx + half) / 3) % 8] - (dx < -half + 2 || dx >= half - 2 ? 3 : 0);
                static const uint32_t k_face[3] = { 0x5ca0e4, 0x9cdcf8, 0x4478cc };
        fill_square(renderer, INK, x + dx, y - 1, 1);
        for (int dy = 0; dy < low; dy++) {
            const int lean = dx + half + (dy * ((dx + half) / 9 % 2 ? 1 : -1)) / 2 + 9;
            uint32_t colour = k_face[(lean / 9) % 3];
            if (dy == 0) {
                colour = 0xffffff;
            } else if (dy == 1) {
                colour = 0xd8f8ff;
            } else if (lean % 9 == 0) {
                colour = 0xe4faff;                                      /* the arris between two facets */
            }
            fill_square(renderer, colour, x + dx, y + dy, 1);
        }
        fill_square(renderer, INK, x + dx, y + low, 1);
    }
    for (int dy = -1; dy < 6; dy++) {
        fill_square(renderer, INK, x - half - 1, y + dy, 1);
        fill_square(renderer, INK, x + half, y + dy, 1);
    }
    for (int i = 0; i < 3; i++) {                                        /* prism light caught in it */
        static const uint32_t k_prism[3] = { 0xff9ccc, 0xfff6a0, 0x90f4c0 };
        fill_square(renderer, k_prism[(i + (int)(time * 3.0f)) % 3], x - half + 9 + i * (w - 18) / 2, y + 3, 2);
    }
    for (int i = 0; i < 6; i++) {
        const float rise = fmodf(time * 0.6f + (float)i * 0.17f, 1.0f);
        const int px = x + (i - 3) * 6 + 3, py = y + 44 - (int)(rise * 16.0f);
        fill_square(renderer, i % 2 ? 0xbfe8ff : 0xffffff, px, py, rise > 0.6f ? 2 : 1);
    }
}

/* A glass lift: a pane in a silver frame hung from two chains that run up off the screen, with a low gold rail behind. */
static void lift(SDL_Renderer *renderer, const SpriteSheet *sheet, int x, int y, int w)
{
    const int half = w / 2;
    for (int side = -1; side <= 1; side += 2) {
        const int px = x + side * (half - 3);
        for (int cy = -2; cy < y - 16; cy++) {
            const int link = (cy + 600) % 6;
            fill_row(renderer, px - (link < 4 ? 2 : 1), cy, link < 4 ? 5 : 3, INK);
            fill_square(renderer, link < 4 ? SILVER_HI : SILVER_SH, px + (link < 4 ? 1 : 0), cy, 1);
            if (link < 4) {
                fill_square(renderer, SILVER_SH, px - 1, cy, 1);
            }
        }
        for (int cy = y - 17; cy < y; cy++) {                           /* the corner posts */
            fill_row(renderer, px - 2, cy, 5, INK);
            fill_row(renderer, px - 1, cy, 3, GOLD);
            fill_square(renderer, GOLD_HI, px + 1, cy, 1);
        }
        fill_row(renderer, px - 3, y - 19, 7, INK);
        fill_row(renderer, px - 2, y - 18, 5, GOLD_HI);
    }
    fill_row(renderer, x - half + 3, y - 12, w - 6, INK);
    fill_row(renderer, x - half + 3, y - 11, w - 6, GOLD_HI);
    fill_row(renderer, x - half + 3, y - 10, w - 6, GOLD_DEEP);
    fill_row(renderer, x - half + 3, y - 9, w - 6, INK);
    for (int dx = -half; dx < half; dx++) {
        fill_square(renderer, 0xffffff, x + dx, y, 1);
        for (int dy = 1; dy < 6; dy++) {
            const int gleam = (dx + half + dy * 2) % 17;
            fill_square(renderer, gleam < 3 ? 0xe4faff : (dy < 3 ? 0x8cc8f4 : 0x5c94d8), x + dx, y + dy, 1);
        }
        fill_square(renderer, SILVER_HI, x + dx, y + 6, 1);
        fill_square(renderer, SILVER_SH, x + dx, y + 7, 1);
        fill_square(renderer, INK, x + dx, y + 8, 1);
    }
    for (int dy = 0; dy < 8; dy++) {
        fill_square(renderer, INK, x - half - 1, y + dy, 1);
        fill_square(renderer, INK, x + half, y + dy, 1);
    }
    lighting_glow(renderer, &sheet->lighting, GLOW_ICE, x, y + 6, 110);
}

/* A bridge of prism light between two silver posts: dark, only the posts and a faint dotted line; lit, a solid deck banded in the colours of the light. */
static void bridge(SDL_Renderer *renderer, const SpriteSheet *sheet, int x, int y, int w, bool lit, float time)
{
    static const uint32_t k_rainbow[6] = { 0xff86c4, 0xffb070, 0xfff090, 0x88f0bc, 0x88ccff, 0xc4a0ff };
    const int half = w / 2;
    if (lit) {
        for (int dx = -half; dx < half; dx++) {
            const uint32_t hue = k_rainbow[((dx + half + 600 - (int)(time * 22.0f)) / 7) % 6];
            fill_square(renderer, 0xffffff, x + dx, y, 1);
            fill_square(renderer, 0xfff6e0, x + dx, y + 1, 1);
            fill_square(renderer, hue, x + dx, y + 2, 1);
            fill_square(renderer, hue, x + dx, y + 3, 1);
            fill_square(renderer, hue, x + dx, y + 4, 1);
            fill_square(renderer, INK, x + dx, y + 5, 1);
            for (int dy = 6; dy < 12; dy++) {
                if (bayer4(x + dx, y + dy) < 12 - dy) {
                    fill_square(renderer, hue, x + dx, y + dy, 1);
                }
            }
        }
        for (int i = 0; i < 4; i++) {
            lighting_glow(renderer, &sheet->lighting, GLOW_ICE, x - half + w / 8 + i * w / 4, y + 2, 90);
        }
    } else {
        for (int dx = -half + 4; dx < half - 4; dx += 5) {
            fill_row(renderer, x + dx, y, 2, 0x6c68a4);
        }
    }
    for (int side = -1; side <= 1; side += 2) {                          /* the posts it grows from */
        const int px = x + side * (half + 2);
        for (int dy = -10; dy < 8; dy++) {
            fill_row(renderer, px - 3, y + dy, 7, INK);
            fill_row(renderer, px - 2, y + dy, 5, SILVER);
            fill_square(renderer, SILVER_HI, px + 2, y + dy, 1);
            fill_square(renderer, SILVER_SH, px - 2, y + dy, 1);
        }
        for (int r = 0; r < 7; r++) {                                    /* a crystal on each */
            const int hw = r < 4 ? r : 6 - r;
            fill_row(renderer, px - hw - 1, y - 17 + r, 2 * hw + 3, INK);
            fill_row(renderer, px - hw, y - 17 + r, 2 * hw + 1, lit ? (r < 3 ? 0xffffff : 0xffa8d4) : (r < 3 ? 0x9c98cc : 0x524e8c));
        }
        if (lit) {
            lighting_glow(renderer, &sheet->lighting, GLOW_PRESENT_0, px, y - 14, 140);
        }
    }
}

/* The slim silver stems a bridge's posts stand on, down to whatever is below: nothing hangs in the air. */
static void bridge_stems(SDL_Renderer *renderer, const TileMap *map, const HallsProp *p, int x, int y, int w)
{
    for (int side = -1; side <= 1; side += 2) {
        const int col = ((int)p->x + side * (w / 2 + 2)) / TILE_SIZE;
        int row = ((int)p->y + 8) / TILE_SIZE;
        while (row < map->rows && !tilemap_is_solid(map, col, row) && tilemap_get(map, col, row) != TILE_SHELF) {
            row++;
        }
        const int foot = row < map->rows ? row * TILE_SIZE : SCREEN_H, px = x + side * (w / 2 + 2);
        for (int py = y + 8; py < foot; py++) {
            fill_row(renderer, px - 2, py, 5, INK);
            fill_square(renderer, SILVER_SH, px - 1, py, 1);
            fill_square(renderer, SILVER, px, py, 1);
            fill_square(renderer, SILVER_HI, px + 1, py, 1);
        }
        fill_row(renderer, px - 4, foot - 3, 9, INK);
        fill_row(renderer, px - 3, foot - 2, 7, SILVER);
        fill_row(renderer, px - 4, foot - 1, 9, SILVER_SH);
    }
}

void draw_halls_platforms(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_HALLS_PROPS; i++) {                  /* the stems first: they pass behind every span */
        const HallsProp *p = &game->halls.props.items[i];
        const int x = origin_x + to_pixel(p->x);
        if (p->active && p->kind == QPROP_BRIDGE && x > -(int)p->w && x < view_w + (int)p->w) {
            bridge_stems(renderer, &game->map, p, x, to_pixel(p->y), (int)p->w);
        }
    }
    for (int i = 0; i < MAX_HALLS_PROPS; i++) {
        const HallsProp *p = &game->halls.props.items[i];
        if (!p->active) {
            continue;
        }
        const int x = origin_x + to_pixel(p->x), y = to_pixel(p->y), w = (int)p->w;
        if (x < -w || x > view_w + w) {
            continue;
        }
        if (p->kind == QPROP_PLATFORM) {
            crystal(renderer, sheet, x, y, w, time);
        } else if (p->kind == QPROP_LIFT) {
            lift(renderer, sheet, x, y, w);
        } else if (p->kind == QPROP_BRIDGE) {
            bridge(renderer, sheet, x, y, w, p->state != 0, time);
        }
    }
}

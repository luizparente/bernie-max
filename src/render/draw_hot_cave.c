/*
 * draw_hot_cave.[ch] - The Hidden Cave Spring's picture (see draw_hot_cave.h).
 */
#include "render/draw_hot_cave.h"

#include <math.h>
#include <stdlib.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"
#include "render/draw_util.h"
#include "render/hot_house_art.h"
#include "render/snow_monkey_art.h"
#include "world/game_stage_clear.h"
#include "render/hot_puff.h"
#include "render/lighting.h"
#include "render/paint.h"

#define HOT_FLOOR_ROW (SCREEN_H / TILE_SIZE - 2)   /* the valley floor's row */
#define INK        0x14101e
#define WALL_DEEP  0x221a34
#define WALL       0x2e2444
#define WALL_LIT   0x443458
#define GLOW_JADE  0x2e6c6c
#define GLOW_JADE2 0x3c8c80
#define GLINT      0x9cf0d0
#define CANE_DEEP  0x3c5c34
#define CANE       0x6c9c48
#define CANE_LIT   0xb4d470
#define LACQUER    0xb83430
#define LACQUER_HI 0xf07048

/* One hollow: rows `roof..floor` of columns `first..last`: rough courses of dark rock, lit from below by the spring's own jade glow, stalactites under the roof. */
static void hollow(SDL_Renderer *renderer, int x0, int x1, int top, int bottom, int view_w, float time)
{
    for (int x = x0 > -1 ? x0 : -1; x < x1 && x <= view_w; x++) {
        const int wx = x - x0;
        const int tooth = (int)(hash2(wx / 5, 3, 0xca7eu) % 7u) + 2 - abs(wx % 5 - 2);
        for (int y = top; y < bottom; y++) {
            const int h = bottom - y;
            uint32_t rgb = (hash2(wx / 7 + (y / 6) % 2, y / 6, 0xbeefu) & 1u) ? WALL : WALL_DEEP;
            if (y % 6 == 0 || (wx + (y / 6) * 3) % 13 == 0) {
                rgb = WALL_DEEP;
            }
            if (h < 14 && (float)bayer4(x, y) < (1.0f - (float)h / 14.0f) * 16.0f) {
                rgb = h < 6 ? GLOW_JADE2 : GLOW_JADE;
            }
            if (y - top < tooth) {
                rgb = y - top == tooth - 1 ? WALL_LIT : INK;
            }
            fill_square(renderer, rgb, x, y, 1);
        }
        if (hash2(wx, 11, 0x61a5u) % 23u == 0u && fmodf(time * 0.6f + (float)(wx % 17) * 0.11f, 1.0f) < 0.5f) {
            fill_square(renderer, GLINT, x, top + 14 + (int)(hash2(wx, 5, 0x11u) % (uint32_t)(bottom - top - 20)), 1);
        }
    }
}

void draw_hot_cave_back(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    const HotLayout *lay = &game->hotsprings.layout;
    if (!game->hotsprings.curtain.present) {
        return;
    }
    const int top = (HOT_FLOOR_ROW - HOT_CAVE_ROWS) * TILE_SIZE, bottom = HOT_FLOOR_ROW * TILE_SIZE;
    const int first = origin_x + lay->cave_door_col * TILE_SIZE, last = origin_x + (lay->room_last + 1) * TILE_SIZE;
    if (last < 0 || first > view_w) {
        return;
    }
    hollow(renderer, first, origin_x + (lay->cave_last + 1) * TILE_SIZE, top, bottom, view_w, time);
    hollow(renderer, origin_x + lay->room_first * TILE_SIZE, last, top, bottom, view_w, time);
    for (int col = lay->cave_first + 3; col < lay->room_last; col += 6) {
        lighting_glow(renderer, &sheet->lighting, GLOW_WARM, origin_x + col * TILE_SIZE, bottom - 30, 90);
    }
}

/* The curtain: a column of steam pouring up over the mouth, three billows abreast; blown, it parts to both sides and thins away. */
static void curtain(SDL_Renderer *renderer, int x, int top, int bottom, float parted, float time)
{
    const float strength = 1.0f - parted;
    for (int k = 0; k < 52; k++) {
        const float rise = fmodf(time * 0.13f + (float)k * 0.0773f, 1.0f);
        const int lane = k % 4 - 2;
        const int side = lane >= 0 ? 1 : -1;
        const int px = x + 3 + lane * 7 + (int)lroundf(sinf(time * 1.3f + (float)k) * 2.0f) + (int)lroundf((float)side * parted * 30.0f);
        const int py = bottom - (int)(rise * (float)(bottom - top + 4));
        hot_puff(renderer, px, py, 7.0f + 4.0f * sinf(rise * 3.14159f), 0.9f, strength * (0.75f + 0.25f * sinf(rise * 3.14159f)), (k % 4 == 0) ? &k_hot_haze : &k_hot_steam, (uint32_t)k);
    }
}

/* The gate: bamboo poles lashed with red lacquer bands, drawn up into the rock. */
static void gate(SDL_Renderer *renderer, int x, int top, int bottom, float raised)
{
    const int end = bottom - (int)lroundf(raised * (float)(bottom - top));
    for (int pole = 0; pole < 3; pole++) {
        const int left = x + 1 + pole * 5;
        for (int y = top; y < end; y++) {
            const bool node = (end - y) % 12 == 4;
            fill_square(renderer, INK, left - 1, y, 1);
            fill_square(renderer, node ? CANE_DEEP : CANE_DEEP, left, y, 1);
            fill_square(renderer, node ? CANE_DEEP : CANE, left + 1, y, 1);
            fill_square(renderer, node ? CANE : CANE_LIT, left + 2, y, 1);
            fill_square(renderer, INK, left + 3, y, 1);
        }
    }
    for (int band = end - 8; band > top; band -= 24) {
        fill_row(renderer, x, band - 2, 16, INK);
        fill_row(renderer, x, band - 1, 16, LACQUER_HI);
        fill_row(renderer, x, band, 16, LACQUER);
        fill_row(renderer, x, band + 1, 16, LACQUER);
        fill_row(renderer, x, band + 2, 16, INK);
    }
}

static int rise_of(const HotBarrier *barrier)
{
    return (barrier->bottom_row + 1) * TILE_SIZE;
}

void draw_hot_cave_front(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time)
{
    const HotBarrier *steam = &game->hotsprings.curtain;
    const HotBarrier *bars = &game->hotsprings.gate;
    if (bars->present) {
        const int x = origin_x + bars->col * TILE_SIZE;
        const float raised = bars->open ? clampf(bars->time / HOT_GATE_TIME, 0.0f, 1.0f) : 0.0f;
        if (x > -20 && x < view_w + 4 && raised < 1.0f) {
            gate(renderer, x, bars->top_row * TILE_SIZE, rise_of(bars), raised);
        }
    }
    if (steam->present) {
        const int x = origin_x + steam->col * TILE_SIZE + TILE_SIZE / 2;
        const float parted = steam->open ? clampf(steam->time / HOT_CURTAIN_PART_TIME, 0.0f, 1.0f) : 0.0f;
        if (x > -60 && x < view_w + 60 && parted < 1.0f) {
            curtain(renderer, x, steam->top_row * TILE_SIZE, rise_of(steam), parted, time);
        }
    }
}

void draw_hot_finish(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    if (!game->hotsprings.present || !game_stage_cleared(game)) {
        return;
    }
    const int x = origin_x + game->hotsprings.layout.splash_col * TILE_SIZE;
    const int skin = (int)WATER_SURFACE_Y;
    lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, view_w * 2 / 3, 44, (int)(230.0f + 30.0f * sinf(time * 1.7f)));          /* the sun breaks over the valley */
    lighting_glow(renderer, &sheet->lighting, GLOW_WARM, view_w / 2, 70, 180);
    for (int i = 0; i < 2; i++) {
        const bool up = fmodf(time * 1.3f + (float)i * 0.55f, 1.0f) < 0.5f;
        const int cx = x + 12 + i * 24;
        hot_art_draw(renderer, up ? &art_snow_monkey_bath1 : &art_snow_monkey_bath0, k_snow_monkey_keys, cx, skin + 8 - (up ? 3 : 0), i == 1, 0x14101eu);
        fill_row(renderer, cx - 13, skin, 26, 0xfffcec);                                        /* the water closes over its middle */
        fill_row(renderer, cx - 13, skin + 1, 26, 0xc4f4dc);
        for (int y = 2; y < 9; y++) {
            fill_row(renderer, cx - 13, skin + y, 26, y < 5 ? 0x86dcc0 : 0x54b8ac);
        }
        for (int k = 0; k < 6; k++) {
            const float t = fmodf(time * 1.6f + (float)k * 0.17f + (float)i * 0.4f, 1.0f);
            fill_square(renderer, k % 2 == 0 ? 0xfffcecu : 0xb4ecd0u, cx + (k % 2 == 0 ? 1 : -1) * (6 + (int)(t * 12.0f)), skin - (int)(t * (1.0f - t) * 50.0f), 1 + (k % 3 == 0));
        }
    }
}

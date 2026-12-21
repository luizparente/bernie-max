/*
 * draw_fort_gate.c - The way into the Snow Fort (see draw_fort_gate.h).
 */
#include "render/draw_fort_gate.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/lighting.h"

#define INK        0x161432
#define SNOW_HI    0xfaf6ff
#define SNOW       0xe4eafa
#define SNOW_SH    0xb8c4e6
#define BRICK_HI   0xd8e4f4
#define BRICK_LIT  0xbccade
#define BRICK      0x98a8c8
#define BRICK_SH   0x7684ac
#define BRICK_DEEP 0x56628c
#define MORTAR     0x434d7c
#define STEEL_LT   0xa6b2cc
#define STEEL      0x707c9c
#define STEEL_DK   0x3a4264
#define ICE_LIT    0xc0e6f6
#define ICE        0x86bde2
#define GOLD       0xf4c658
#define GOLD_HOT   0xfff0b8
#define WARM_DEEP  0x3a2418
#define WARM       0x8a5a2c
#define WOOD       0x74502f
#define WOOD_LIT   0xa87850
#define RED        0xd8403c
#define RED_DARK   0x8a2430
#define VOID       0x0c0a1c

#define TOWER_W      22          /* each tower: this wide... */
#define TOWER_H      98          /* ...and this tall (to the foot of its battlements) */
#define WALL_H       66          /* the curtain wall between them */
#define MERLON_W     5
#define MERLON_GAP   3
#define MERLON_H     5
#define GATE_HALF    11          /* the opening: this many px each side of the middle... */
#define GATE_H       40          /* ...to the springing of its round head */
#define POLE_H       17          /* the standards' poles over the towers */

static unsigned grain(int x, int y)
{
    unsigned h = (unsigned)x * 73856093u ^ (unsigned)y * 19349663u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    return h ^ (h >> 15);
}

static void rect(SDL_Renderer *renderer, uint32_t rgb, int x, int y, int w, int h)
{
    for (int dy = 0; dy < h; dy++) {
        fill_row(renderer, x, y + dy, w, rgb);
    }
}

/* Ashlar from x0 (w wide) up from the floor (h tall): courses of six rows with staggered joints, lit on the right edge and in shadow on the left, a bright crown, inked round. */
static void ashlar(SDL_Renderer *renderer, int x0, int w, int h, int floor_y)
{
    for (int dy = 0; dy < h; dy++) {
        const int y = floor_y - 1 - dy;
        const int course = dy / 6;
        for (int dx = 0; dx < w; dx++) {
            const int x = x0 + dx;
            uint32_t colour = BRICK;
            const int joint = (dx + (course % 2) * 5 + course * 3) % 10;
            if (dy % 6 == 0 || joint == 0) {
                colour = MORTAR;
            } else if (dy % 6 == 5) {
                colour = BRICK_LIT;
            } else if (joint == 1) {
                colour = BRICK_LIT;
            } else if ((grain(x, y) & 15u) == 3u) {
                colour = BRICK_SH;
            }
            if (w - 1 - dx < 2) {
                colour = (dy % 6 == 0) ? BRICK : BRICK_HI;              /* the lit right edge */
            } else if (dx < 2) {
                colour = BRICK_DEEP;                                    /* the shaded left edge */
            } else if (dx < w / 3 && (dy + dx) % 4 == 0) {
                colour = BRICK_SH;                                      /* a dither of shade on the left side */
            }
            fill_square(renderer, colour, x, y, 1);
        }
    }
    rect(renderer, BRICK_HI, x0 + 2, floor_y - h, w - 4, 1);            /* the crown of the wall */
    for (int dy = 0; dy < h; dy++) {                                    /* the ink: one px round it */
        fill_square(renderer, INK, x0 - 1, floor_y - 1 - dy, 1);
        fill_square(renderer, INK, x0 + w, floor_y - 1 - dy, 1);
    }
    rect(renderer, INK, x0, floor_y - h - 1, w, 1);
}

/* Battlements along the top of a wall: merlons with snow on them and an ink round each. */
static void battlements(SDL_Renderer *renderer, int x0, int w, int top_y, int phase)
{
    for (int x = x0 + phase; x + MERLON_W <= x0 + w; x += MERLON_W + MERLON_GAP) {
        rect(renderer, INK, x - 1, top_y - MERLON_H - 1, MERLON_W + 2, MERLON_H + 2);
        rect(renderer, BRICK, x, top_y - MERLON_H, MERLON_W, MERLON_H);
        rect(renderer, BRICK_HI, x + MERLON_W - 1, top_y - MERLON_H, 1, MERLON_H);
        rect(renderer, BRICK_DEEP, x, top_y - MERLON_H + 1, 1, MERLON_H - 1);
        rect(renderer, SNOW_HI, x, top_y - MERLON_H - 1, MERLON_W, 1);
        rect(renderer, SNOW, x, top_y - MERLON_H, MERLON_W, 1);
    }
    rect(renderer, SNOW_SH, x0 + 2, top_y - 1, w - 4, 1);              /* the snow lying in the gaps */
}

/* A glowing arrow slit, `h` tall, its light a little unsteady. */
static void slit(SDL_Renderer *renderer, const SpriteSheet *sheet, int x, int y, int h, float flicker)
{
    rect(renderer, INK, x - 2, y - 1, 5, h + 2);
    rect(renderer, WARM_DEEP, x - 1, y, 3, h);
    rect(renderer, GOLD, x, y, 1, h);
    rect(renderer, GOLD_HOT, x, y + h / 3, 1, 2);
    lighting_glow(renderer, &sheet->lighting, GLOW_WARM, x, y + h / 2, (int)(40.0f * flicker));
}

/* A red standard on a pole planted in a tower's roof: a swallow-tailed flag flying to the left of it on the wind. */
static void standard(SDL_Renderer *renderer, int x, int roof_y, float time, int seed)
{
    rect(renderer, INK, x - 1, roof_y - POLE_H - 1, 3, POLE_H + 1);
    rect(renderer, WOOD, x, roof_y - POLE_H, 1, POLE_H);
    rect(renderer, WOOD_LIT, x + 1, roof_y - POLE_H, 1, POLE_H);
    for (int col = 1; col <= 11; col++) {
        const int ripple = (int)lroundf(sinf(time * 5.0f + (float)col * 0.6f + (float)seed) * (float)col * 0.12f);
        const int top = roof_y - POLE_H + 1 + ripple;
        const int tail = col > 8 ? (col - 8) : 0;                       /* the swallow tail: a notch cut into the last columns */
        const int rows = 8 - tail * 2;
        rect(renderer, INK, x - col, top - 1, 1, rows + 2);
        rect(renderer, col % 3 == 0 ? RED_DARK : RED, x - col, top, 1, rows);
        if (col < 11) {
            fill_square(renderer, RED_DARK, x - col, top + rows - 1, 1);
        }
    }
    rect(renderer, GOLD, x - 3, roof_y - POLE_H + 3, 2, 2);             /* the Baron's gold stud */
    fill_square(renderer, GOLD_HOT, x - 1, roof_y - POLE_H - 1, 1);     /* the finial's glint */
}

/* The gate: a round-headed opening in the curtain wall, black inside with the warm light of the courtyard on its floor, the portcullis half raised (iron bars ending in points), icicles under the arch. */
static void gate(SDL_Renderer *renderer, const SpriteSheet *sheet, int mid, int floor_y, float flicker)
{
    for (int dy = 0; dy < GATE_H + GATE_HALF; dy++) {
        const int half = dy < GATE_H ? GATE_HALF : (int)lroundf(sqrtf((float)(GATE_HALF * GATE_HALF - (dy - GATE_H) * (dy - GATE_H))));
        for (int dx = -half - 1; dx <= half + 1; dx++) {
            const int y = floor_y - 1 - dy;
            const bool edge = dx < -half || dx > half;
            const bool lit_floor = dy < 4 && (dx + dy) % 2 == 0;                      /* the courtyard's light on the threshold: a clean dither */
            fill_square(renderer, edge ? INK : (lit_floor ? WARM : (dy < 5 ? WARM_DEEP : VOID)), mid + dx, y, 1);
        }
    }
    for (int dy = 0; dy < GATE_H + GATE_HALF; dy += 6) {                    /* the arch's ring of lighter stones: a course round the head */
        const int half = dy < GATE_H ? GATE_HALF : (int)lroundf(sqrtf((float)(GATE_HALF * GATE_HALF - (dy - GATE_H) * (dy - GATE_H))));
        fill_square(renderer, BRICK_LIT, mid - half - 1, floor_y - 1 - dy, 1);
        fill_square(renderer, BRICK_HI, mid + half + 1, floor_y - 1 - dy, 1);
    }
    for (int bar = -GATE_HALF + 2; bar <= GATE_HALF - 2; bar += 4) {        /* the portcullis, lowered a third of the way down from the head */
        const int top = floor_y - GATE_H - GATE_HALF + (bar * bar > 60 ? 5 : 0);
        rect(renderer, INK, mid + bar - 1, top, 3, 20);
        rect(renderer, STEEL, mid + bar, top, 1, 19);
        rect(renderer, STEEL_LT, mid + bar + 1, top, 1, 18);
        fill_square(renderer, STEEL_DK, mid + bar, top + 19, 1);
    }
    for (int band = 0; band < 2; band++) {
        rect(renderer, STEEL_DK, mid - GATE_HALF + 1, floor_y - GATE_H - GATE_HALF + 7 + band * 8, GATE_HALF * 2 - 1, 1);
    }
    for (int k = -2; k <= 2; k += 2) {                                      /* icicles under the keystone */
        const int len = 3 + (k == 0 ? 2 : 0) + (int)(grain(k, 9) % 2u);
        for (int y = 0; y < len; y++) {
            rect(renderer, y < len - 1 ? ICE_LIT : ICE, mid + k * 3, floor_y - GATE_H - GATE_HALF + 20 + y, 1, 1);
        }
    }
    lighting_glow(renderer, &sheet->lighting, GLOW_WARM, mid, floor_y - 6, (int)(70.0f * flicker));
}

void draw_fort_gate(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    const int left = origin_x + (game->goal_col + FORT_GATE_COLS_AFTER_POLE) * TILE_SIZE;
    if (left > view_w + 8 || left + FORT_GATE_WIDTH < -8) {
        return;
    }
    const int floor_y = game->goal_row * TILE_SIZE;
    const int mid = left + FORT_GATE_WIDTH / 2;
    const float flicker = 0.92f + 0.06f * sinf(time * 8.0f) + 0.04f * sinf(time * 21.0f + 1.1f);

    ashlar(renderer, left + 1, FORT_GATE_WIDTH - 2, WALL_H, floor_y);                     /* the curtain wall... */
    battlements(renderer, left + 1, FORT_GATE_WIDTH - 2, floor_y - WALL_H, 2);
    ashlar(renderer, left + 1, TOWER_W, TOWER_H, floor_y);                                /* ...and the two towers either side of it */
    ashlar(renderer, left + FORT_GATE_WIDTH - 1 - TOWER_W, TOWER_W, TOWER_H, floor_y);
    battlements(renderer, left + 1, TOWER_W, floor_y - TOWER_H, 1);
    battlements(renderer, left + FORT_GATE_WIDTH - 1 - TOWER_W, TOWER_W, floor_y - TOWER_H, 1);
    gate(renderer, sheet, mid, floor_y, flicker);
    slit(renderer, sheet, left + 1 + TOWER_W / 2, floor_y - 70, 9, flicker);
    slit(renderer, sheet, left + FORT_GATE_WIDTH - 1 - TOWER_W / 2, floor_y - 70, 9, 1.0f + (1.0f - flicker));
    slit(renderer, sheet, left + 1 + TOWER_W / 2, floor_y - 44, 7, 1.0f + (1.0f - flicker));
    slit(renderer, sheet, left + FORT_GATE_WIDTH - 1 - TOWER_W / 2, floor_y - 44, 7, flicker);
    standard(renderer, left + 1 + TOWER_W / 2 + 4, floor_y - TOWER_H - MERLON_H - 1, time, 0);
    standard(renderer, left + FORT_GATE_WIDTH - 1 - TOWER_W / 2 + 4, floor_y - TOWER_H - MERLON_H - 1, time, 3);
    for (int x = left + 2; x < left + FORT_GATE_WIDTH - 2; x++) {                          /* the drifts along its foot */
        const int h = 1 + (int)(grain(x, 5) % 3u);
        fill_square(renderer, SNOW_HI, x, floor_y - h, 1);
        fill_square(renderer, SNOW_SH, x, floor_y - h + 1, 1);
    }
}

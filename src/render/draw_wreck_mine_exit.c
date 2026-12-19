/*
 * draw_wreck_mine_exit.[ch] - The Abandoned Mine's mouth at the start of the Icebound Wreck (see draw_wreck_mine_exit.h).
 */
#include "render/draw_wreck_mine_exit.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/lighting.h"

#define MID_X       20          /* the middle of the tunnel, px from the world's left edge */
#define HUMP_HALF   30
#define HUMP_HEIGHT 62
#define MOUTH_HALF  10
#define MOUTH_HIGH  34
#define INK         0x1c120c
#define ROCK        0x5e4230
#define ROCK_LIT    0x82604a
#define ROCK_DARK   0x3c281c
#define VOID        0x0a0504
#define WOOD        0x6e5238
#define WOOD_LIT    0xa8865a
#define WOOD_DARK   0x3e2a1e
#define SNOW        0xf4faff
#define SNOW_SHADE  0xa8c0d8
#define IRON        0x8a94a4

static unsigned grain(int x, int y)
{
    unsigned h = (unsigned)x * 73856093u ^ (unsigned)y * 19349663u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    return h ^ (h >> 15);
}

/* The floor under the exit: the top of the first solid tile in column 1. */
static int floor_of(const Game *game)
{
    for (int row = 0; row < game->map.rows; row++) {
        if (tilemap_is_solid(&game->map, 1, row)) {
            return row * TILE_SIZE;
        }
    }
    return (SCREEN_H / TILE_SIZE - 2) * TILE_SIZE;
}

static void hump(SDL_Renderer *renderer, int ox, int floor_y)
{
    for (int dy = 0; dy < HUMP_HEIGHT; dy++) {
        const float v = (float)dy / (float)HUMP_HEIGHT;
        const float half = (float)HUMP_HALF * sqrtf(fmaxf(1.0f - v * v * 0.9f, 0.0f));
        const int x0 = MID_X - (int)half;
        const int x1 = MID_X + (int)half;
        for (int x = x0; x <= x1; x++) {
            const unsigned g = grain(x, dy);
            uint32_t colour = ROCK;
            if (x1 - x < 4 || (g & 7) == 0) {
                colour = x < MID_X ? ROCK_LIT : ROCK_DARK;                 /* lit from the upper right: its right shoulder is the bright one */
                if (x1 - x < 4) {
                    colour = ROCK_LIT;
                } else if (x - x0 < 4) {
                    colour = ROCK_DARK;
                }
            } else if ((g & 15) == 5) {
                colour = ROCK_LIT;
            }
            if (dy >= HUMP_HEIGHT - 6 - (int)(g & 3)) {                  /* the snow cap, ragged at its lower edge */
                colour = (g & 3) == 0 ? SNOW_SHADE : SNOW;
            }
            if (x == x0 || x == x1 || dy == HUMP_HEIGHT - 1) {
                colour = INK;
            }
            fill_square(renderer, colour, ox + x, floor_y - 1 - dy, 1);
        }
    }
}

static void tunnel(SDL_Renderer *renderer, int ox, int floor_y)
{
    for (int dy = 0; dy < MOUTH_HIGH; dy++) {
        const float v = (float)dy / (float)MOUTH_HIGH;
        const int half = v < 0.82f ? MOUTH_HALF : (int)((float)MOUTH_HALF * sqrtf(fmaxf(1.0f - (v - 0.82f) * (v - 0.82f) / 0.0324f, 0.0f)));
        for (int x = MID_X - half; x <= MID_X + half; x++) {
            const bool lit = dy < 8 && (grain(x, dy) & 3) != 0;          /* the floor of it, warmed by the lantern */
            fill_square(renderer, lit ? 0x2a160c : (dy < 18 && (x + dy) % 3 == 0 ? 0x140a06 : VOID), ox + x, floor_y - 1 - dy, 1);
        }
    }
}

static void frame(SDL_Renderer *renderer, int ox, int floor_y)
{
    const int top = floor_y - MOUTH_HIGH;
    for (int side = -1; side <= 1; side += 2) {                          /* the two posts, 3 px wide, ink on the outside, a bright edge on the lit side */
        const int x = MID_X + side * (MOUTH_HALF + 2) - 1;
        for (int y = top - 2; y < floor_y; y++) {
            fill_square(renderer, INK, ox + x - 1, y, 1);
            fill_square(renderer, INK, ox + x + 3, y, 1);
            fill_square(renderer, side > 0 ? WOOD_LIT : WOOD, ox + x, y, 1);
            fill_square(renderer, WOOD, ox + x + 1, y, 1);
            fill_square(renderer, side > 0 ? WOOD : WOOD_DARK, ox + x + 2, y, 1);
        }
        for (int k = 0; k < 6; k++) {                                    /* a brace running up and in under the lintel */
            fill_square(renderer, WOOD, ox + MID_X + side * (MOUTH_HALF - k) - 1, top + 3 + k - 6 + 6, 2);
        }
    }
    for (int x = MID_X - MOUTH_HALF - 4; x <= MID_X + MOUTH_HALF + 4; x++) {     /* the lintel */
        fill_square(renderer, INK, ox + x, top - 5, 1);
        fill_square(renderer, INK, ox + x, top + 1, 1);
        fill_square(renderer, x > MID_X ? WOOD_LIT : WOOD, ox + x, top - 4, 1);
        fill_square(renderer, WOOD, ox + x, top - 3, 1);
        fill_square(renderer, WOOD, ox + x, top - 2, 1);
        fill_square(renderer, WOOD_DARK, ox + x, top - 1, 1);
        fill_square(renderer, WOOD_DARK, ox + x, top, 1);
        if ((x & 7) == 3) {
            fill_square(renderer, IRON, ox + x, top - 3, 1);              /* a bolt */
        }
        if (x % 6 == 0 && x > MID_X - MOUTH_HALF - 2) {                   /* an icicle hanging from it */
            const int len = 2 + (int)(grain(x, 3) & 3);
            for (int k = 0; k < len; k++) {
                fill_square(renderer, k < len - 1 ? SNOW : SNOW_SHADE, ox + x, top + 2 + k, 1);
            }
        }
        fill_square(renderer, SNOW, ox + x, top - 6, 1);                  /* snow lies on the beam */
    }
}

static void rails(SDL_Renderer *renderer, int ox, int floor_y)
{
    for (int x = MID_X - 8; x < MID_X + 40; x++) {
        if (x > MID_X + 30 && (grain(x, 9) & 1u) == 0) {
            continue;                                                     /* the broken end */
        }
        fill_square(renderer, INK, ox + x, floor_y - 3, 1);
        fill_square(renderer, IRON, ox + x, floor_y - 2, 1);
    }
    for (int x = MID_X - 7; x < MID_X + 36; x += 6) {                    /* the sleepers */
        fill_row(renderer, ox + x, floor_y - 1, 3, WOOD_DARK);
        fill_row(renderer, ox + x, floor_y - 1, 2, WOOD);
    }
    for (int x = MID_X + 12; x < MID_X + 22; x++) {                       /* a drift of snow over the sleepers */
        fill_square(renderer, (x & 1) ? SNOW : SNOW_SHADE, ox + x, floor_y - 2, 1);
    }
}

static void board(SDL_Renderer *renderer, int ox, int floor_y)
{
    const int x = MID_X + MOUTH_HALF + 5;
    const int y = floor_y - MOUTH_HIGH + 6;
    for (int dy = 0; dy < 8; dy++) {                                      /* a plank sign hung off the right post, with a pickaxe */
        for (int dx = 0; dx < 11; dx++) {
            const bool edge = dx == 0 || dx == 10 || dy == 0 || dy == 7;
            fill_square(renderer, edge ? INK : (dy < 3 ? WOOD_LIT : WOOD), ox + x + dx, y + dy, 1);
        }
    }
    for (int k = 0; k < 5; k++) {
        fill_square(renderer, IRON, ox + x + 2 + k, y + 5 - (k > 2 ? 4 - k : k) + 0, 1);       /* the pick's head */
        fill_square(renderer, 0xc4ccd8, ox + x + 5, y + 2 + k / 2, 1);
    }
    fill_square(renderer, WOOD_DARK, ox + x + 5, y + 4, 1);
    fill_square(renderer, WOOD_DARK, ox + x + 5, y + 5, 1);
}

static void lantern(SDL_Renderer *renderer, const SpriteSheet *sheet, int ox, int floor_y, float time)
{
    const int top = floor_y - MOUTH_HIGH;
    const int sway = (int)lroundf(1.2f * sinf(time * 1.6f));
    const int x = MID_X + 5 + sway;
    for (int k = 0; k < 5; k++) {
        fill_square(renderer, IRON, ox + MID_X + 5 + (k > 3 ? sway : 0), top + 2 + k, 1);       /* its chain */
    }
    fill_square(renderer, INK, ox + x - 2, top + 6, 5);
    fill_square(renderer, 0xe0b040, ox + x - 1, top + 7, 3);
    fill_square(renderer, 0xfff0a0, ox + x, top + 8, 1);
    lighting_glow(renderer, &sheet->lighting, GLOW_WARM, ox + x, top + 9, (int)(120.0f + 25.0f * sinf(time * 5.3f) + 12.0f * sinf(time * 9.1f)));
}

void draw_wreck_mine_exit(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)view_w;
    if (origin_x + MID_X + HUMP_HALF < -2 || origin_x > view_w) {
        return;                                                         /* far to the left of the screen (he has walked on) */
    }
    const int floor_y = floor_of(game);
    hump(renderer, origin_x, floor_y);
    tunnel(renderer, origin_x, floor_y);
    rails(renderer, origin_x, floor_y);
    frame(renderer, origin_x, floor_y);
    board(renderer, origin_x, floor_y);
    lantern(renderer, sheet, origin_x, floor_y, time);
}

/*
 * draw_halls_shardfall.[ch] - Falling crystal in the halls (see draw_halls_shardfall.h).
 */
#include "render/draw_halls_shardfall.h"

#include <math.h>

#include "render/draw_util.h"

#define INK     0x1c1640
#define FALL    420.0f      /* px/s^2 */
#define SHATTER 0.25f       /* seconds the chips fly */

/* One shard in one of its four turns, its middle at (x, y). */
static void shard(SDL_Renderer *renderer, int x, int y, int turn, int tone)
{
    static const char *const k_turns[4][9] = {
        { "....k....", "...kWk...", "...kWmk..", "..kWWmk..", "..kWmmk..", "..kWmdk..", "...kmdk..", "...kdk...", "....k...." },
        { "......kk.", ".....kWWk", "....kWWmk", "...kWWmk.", "..kWmmk..", ".kWmmk...", "kWmdk....", "kmdk.....", ".kk......" },
        { ".........", ".........", "..kkkkk..", ".kWWWWWk.", "kWWmmmmdk", ".kmmdddk.", "..kkkkk..", ".........", "........." },
        { ".kk......", "kWWk.....", "kmWWk....", ".kmWWk...", "..kmmWk..", "...kmmWk.", "....kdmWk", ".....kdmk", "......kk." },
    };
    static const uint32_t k_mid[3] = { 0x8cc8f4, 0xc0a0f4, 0xff9ccc }, k_deep[3] = { 0x4476c0, 0x7454c0, 0xc0508c };
    for (int row = 0; row < 9; row++) {
        for (int col = 0; col < 9; col++) {
            const char c = k_turns[turn][row][col];
            if (c != '.') {
                fill_square(renderer, c == 'k' ? INK : (c == 'W' ? 0xf4fcff : (c == 'm' ? k_mid[tone] : k_deep[tone])), x - 4 + col, y - 4 + row, 1);
            }
        }
    }
}

void draw_halls_shardfall(SDL_Renderer *renderer, int cx, int top_y, int floor_y, float age)
{
    static const struct { int dx; float wait; int tone; } k_drop[HALLS_SHARDFALL_SHARDS] = {
        { -18, 0.10f, 0 }, { -7, 0.00f, 2 }, { 2, 0.16f, 0 }, { 11, 0.05f, 1 }, { 20, 0.22f, 0 },
    };
    for (int i = 0; i < HALLS_SHARDFALL_SHARDS; i++) {
        const float t = age - k_drop[i].wait;
        if (t < 0.0f) {
            continue;
        }
        const float hit = sqrtf(2.0f * (float)(floor_y - 5 - top_y) / FALL);
        const int x = cx + k_drop[i].dx;
        if (t < hit) {
            const int y = top_y + (int)(0.5f * FALL * t * t);
            shard(renderer, x, y, ((int)(t * 14.0f) + i) % 4, k_drop[i].tone);
            for (int k = 7; k < 7 + (int)(t * 30.0f) && y - k > top_y; k += 3) {
                fill_square(renderer, 0xd8ecff, x, y - k, 1);            /* the streak above it */
            }
            continue;
        }
        const float since = t - hit;
        if (since >= SHATTER) {
            continue;
        }
        const float f = since / SHATTER;
        for (int k = 0; k < 6; k++) {                                    /* chips thrown up and out */
            const float a = 0.35f + (float)k * 0.49f;
            const int px = x + (int)lroundf(cosf(a) * (4.0f + 12.0f * f));
            const int py = floor_y - 2 - (int)lroundf(sinf(a) * 14.0f * f - 8.0f * f * f);
            fill_square(renderer, INK, px - 1, py - 1, 3);
            fill_square(renderer, k % 2 ? 0xf4fcff : 0x8cc8f4, px, py, f < 0.6f ? 2 : 1);
        }
        const int arm = 5 - (int)(f * 5.0f);
        for (int k = -arm; k <= arm; k++) {                              /* the glint where it struck */
            fill_square(renderer, 0xffffff, x + k, floor_y - 3, 1);
            fill_square(renderer, 0xffffff, x, floor_y - 3 + (k < 2 ? k : 1), 1);
        }
    }
}

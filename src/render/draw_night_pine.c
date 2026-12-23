/*
 * draw_night_pine.c - See draw_night_pine.h.
 */
#include "render/draw_night_pine.h"

#include "core/mathutil.h"
#include "core/tuning.h"
#include "render/draw_night_stamp.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/sprite_tree.h"
#include "render/sprites.h"
#include "render/soft_glow.h"
#include "world/tree.h"

#define STRINGS 4               /* garlands of bulbs round a tree */
#define BULB_STEP 5             /* px from one bulb to the next along a garland */

static void paint(SDL_Surface *s, int x, int y, int arg)
{
    tree_paint(s, x, y, arg / TREE_LOOKS, arg % TREE_LOOKS, false);
}

static void bulbs(SDL_Renderer *renderer, const NightStamp *tree, int left, int top, int tall, uint32_t seed, float time)
{
    static const uint32_t k_colour[4] = { 0xff4a50u, 0xffd848u, 0x5cc8ffu, 0xff86dcu };
    for (int string = 0; string < STRINGS; string++) {
        const int from = TREE_PAD_TOP + tall * (2 + 2 * string) / (2 * STRINGS + 3);
        int n = 0;
        for (int x = 1 + (string * 2 + (int)(seed % 3u)) % BULB_STEP; x < tree->w - 2; x += BULB_STEP, n++) {
            const int y = from + (x - tree->w / 2) / 3 + (n % 2);                  /* it slopes round the tree and sags between hooks */
            if (!night_stamp_inked(tree, x - 1, y) || !night_stamp_inked(tree, x + 2, y + 1)) {
                continue;                                                           /* off the boughs: nothing hangs in the air */
            }
            const uint32_t colour = k_colour[(n + string) % 4];
            const bool on = (n + string * 2 + (int)(time * 3.0f)) % 4 != 0;
            if (on) {
                soft_glow_draw(renderer, (SDL_Rect){ left + x, top + y, 2, 2 }, 3, colour, 70.0f);
            }
            fill_square(renderer, on ? colour : rgb_mix(colour, 0x10202cu, 150), left + x, top + y, 2);
            if (on) {
                fill_square(renderer, 0xffffffu, left + x, top + y, 1);
                fill_square(renderer, rgb_mix(colour, 0x1a4239u, 150), left + x, top + y + 2, 1);       /* its light on the needles under it */
            }
        }
    }
}

static void star(SDL_Renderer *renderer, int cx, int cy)
{
    soft_glow_draw(renderer, (SDL_Rect){ cx - 2, cy - 2, 5, 5 }, 9, 0xffd848u, 96.0f);
    static const char *const k_rows[9] = { "....k....", "...kWk...", "...kYk...", "kkkkYkkkk", "kYYYWYYok", ".kkYYYkk.", "..kYYYk..", "..kYkok..", "..kk.kk.." };
    for (int r = 0; r < 9; r++) {
        for (int c = 0; c < 9; c++) {
            const char ch = k_rows[r][c];
            if (ch != '.') {
                fill_square(renderer, ch == 'k' ? 0x3a2408u : (ch == 'W' ? 0xfffff0u : (ch == 'o' ? 0xe89c20u : 0xffd848u)), cx - 4 + c, cy - 4 + r, 1);
            }
        }
    }
}

void draw_night_pine(SDL_Renderer *renderer, int mid, int base, int size, int look, int haze, bool dressed, float time)
{
    static NightStamp trees[TREE_SIZES * TREE_LOOKS];
    size = clampi(size, 0, TREE_SIZES - 1);
    look = clampi(look, 0, TREE_LOOKS - 1);
    NightStamp *tree = &trees[size * TREE_LOOKS + look];
    const int tall = tree_height(size);
    if (night_stamp_paint(tree, paint, size * TREE_LOOKS + look, tree_width(size) + 2 * TREE_PAD_X, TREE_PAD_TOP + tall + TREE_PAD_BELOW)) {        /* (no surface: no tree) */
        const int left = mid - tree->w / 2, top = base - (TREE_PAD_TOP + tall);
        night_stamp_draw(renderer, tree, left, top, false, haze);
        if (dressed) {
            bulbs(renderer, tree, left, top, tall, (uint32_t)(size * 7 + look), time);
            star(renderer, left + tree->w / 2, top + TREE_PAD_TOP - 1);
        }
    }
}

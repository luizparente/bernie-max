/*
 * draw_wreck_movers.[ch] - The Icebound Wreck's hoists and booms (see draw_wreck_movers.h).
 */
#include "render/draw_wreck_movers.h"

#include "core/config.h"
#include "core/tuning.h"
#include "render/draw_util.h"

#define OUTLINE   0x120c0a
#define WOOD_LIT  0xa8865a
#define WOOD      0x6e5238
#define WOOD_DARK 0x3e2a1e
#define IRON      0x4a4e5a
#define IRON_LIT  0x8a93a6
#define ROPE_LIT  0xc8b078
#define ROPE      0x8a7048
#define FROST     0xe4f6fc
#define GOLD      0xd4a838
#define BOOM_RISE 22                /* px: the trolley line a boom hangs from, over the planks */

/* A rope from y0 down to y1 at x: twisted (the strands alternate), dark on its left. */
static void rope(SDL_Renderer *renderer, int x, int y0, int y1)
{
    for (int y = y0; y < y1; y++) {
        fill_square(renderer, OUTLINE, x - 1, y, 1);
        fill_square(renderer, (y / 2) % 2 == 0 ? ROPE_LIT : ROPE, x, y, 1);
    }
}

/* A cargo crate on two ropes: planks on top (lit, with a rim of frost), slats and an iron band under them, bolted corners. */
static void hoist(SDL_Renderer *renderer, int x, int y, int w)
{
    const int h = (int)MOVER_THICK + WRECK_MOVER_BODY_PX;
    rope(renderer, x + 4, 0, y);
    rope(renderer, x + w - 5, 0, y);
    for (int py = 0; py < h; py++) {
        for (int px = 0; px < w; px++) {
            uint32_t rgb;
            if (py == 0) {
                rgb = FROST;
            } else if (py < 3) {
                rgb = WOOD_LIT;
            } else if (py < (int)MOVER_THICK) {
                rgb = px % 8 == 7 ? WOOD_DARK : WOOD;
            } else if (py == h - 1) {
                rgb = OUTLINE;
            } else {
                rgb = px % 6 == 5 ? WOOD_DARK : (px > w - 6 ? WOOD : WOOD_LIT);
                if (py == (int)MOVER_THICK + WRECK_MOVER_BODY_PX / 2 - 1) {
                    rgb = IRON_LIT;                                                 /* the iron band round it */
                } else if (py == (int)MOVER_THICK + WRECK_MOVER_BODY_PX / 2) {
                    rgb = IRON;
                }
            }
            if ((px == 0 || px == w - 1) && py > 0) {
                rgb = OUTLINE;
            }
            fill_square(renderer, rgb, x + px, y + py, 1);
        }
    }
    fill_square(renderer, GOLD, x + 2, y + (int)MOVER_THICK + 1, 1);                    /* bolts at the corners */
    fill_square(renderer, GOLD, x + w - 3, y + (int)MOVER_THICK + 1, 1);
    fill_square(renderer, GOLD, x + 2, y + h - 3, 1);
    fill_square(renderer, GOLD, x + w - 3, y + h - 3, 1);
}

/* A boom: a round spar (lit along its top, with seizings) hung from a trolley line that runs the whole length of its travel. */
static void boom(SDL_Renderer *renderer, const Mover *mover, int origin_x, int x, int y, int w)
{
    const int line_y = y - BOOM_RISE;
    const int x0 = origin_x + (int)mover->from.x + 6;
    const int x1 = origin_x + (int)mover->to.x + w - 6;
    for (int lx = x0; lx <= x1; lx++) {                                                 /* the line it runs on, with a sag of frost */
        fill_square(renderer, OUTLINE, lx, line_y - 1, 1);
        fill_square(renderer, (lx / 3) % 2 == 0 ? ROPE_LIT : ROPE, lx, line_y, 1);
        if (lx % 7 == 0) {
            fill_square(renderer, FROST, lx, line_y - 2, 1);
        }
    }
    for (int side = 0; side < 2; side++) {                                              /* the two hangers, and the little wheel they hang from */
        const int hx = side == 0 ? x + 6 : x + w - 7;
        rope(renderer, hx, line_y + 1, y);
        fill_square(renderer, OUTLINE, hx - 2, line_y - 2, 5);
        fill_square(renderer, IRON_LIT, hx - 1, line_y - 1, 3);
        fill_square(renderer, IRON, hx, line_y, 1);
    }
    const int h = (int)MOVER_THICK;
    for (int py = 0; py < h; py++) {
        for (int px = 0; px < w; px++) {
            const bool end = px < 2 || px > w - 3;
            if (end && (py == 0 || py == h - 1)) {
                continue;                                                                /* the spar's ends are rounded */
            }
            uint32_t rgb = py == 0 ? FROST : (py < 2 ? WOOD_LIT : (py < h - 1 ? WOOD : WOOD_DARK));
            if (py == h - 1 || px == 0 || px == w - 1) {
                rgb = OUTLINE;
            } else if (px % 12 == 5 || px % 12 == 6) {
                rgb = py == 0 ? ROPE_LIT : ROPE;                                          /* a rope seizing */
            }
            fill_square(renderer, rgb, x + px, y + py, 1);
        }
    }
}

void draw_wreck_movers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    (void)time;
    if (!game->wreck.present) {
        return;
    }
    for (int i = 0; i < MAX_MOVERS; i++) {
        const Mover *mover = &game->workshop.movers.items[i];
        if (!mover->active) {
            continue;
        }
        const int x = origin_x + to_pixel(mover->pos.x);
        const int y = to_pixel(mover->pos.y);
        const int w = (int)mover->width;
        const bool is_boom = mover->kind == MOVER_CATWALK;
        const int reach_l = is_boom ? origin_x + (int)mover->from.x : x;                  /* a boom's line is as long as its travel */
        const int reach_r = is_boom ? origin_x + (int)mover->to.x + w : x + w;
        if (reach_l > view_w + 4 || reach_r < -4) {
            continue;
        }
        if (is_boom) {
            boom(renderer, mover, origin_x, x, y, w);
        } else {
            hoist(renderer, x, y, w);
        }
    }
}

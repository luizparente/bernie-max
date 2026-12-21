/*
 * draw_drawbridges.[ch] - The Snow Fort's drawbridges (see draw_drawbridges.h).
 */
#include "render/draw_drawbridges.h"

#include <math.h>

#include "core/config.h"
#include "core/tuning.h"
#include "render/draw_fort_lever.h"
#include "render/draw_util.h"

#define OUTLINE   0x141830
#define WOOD      0x6e4a32
#define WOOD_LIT  0x93694a
#define WOOD_DARK 0x432d22
#define IRON      0x5a6478
#define IRON_LIT  0xaab6cc
#define STONE     0x8a98ae
#define STONE_LIT 0xc4d2e4
#define STONE_DRK 0x56627a
#define FROST     0xf4fbff
#define PILLAR_UP 46            /* px: the gate pillar the chains hang from stands this far over the floor */
#define LEAF_THICK 6
#define RAISED_DEG 82.0f

/* The gate pillar on the far bank: snow-brick with a pulley wheel at its top. */
static void pillar(SDL_Renderer *renderer, int x, int floor_y)
{
    const int w = 8;
    for (int py = 0; py < PILLAR_UP; py++) {
        for (int px = 0; px < w; px++) {
            uint32_t rgb = (py / 6 + px / 4) % 2 == 0 ? STONE : STONE_LIT;
            if (px == 0 || px == w - 1) {
                rgb = OUTLINE;
            } else if (px > w - 3) {
                rgb = STONE_DRK;
            } else if (py % 6 == 5) {
                rgb = STONE_DRK;
            } else if (py == 0) {
                rgb = FROST;
            }
            fill_square(renderer, rgb, x + px, floor_y - PILLAR_UP + py, 1);
        }
    }
    fill_square(renderer, OUTLINE, x - 1, floor_y - PILLAR_UP - 3, 6);                 /* the pulley */
    fill_square(renderer, IRON_LIT, x, floor_y - PILLAR_UP - 2, 4);
    fill_square(renderer, IRON, x + 1, floor_y - PILLAR_UP - 1, 2);
}

static void chain(SDL_Renderer *renderer, int x0, int y0, int x1, int y1)
{
    const int n = (int)fmaxf(fabsf((float)(x1 - x0)), fabsf((float)(y1 - y0)));
    for (int i = 0; i <= n; i++) {
        const int x = x0 + (x1 - x0) * i / (n > 0 ? n : 1);
        const int y = y0 + (y1 - y0) * i / (n > 0 ? n : 1);
        fill_square(renderer, i % 3 == 2 ? OUTLINE : IRON_LIT, x, y, 1);
    }
}

/* The leaf: planks along its length (seams every 6 px, iron straps every 24), a frosted top edge, hinged at (hx, hy) and `angle` radians up from lying across the gap (towards the left). */
static void leaf(SDL_Renderer *renderer, int hx, int hy, int len, float angle)
{
    const float c = cosf(angle);
    const float s = sinf(angle);
    for (int along = 0; along < len; along++) {
        for (int t = 0; t < LEAF_THICK; t++) {
            const float px = (float)hx - c * (float)along + s * (float)t;                /* t runs from the top face (0) down into the leaf */
            const float py = (float)hy - s * (float)along + c * (float)t;
            uint32_t rgb = t == 0 ? FROST : (t < 2 ? WOOD_LIT : (t < LEAF_THICK - 1 ? WOOD : WOOD_DARK));
            if (along % 6 == 5) {
                rgb = WOOD_DARK;
            } else if (along % 24 < 3 && t > 0) {
                rgb = IRON;
            }
            if (along == 0 || along == len - 1 || t == LEAF_THICK - 1) {
                rgb = OUTLINE;
            }
            fill_square(renderer, rgb, (int)lroundf(px), (int)lroundf(py), 1);
        }
    }
}

void draw_drawbridges(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    if (!game->fort.present) {
        return;
    }
    for (int i = 0; i < MAX_DRAWBRIDGES; i++) {
        const Drawbridge *bridge = &game->fort.bridges.items[i];
        if (!bridge->active) {
            continue;
        }
        const int x0 = origin_x + bridge->first_col * TILE_SIZE;
        const int x1 = x0 + bridge->cols * TILE_SIZE;
        if (x1 < -TILE_SIZE * 3 || x0 > view_w + TILE_SIZE * 3) {
            continue;
        }
        const int floor_y = bridge->row * TILE_SIZE;
        const float lowered = drawbridge_lowered(bridge);
        const float angle = (1.0f - lowered) * RAISED_DEG * 3.14159265f / 180.0f;
        const int len = bridge->cols * TILE_SIZE;
        pillar(renderer, x1 + 2, floor_y);
        leaf(renderer, x1 - 1, floor_y - 1, len, angle);
        const int tip_x = x1 - 1 - (int)lroundf(cosf(angle) * (float)len);
        const int tip_y = floor_y - 1 - (int)lroundf(sinf(angle) * (float)len);
        chain(renderer, tip_x + 2, tip_y, x1 + 3, floor_y - PILLAR_UP - 2);
        chain(renderer, tip_x + 4, tip_y + 2, x1 + 5, floor_y - PILLAR_UP - 1);
        const Rect lever = drawbridge_lever_rect(bridge);
        draw_fort_lever(renderer, origin_x + (int)(lever.x + lever.w / 2.0f), floor_y, bridge->state == BRIDGE_RAISED ? 0.0f : 1.0f, time);
    }
}

/*
 * draw_movers.[ch] - The Elf Workshop's moving platforms (see draw_movers.h).
 */
#include "render/draw_movers.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"

#define OUTLINE    0x1e1008
#define IRON_DEEP  0x1a1822
#define IRON_DARK  0x2a2634
#define IRON       0x42394e
#define IRON_LIT   0x645874
#define IRON_HI    0x8e82a0
#define BRASS      0xd9a22e
#define BRASS_LIT  0xf6d062
#define BRASS_DEEP 0x7a5418
#define WOOD_DEEP  0x3a2214
#define WOOD_DARK  0x573520
#define WOOD       0x7a4e2c
#define WOOD_LIT   0x9c6a3c
#define STEEL      0xd8dce8
#define STEEL_DARK 0x8a8aa0

/* A plank-and-iron slab `w` wide and MOVER_THICK deep: lit on top, shaded under, rivets, rounded ends. */
static void paint_slab(SDL_Renderer *renderer, int x, int y, int w, bool wooden)
{
    const int h = (int)MOVER_THICK;
    for (int py = 0; py < h; py++) {
        for (int px = 0; px < w; px++) {
            uint32_t rgb;
            if (py == 0) {
                rgb = wooden ? BRASS_LIT : IRON_HI;
            } else if (py == h - 1) {
                rgb = OUTLINE;
            } else if (wooden) {
                rgb = py < 2 ? WOOD_LIT : (py < 4 ? WOOD : WOOD_DARK);
                if (px % 8 == 7) {
                    rgb = WOOD_DEEP;
                }
            } else {
                rgb = (px + py) % 4 < 2 ? IRON_DARK : IRON;
                if (py == 1) {
                    rgb = IRON_LIT;
                }
            }
            if ((px == 0 || px == w - 1) && py > 0) {
                rgb = OUTLINE;
            }
            fill_square(renderer, rgb, x + px, y + py, 1);
        }
    }
    fill_square(renderer, wooden ? IRON_HI : BRASS_LIT, x + 2, y + 2, 1);
    fill_square(renderer, wooden ? IRON_HI : BRASS_LIT, x + w - 3, y + 2, 1);
}

/* A chain hanging from the top of the screen to y: links alternate in width. */
static void paint_chain(SDL_Renderer *renderer, int x, int y)
{
    for (int py = 0; py < y; py++) {
        const bool wide = (py / 2) % 2 == 0;
        fill_square(renderer, wide ? IRON_HI : IRON, x, py, 1);
        fill_square(renderer, wide ? IRON_DARK : IRON_DEEP, x + 1, py, 1);
        if (wide) {
            fill_square(renderer, IRON_DEEP, x - 1, py, 1);
        }
    }
}

/* A filled disc, one row at a time. */
static void paint_disc(SDL_Renderer *renderer, int cx, int cy, int r, uint32_t rgb)
{
    for (int dy = -r; dy <= r; dy++) {
        const int half = (int)floorf(sqrtf((float)(r * r - dy * dy)) + 0.5f);
        fill_row(renderer, cx - half, cy + dy, 2 * half + 1, rgb);
    }
}

/* A gear platform: a big brass-toothed wheel on the wall behind (its middle is `from`), an iron arm from the hub out to the plank riding its rim, the plank on it. */
static void paint_gear(SDL_Renderer *renderer, const Mover *mover, int origin_x, int x, int y, int w)
{
    const int cx = origin_x + to_pixel(mover->from.x);
    const int cy = to_pixel(mover->from.y);
    const int r = (int)mover->radius;
    const float turned = atan2f((float)y - (float)cy, (float)(x + w / 2 - cx));
    paint_disc(renderer, cx, cy, r + 5, OUTLINE);                                    /* teeth round the rim, turning with the arm */
    for (int k = 0; k < 16; k++) {
        const float a = turned + (float)k * 6.2831853f / 16.0f;
        paint_disc(renderer, cx + (int)floorf(cosf(a) * (float)(r + 3)), cy + (int)floorf(sinf(a) * (float)(r + 3)), 3, k % 2 ? BRASS : BRASS_LIT);
    }
    paint_disc(renderer, cx, cy, r - 1, BRASS_DEEP);                                  /* a brass rim round an iron face, lit from the upper right */
    paint_disc(renderer, cx + 1, cy - 1, r - 3, IRON_DARK);
    paint_disc(renderer, cx + 2, cy - 2, r - 8, IRON);
    paint_disc(renderer, cx + 4, cy - 4, r - 18, IRON_LIT);
    for (int k = 0; k < 5; k++) {                                                    /* five spoke holes */
        const float a = turned * 0.5f + (float)k * 6.2831853f / 5.0f;
        paint_disc(renderer, cx + (int)floorf(cosf(a) * (float)(r - 17)), cy + (int)floorf(sinf(a) * (float)(r - 17)), 4, IRON_DEEP);
    }
    for (int d = 0; d < (int)hypotf((float)(x + w / 2 - cx), (float)(y - cy)); d++) {   /* the arm, from the hub to the plank, steel with a lit edge */
        const int ax = cx + (int)floorf(cosf(turned) * (float)d);
        const int ay = cy + (int)floorf(sinf(turned) * (float)d);
        fill_square(renderer, OUTLINE, ax - 2, ay - 2, 5);
        fill_square(renderer, STEEL_DARK, ax - 1, ay - 1, 3);
        fill_square(renderer, STEEL, ax, ay - 1, 1);
    }
    paint_disc(renderer, cx, cy, 6, OUTLINE);                                         /* the hub */
    paint_disc(renderer, cx, cy, 5, BRASS);
    paint_disc(renderer, cx + 1, cy - 1, 2, BRASS_LIT);
}

void draw_movers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    (void)time;
    for (int i = 0; i < MAX_MOVERS; i++) {
        const Mover *mover = &game->workshop.movers.items[i];
        if (!mover->active) {
            continue;
        }
        const int x = origin_x + to_pixel(mover->pos.x);
        const int y = to_pixel(mover->pos.y);
        const int w = (int)mover->width;
        if (x > view_w + 4 || x + w < -4) {
            continue;
        }
        switch (mover->kind) {
        case MOVER_LIFT:
            paint_chain(renderer, x + 3, y);
            paint_chain(renderer, x + w - 5, y);
            paint_slab(renderer, x, y, w, true);
            break;
        case MOVER_GEAR:
            paint_gear(renderer, mover, origin_x, x, y, w);
            paint_slab(renderer, x, y, w, true);
            break;
        case MOVER_PISTON: {
            const int floor_y = (game->map.rows - 2) * TILE_SIZE;           /* the level's floor */
            fill_row(renderer, x + w / 2 - 4, floor_y - 9, 8, OUTLINE);                  /* the housing on the floor */
            fill_row(renderer, x + w / 2 - 3, floor_y - 8, 6, IRON);
            fill_row(renderer, x + w / 2 - 3, floor_y - 8, 6, IRON_LIT);
            for (int py = y + (int)MOVER_THICK; py < floor_y - 9; py++) {              /* the rod, lit on the right */
                fill_square(renderer, OUTLINE, x + w / 2 - 2, py, 1);
                fill_square(renderer, STEEL_DARK, x + w / 2 - 1, py, 1);
                fill_square(renderer, STEEL, x + w / 2, py, 1);
                fill_square(renderer, OUTLINE, x + w / 2 + 1, py, 1);
            }
            paint_slab(renderer, x, y, w, false);
            break;
        }
        default:
            paint_slab(renderer, x, y, w, false);
            fill_row(renderer, x + 3, y + (int)MOVER_THICK, w - 6, IRON_DEEP);          /* the rail it rides on, under it */
            break;
        }
    }
}

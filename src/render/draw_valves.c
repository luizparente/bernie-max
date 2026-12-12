/*
 * draw_valves.[ch] - The Elf Workshop's valve wheels and levers (see draw_valves.h).
 */
#include "render/draw_valves.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/lighting.h"

#define OUTLINE    0x1e1008
#define BRASS_DARK 0x8a5a14
#define BRASS      0xd9a22e
#define BRASS_LIT  0xf6d062
#define BRASS_HI   0xfff2a8
#define RED        0xd0303a
#define RED_LIT    0xff7a72
#define RED_DARK   0x8a1c2e
#define STEAM_WHITE 0xfff6ec

/* A handwheel: a red ring with four spokes at `turn` radians, a brass hub. */
static void paint_wheel(SDL_Renderer *renderer, int cx, int cy, float turn)
{
    for (int dy = -7; dy <= 7; dy++) {
        for (int dx = -7; dx <= 7; dx++) {
            const float r = hypotf((float)dx, (float)dy);
            if (r > 7.3f) {
                continue;
            }
            const float a = atan2f((float)dy, (float)dx) - turn;
            uint32_t rgb;
            if (r > 6.2f) {
                rgb = OUTLINE;
            } else if (r > 4.4f) {
                rgb = dx - dy > 0 ? RED_LIT : (dx - dy > -4 ? RED : RED_DARK);
            } else if (r < 1.8f) {
                rgb = BRASS_LIT;
            } else if (fabsf(sinf(a * 2.0f)) < 0.22f) {
                rgb = RED;                                              /* the spokes */
            } else {
                continue;
            }
            fill_square(renderer, rgb, cx + dx, cy + dy, 1);
        }
    }
}

/* A lever on a brass box: the handle leans one way, and the other when it has been thrown. */
static void paint_lever(SDL_Renderer *renderer, int cx, int cy, float thrown)
{
    fill_row(renderer, cx - 5, cy + 2, 10, OUTLINE);                    /* the box */
    for (int py = 3; py < 8; py++) {
        fill_row(renderer, cx - 5, cy + py, 10, OUTLINE);
        fill_row(renderer, cx - 4, cy + py, 8, py < 4 ? BRASS_HI : BRASS);
        fill_square(renderer, BRASS_DARK, cx - 4, cy + py, 2);
    }
    const int lean = (int)lroundf(thrown * 5.0f);
    for (int k = 0; k <= 8; k++) {
        const int x = cx + lean * k / 8;
        fill_square(renderer, OUTLINE, x - 1, cy + 2 - k, 3);
        fill_square(renderer, 0xb8c0d0, x, cy + 2 - k, 1);
    }
    fill_square(renderer, RED_DARK, cx + lean - 1, cy - 8, 3);
    fill_square(renderer, RED_LIT, cx + lean, cy - 9, 2);
}

void draw_valves(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_VALVES; i++) {
        const Valve *valve = &game->workshop.valves.items[i];
        if (!valve->active) {
            continue;
        }
        const int cx = origin_x + to_pixel(valve->pos.x);
        const int cy = to_pixel(valve->pos.y);
        if (cx < -12 || cx > view_w + 12) {
            continue;
        }
        const float turn = valve->spin > 0.0f ? valve->spin * 14.0f : 0.0f;
        for (int py = cy + 8; py < (game->map.rows - 2) * TILE_SIZE; py++) {            /* its stand: a brass pipe down to the floor */
            fill_square(renderer, OUTLINE, cx - 2, py, 1);
            fill_square(renderer, BRASS, cx - 1, py, 2);
            fill_square(renderer, BRASS_LIT, cx, py, 1);
            fill_square(renderer, OUTLINE, cx + 2, py, 1);
        }
        if (valve->lever) {
            paint_lever(renderer, cx, cy, valve->spin > 0.0f ? 1.0f : -1.0f);
        } else {
            paint_wheel(renderer, cx, cy, turn);
        }
        if (valve->spin > 0.0f) {                                       /* it is turned: a puff of white at its stem and a glint */
            fill_square(renderer, STEAM_WHITE, cx + (int)(3.0f * sinf(time * 20.0f)), cy - 9, 2);
            lighting_glow(renderer, &sheet->lighting, GLOW_WARM, cx, cy, 90);
        }
    }
}

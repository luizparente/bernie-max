/*
 * draw_chime_ring.[ch] - The Chime Gargoyle's ring of sound (see draw_chime_ring.h).
 */
#include "render/draw_chime_ring.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"

#define RING_FAR   150.0f      /* by this radius it has thinned to nothing */
#define BRIGHT     0xfff6cc
#define WARM       0xffd35a
#define DEEP       0xc07a1e
#define INK        0x3a1c10

/* A crescent wavefront standing on the floor at x, bowed outward (`dir`), `tall` px high; `thin` 0..3 drops more of it (ordered, never faded). */
static void wavefront(SDL_Renderer *renderer, int x, int floor_y, int dir, int tall, int thin)
{
    for (int up = 0; up < tall; up++) {
        const float u = (float)up / (float)tall;
        const int bow = (int)lroundf((1.0f - u * u) * (float)tall * 0.28f);
        const int px = x + dir * bow;
        if (thin >= 2 && ((px + up) & 1) != 0) {
            continue;
        }
        if (thin >= 3 && (up % 4) > 1) {
            continue;
        }
        fill_square(renderer, INK, px + dir * 2, floor_y - 1 - up, 1);
        fill_square(renderer, up < tall * 2 / 3 ? BRIGHT : WARM, px + dir, floor_y - 1 - up, 1);
        fill_square(renderer, up < tall / 2 ? BRIGHT : WARM, px, floor_y - 1 - up, 1);
        fill_square(renderer, WARM, px - dir, floor_y - 1 - up, 1);
        if (up < tall * 3 / 4) {
            fill_square(renderer, DEEP, px - dir * 2, floor_y - 1 - up, 1);
        }
        if (up < tall / 3) {
            fill_square(renderer, DEEP, px - dir * 3, floor_y - 1 - up, 1);
        }
    }
}

static void note(SDL_Renderer *renderer, int x, int y)
{
    static const char *const k_note[7] = { "..iii", "..iyi", "..i.i", "..i..", "iii..", "iyi..", "iii.." };
    for (int r = 0; r < 7; r++) {
        for (int c = 0; c < 5; c++) {
            if (k_note[r][c] != '.') {
                fill_square(renderer, k_note[r][c] == 'y' ? BRIGHT : WARM, x + c, y + r, 1);
            }
        }
    }
}

void draw_chime_ring_at(SDL_Renderer *renderer, int cx, int floor_y, float radius)
{
    if (radius <= 0.0f || radius >= RING_FAR) {
        return;
    }
    const int r = to_pixel(radius);
    const int thin = (int)(radius / RING_FAR * 4.0f);
    for (int side = -1; side <= 1; side += 2) {
        wavefront(renderer, cx + side * r, floor_y, side, 27 - thin * 4, thin);
        if (r > 14) {
            wavefront(renderer, cx + side * (r - 11), floor_y, side, 18 - thin * 3, thin + 1);
        }
        if (r > 28) {
            wavefront(renderer, cx + side * (r - 22), floor_y, side, 9 - thin, thin + 2);
        }
        for (int x = 4; x < r; x += 5) {                                            /* the floor humming under it */
            fill_square(renderer, ((x / 5) & 1) != 0 ? WARM : BRIGHT, cx + side * x, floor_y - 1, 2);
        }
        note(renderer, cx + side * (r - 6) - 2, floor_y - 34 - (r % 9));
        if (r > 40) {
            note(renderer, cx + side * (r / 2) - 2, floor_y - 27 - ((r + 4) % 11));
        }
    }
}

void draw_chime_rings(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    (void)view_w;
    for (int i = 0; i < MAX_GARGOYLES; i++) {
        const Gargoyle *gargoyle = &game->clocktower.gargoyles.items[i];
        if (gargoyle->active && gargoyle->ring > 0.0f) {
            draw_chime_ring_at(renderer, origin_x + to_pixel(gargoyle->ring_at.x), to_pixel(gargoyle->ring_at.y), gargoyle->ring);
        }
    }
}

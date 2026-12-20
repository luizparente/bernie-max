/*
 * draw_rings.[ch] - Reindeer Stables' paddock rings (see draw_rings.h).
 */
#include "render/draw_rings.h"

#include <math.h>
#include <stdlib.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/draw_whip_lash.h"

#define INK        0x1c0e0a
#define TIMBER     0x7a4e2a
#define TIMBER_LT  0xa8743e
#define TIMBER_DK  0x4a2c18
#define IRON       0x8a8a98
#define IRON_LT    0xd0d0e0
#define IRON_DK    0x4a4a58
#define POST_W     6
#define ARM_H      5
#define CHAIN_LINKS 3

/* An iron ring of radius 5, two pixels thick, lit on its upper right, inked round. */
static void iron_ring(SDL_Renderer *renderer, int cx, int cy)
{
    for (int dy = -7; dy <= 7; dy++) {
        for (int dx = -7; dx <= 7; dx++) {
            const float d = sqrtf((float)(dx * dx + dy * dy));
            if (d >= 3.1f && d <= 5.2f) {
                fill_square(renderer, (dx - dy) > 2 ? IRON_LT : ((dx - dy) < -2 ? IRON_DK : IRON), cx + dx, cy + dy, 1);
            } else if ((d > 5.2f && d <= 6.2f) || (d >= 2.1f && d < 3.1f)) {
                fill_square(renderer, INK, cx + dx, cy + dy, 1);
            }
        }
    }
}

void draw_rings(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    const RingField *rings = &game->stables.rings;
    for (int i = 0; i < rings->count; i++) {
        const Ring *ring = &rings->items[i];
        const bool hooked = rings->latched && rings->hooked == i;
        const int px = origin_x + to_pixel(ring->post_x);
        const int rx = origin_x + to_pixel(ring->pos.x);
        if ((px < -24 && rx < -24) || (px > view_w + 24 && rx > view_w + 24)) {
            continue;
        }
        const int base = to_pixel(ring->post_base_y);
        const int arm_y = to_pixel(ring->pos.y) - 12;                                                   /* the arm's top edge: the chain hangs below it */
        for (int y = arm_y; y < base; y++) {                                                          /* the post: timber with its right edge lit, ink round it */
            fill_row(renderer, px - POST_W / 2 - 1, y, POST_W + 2, INK);
            fill_row(renderer, px - POST_W / 2, y, POST_W, ((y - arm_y) % 7 == 6) ? TIMBER_DK : TIMBER);
            fill_square(renderer, TIMBER_LT, px + POST_W / 2 - 1, y, 1);
        }
        const int x0 = px < rx ? px - POST_W / 2 - 1 : rx - 4;
        const int x1 = px < rx ? rx + 4 : px + POST_W / 2 + 1;
        for (int y = arm_y; y < arm_y + ARM_H; y++) {                                                 /* the arm over the gap */
            fill_row(renderer, x0, y, x1 - x0 + 1, (y == arm_y || y == arm_y + ARM_H - 1) ? INK : (y == arm_y + 1 ? TIMBER_LT : TIMBER));
        }
        const int dir = px < rx ? 1 : -1;
        for (int k = 1; k <= 8; k++) {                                                                  /* a brace under the arm, to the post */
            fill_square(renderer, INK, px + dir * (POST_W / 2 + k), arm_y + ARM_H + k - 1, 1);
            fill_square(renderer, TIMBER_DK, px + dir * (POST_W / 2 + k - 1), arm_y + ARM_H + k - 1, 1);
        }
        const float sway = hooked ? 0.0f : 1.4f * sinf(time * 1.3f + ring->pos.x);
        const int ring_x = rx + (int)lroundf(sway);
        const int ring_y = to_pixel(ring->pos.y);
        for (int link = 0; link < CHAIN_LINKS; link++) {                                                // the chain: links of two tones
            const int y = arm_y + ARM_H + link * 2;
            fill_square(renderer, INK, rx + (int)lroundf(sway * (float)link / (float)CHAIN_LINKS) - 1, y, 3);
            fill_square(renderer, link & 1 ? IRON_DK : IRON, rx + (int)lroundf(sway * (float)link / (float)CHAIN_LINKS), y, 1);
        }
        iron_ring(renderer, ring_x, ring_y);
    }
    if (rings->latched) {                                                                                 /* the rope: ring to hands */
        const Vec2 hands = rings_hands(rings);
        const Ring *ring = &rings->items[rings->hooked];
        draw_whip_lash(renderer, origin_x + to_pixel(ring->pos.x), to_pixel(ring->pos.y), origin_x + to_pixel(hands.x), to_pixel(hands.y), 1.4f, time * 9.0f, false);
    }
}

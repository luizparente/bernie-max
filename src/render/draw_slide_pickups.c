/*
 * draw_slide_pickups.[ch] - What is picked up on the run (see draw_slide_pickups.h).
 */
#include "render/draw_slide_pickups.h"

#include <math.h>

#include "render/draw_slide_util.h"
#include "render/draw_util.h"

static const uint32_t k_wrap[3][2] = { { 0xe0352b, 0xff6a54 }, { 0x2f9a4a, 0x7fe08a }, { 0x4a7de0, 0x9ec0ff } };

static void draw_gift(SDL_Renderer *renderer, int x, int y, int look, float time)
{
    const int bob = (int)(1.6f * sinf(time * 3.0f + (float)x * 0.07f));
    const int top = y - 6 + bob;
    slide_rect(renderer, 0x1b2440, x - 6, top - 3, 13, 12);
    slide_rect(renderer, k_wrap[look % 3][0], x - 5, top, 11, 8);
    slide_rect(renderer, k_wrap[look % 3][1], x - 5, top, 5, 3);
    slide_rect(renderer, 0xffd25c, x, top, 1, 8);                        /* the ribbon */
    slide_rect(renderer, 0xffd25c, x - 5, top + 3, 11, 1);
    slide_rect(renderer, 0xffe27a, x - 2, top - 2, 2, 2);                /* the bow */
    slide_rect(renderer, 0xffe27a, x + 1, top - 2, 2, 2);
    slide_rect(renderer, 0xffffff, x - 6, top - 3, 8, 3);                /* a cap of snow */
    slide_rect(renderer, 0xc3d4f2, x - 6, top - 1, 3, 1);
    if (((int)(time * 6.0f) + look) % 7 == 0) {
        slide_rect_add(renderer, 0xffffff, 240, x + 3, top - 1, 1, 3);   /* a glint */
        slide_rect_add(renderer, 0xffffff, 240, x + 2, top, 3, 1);
    }
}

void draw_slide_pickups(SDL_Renderer *renderer, const SpriteSheet *sheet, const SlideCourse *course, const SlideView *view, float time)
{
    const float left = (float)(-view->ox - 24);
    const float right = (float)(view->w - view->ox + 24);
    for (int i = 0; i < course->coin_count; i++) {
        const SlideCoin *coin = &course->coins[i];
        if (coin->taken || coin->x < left || coin->x > right) {
            continue;
        }
        const int sx = to_pixel(coin->x) + view->ox;
        const int sy = to_pixel(coin->y) + view->oy;
        if (coin->kind == COIN_GIFT) {
            draw_gift(renderer, sx, sy, i, time);
        } else {
            const SpriteId id = sprite_coin(time * 1.3f + (float)i * 0.11f);
            const SDL_Rect *r = &sheet->rects[id];
            draw_sprite(renderer, sheet, id, sx - r->w / 2, sy - r->h / 2, false);
        }
    }
}

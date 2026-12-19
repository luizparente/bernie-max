/*
 * draw_slide_front.[ch] - What passes in front of the run (see draw_slide_front.h).
 */
#include "render/draw_slide_front.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_slide_util.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define LINE_COUNT 14

static void speed_lines(SDL_Renderer *renderer, const Game *game, const SlideView *view, float time)
{
    const Sledge *sledge = &game->slide.sledge;
    const float speed = clampf((sledge->speed - 9.0f) / 12.0f, 0.0f, 1.2f);
    if (speed <= 0.0f) {
        return;
    }
    const int cx = to_pixel(sledge->pos.x) + view->ox;
    for (int i = 0; i < LINE_COUNT; i++) {
        const uint32_t h = hash2(i, (int)(time * 7.0f) + i * 31, 0x57edu);
        const int len = 14 + (int)(speed * 34.0f) + (int)(h % 14u);
        const int y = 8 + (int)((h >> 8) % (uint32_t)(SCREEN_H - 40));
        const int x = (int)((h >> 16) % (uint32_t)view->w);
        if (abs(x - cx) < 28 && abs(y - (to_pixel(sledge->pos.y) + view->oy - 10)) < 26) {
            continue;                                                                 /* never across the sledge */
        }
        slide_rect_alpha(renderer, 0xffffff, 50 + (int)(speed * 60.0f), x, y, len, 1);
    }
}

void draw_slide_front(SDL_Renderer *renderer, const Game *game, const SlideView *view, float time)
{
    speed_lines(renderer, game, view, time);
}

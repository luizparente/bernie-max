/*
 * draw_canes.[ch] - Candy canes planted in the snow.
 */
#include "render/draw_canes.h"

#include "render/draw_util.h"

void draw_canes(SDL_Renderer *renderer, const SpriteSheet *sheet,
                const CaneField *canes, int origin_x, int view_w)
{
    for (int i = 0; i < MAX_CANES; i++) {
        const Cane *cane = &canes->items[i];
        if (!cane->active) {
            continue;
        }
        const int x = origin_x + to_pixel(cane->base.x) - CANE_STAND_BASE_X;
        if (x > view_w || x + sheet->rects[SPRITE_CANE_STAND_0].w < 0) {
            continue;
        }
        const bool flipped = !cane->hook_left;      /* the art's crook turns left */
        draw_sprite(renderer, sheet, sprite_cane_stand(cane->tilt, flipped), x,
                    to_pixel(cane->base.y) - CANE_STAND_BASE_Y, flipped);
    }
}

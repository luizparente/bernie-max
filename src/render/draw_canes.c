/*
 * draw_canes.[ch] - Candy canes planted in the snow.
 */
#include "render/draw_canes.h"

#include <math.h>

#include "items/icy_sword.h"
#include "render/draw_icy_plasma.h"
#include "render/draw_util.h"
#include "render/lighting.h"

void draw_canes(SDL_Renderer *renderer, const SpriteSheet *sheet,
                const CaneField *canes, int origin_x, int view_w, float time)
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
        const int y = to_pixel(cane->base.y) - CANE_STAND_BASE_Y;
        if (cane_is_icy(cane)) {
            const int cx = x + CANE_STAND_BASE_X;
            lighting_glow(renderer, &sheet->lighting, GLOW_ICE, cx, y + 8, 30 + (int)(5.0f * sinf(time * 3.0f)));
            draw_sprite(renderer, sheet, sprite_icy_stand(cane->tilt, flipped), x, y, flipped);
            draw_icy_plasma(renderer, cx, y + 4, cx, y + 20, (uint32_t)i, time);
            continue;
        }
        draw_sprite(renderer, sheet, sprite_cane_stand(cane->tilt, flipped), x, y, flipped);
    }
}

/*
 * draw_shooting_star.[ch] - The shooting star that crosses the sky now and
 *   then.
 */
#include "render/draw_shooting_star.h"

#include "render/draw_util.h"

void draw_shooting_star(SDL_Renderer *renderer, const ShootingStar *s)
{
    if (!s->active) {
        return;
    }
    const float len = sqrtf(s->vel.x * s->vel.x + s->vel.y * s->vel.y);
    const float ux = s->vel.x / len;
    const float uy = s->vel.y / len;
    const float fade = 1.0f - s->age / 0.75f;

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
    for (int i = 0; i < 14; i++) {
        const float along = (float)i;
        const int alpha = (int)(255.0f * fade * (1.0f - along / 14.0f));
        SDL_SetRenderDrawColor(renderer, 230, 240, 255, (Uint8)alpha);
        put_dot(renderer, to_pixel(s->pos.x - ux * along),
                to_pixel(s->pos.y - uy * along), 1);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

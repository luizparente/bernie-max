/*
 * draw_util.[ch] - Small drawing helpers every draw_*.c shares: world-to-pixel
 *   rounding, one sprite, filled squares and rows, a dot, a fade ramp, and
 *   lifting a character onto the thing it stands on.
 */
#include "render/draw_util.h"

#include "render/draw_layer.h"

#include "core/config.h"
#include "render/frost.h"
#include "render/paint.h"
#include "render/tumble.h"

int to_pixel(float value)
{
    return (int)floorf(value + 0.5f);
}

void draw_sprite_turned(SDL_Renderer *renderer, const SpriteSheet *sheet, SpriteId id, int x, int y, float degrees)
{
    const SDL_Rect *src = &sheet->rects[id];
    const SDL_Rect dst = { x, y, src->w, src->h };
    SDL_RenderCopyEx(renderer, sheet->atlas, src, &dst, (double)-degrees, NULL, SDL_FLIP_NONE);
}

void draw_sprite(SDL_Renderer *renderer, const SpriteSheet *sheet,
                 SpriteId id, int x, int y, bool flip)
{
    const SDL_Rect *src = &sheet->rects[id];
    const SDL_Rect dst = { x, y, src->w, src->h };
    SDL_RenderCopyEx(renderer, sheet->atlas, src, &dst, 0.0, NULL,
                     flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

void lift_begin(SDL_Renderer *renderer, int dy, int view_w)
{
    if (dy != 0) {
        const SDL_Rect shifted = { 0, dy, view_w, SCREEN_H };
        SDL_RenderSetViewport(renderer, &shifted);
    }
}

void lift_end(SDL_Renderer *renderer, int dy)
{
    if (dy != 0) {
        SDL_RenderSetViewport(renderer, NULL);
    }
}

/* One pixel in `rgb` (opaque). */
static void put_pixel(SDL_Renderer *renderer, int x, int y, uint32_t rgb)
{
    SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb), (Uint8)rgb_g(rgb), (Uint8)rgb_b(rgb), 255);
    const SDL_Rect dot = tumble_rect((SDL_Rect){ x, y, 1, 1 });
    SDL_RenderFillRect(renderer, &dot);
}

void fill_row(SDL_Renderer *renderer, int x, int y, int w, uint32_t rgb)
{
    if (draw_layer_active()) {
        draw_layer_fill(rgb, x, y, w, 1);
        return;
    }
    SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb), (Uint8)rgb_g(rgb),
                           (Uint8)rgb_b(rgb), 255);
    const SDL_Rect run = tumble_rect((SDL_Rect){ x, y, w, 1 });
    SDL_RenderFillRect(renderer, &run);
}

void fill_square(SDL_Renderer *renderer, uint32_t colour, int x, int y,
                 int size)
{
    if (draw_layer_active()) {                      /* a whole-screen scene being painted in memory */
        draw_layer_fill(colour, x, y, size, size);
        return;
    }
    if (frost_active()) {                           /* a frozen creature is painted through the frost filter, pixel by pixel */
        for (int dy = 0; dy < size; dy++) {
            for (int dx = 0; dx < size; dx++) {
                put_pixel(renderer, x + dx, y + dy, frost_apply(colour, x + dx, y + dy));
            }
        }
        return;
    }
    SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(colour), (Uint8)rgb_g(colour),
                           (Uint8)rgb_b(colour), 255);
    const SDL_Rect box = tumble_rect((SDL_Rect){ x, y, size, size });
    SDL_RenderFillRect(renderer, &box);
}

void blend_pixel(SDL_Renderer *renderer, uint32_t colour, int alpha, int x, int y)
{
    const SDL_Rect dot = tumble_rect((SDL_Rect){ x, y, 1, 1 });
    draw_layer_veil(renderer, dot.x, dot.y, frost_active() ? frost_apply(colour, x, y) : colour, alpha);
}

int fade_alpha(float progress, int max_alpha)
{
    const int steps = (int)((1.0f - progress) * 4.0f);
    return steps >= 4 ? max_alpha : steps * max_alpha / 4;
}

void put_dot(SDL_Renderer *renderer, int x, int y, int w)
{
    const SDL_Rect dot = { x, y, w, w };
    SDL_RenderFillRect(renderer, &dot);
}

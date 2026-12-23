/*
 * draw_night_stamp.c - See draw_night_stamp.h.
 */
#include "render/draw_night_stamp.h"

#include <string.h>

#include "render/draw_night_cottage.h"
#include "render/draw_util.h"

bool night_stamp_paint(NightStamp *stamp, PaintFn paint, int arg, int w, int h)
{
    if (stamp->w > 0) {
        return true;
    }
    if (w < 1 || h < 1 || w > NIGHT_STAMP_W || h > NIGHT_STAMP_H) {
        return false;
    }
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (surface == NULL) {
        return false;
    }
    paint(surface, 0, 0, arg);
    for (int y = 0; y < h; y++) {
        memcpy(stamp->px[y], (const Uint8 *)surface->pixels + y * surface->pitch, sizeof(uint32_t) * (size_t)w);
    }
    SDL_FreeSurface(surface);
    stamp->w = w;
    stamp->h = h;
    return true;
}

bool night_stamp_inked(const NightStamp *stamp, int x, int y)
{
    return x >= 0 && y >= 0 && x < stamp->w && y < stamp->h && (stamp->px[y][x] >> 24) != 0u;
}

void night_stamp_draw(SDL_Renderer *renderer, const NightStamp *stamp, int x, int y, bool flip, int haze)
{
    for (int row = 0; row < stamp->h; row++) {
        for (int col = 0; col < stamp->w; col++) {
            if (night_stamp_inked(stamp, col, row)) {
                fill_square(renderer, night_haze(stamp->px[row][col] & 0xffffffu, haze), x + (flip ? stamp->w - 1 - col : col), y + row, 1);
            }
        }
    }
}

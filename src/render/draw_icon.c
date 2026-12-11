/*
 * draw_icon.[ch] - Bernie as the game's icon (see draw_icon.h).
 */
#include "render/draw_icon.h"

#include <string.h>

#include "render/paint.h"
#include "render/sprite_art.h"
#include "render/sprite_bernie.h"

#define HEAD_W 14
#define HEAD_H 12
#define RIM_COLOUR 0xaed4ff
#define EDGE_ALPHA 128      /* a head pixel at least this opaque is drawn whole: pixel art has no half pixels */

/* The plate: dusk sky from a lighter top to a deeper bottom in three bands, a rounded square with a thin pale rim. Returns -1 outside it (transparent). */
static int plate_colour(int x, int y, int size)
{
    const int r = size / 5;
    const int cx = x < r ? r : (x >= size - r ? size - 1 - r : x);
    const int cy = y < r ? r : (y >= size - r ? size - 1 - r : y);
    const int dx = x - cx;
    const int dy = y - cy;
    const int d2 = dx * dx + dy * dy;
    if (d2 > r * r) {
        return -1;
    }
    const int inner = r - 1 > 0 ? (r - 1) * (r - 1) : 0;
    const bool rim = x == 0 || y == 0 || x == size - 1 || y == size - 1 || d2 > inner;
    if (rim) {
        return RIM_COLOUR;
    }
    return y * 3 < size ? 0x5b8fd6 : (y * 3 < 2 * size ? 0x3a64b0 : 0x24428a);
}

SDL_Surface *draw_icon_create(int size)
{
    if (size < ICON_MIN_SIZE) {
        size = ICON_MIN_SIZE;
    }
    static SpriteDef defs[SPRITE_COUNT];
    memset(defs, 0, sizeof defs);
    bernie_sprites_define(defs);
    SDL_Surface *head = paint_surface(HEAD_W, HEAD_H);
    SDL_Surface *icon = paint_surface(size, size);
    SDL_Surface *result = NULL;
    if (head != NULL && icon != NULL && sprites_paint_def(head, (SDL_Rect){ 0, 0, HEAD_W, HEAD_H }, SPRITE_BERNIE_HEAD, &defs[SPRITE_BERNIE_HEAD])) {
        const int scale = (size * 7 / 8) / HEAD_W;
        const int left = (size - HEAD_W * scale) / 2;
        const int top = (size - HEAD_H * scale) / 2;
        for (int y = 0; y < size; y++) {
            uint32_t *row = (uint32_t *)((uint8_t *)icon->pixels + (size_t)y * (size_t)icon->pitch);
            for (int x = 0; x < size; x++) {
                const int plate = plate_colour(x, y, size);
                row[x] = plate < 0 ? 0 : SDL_MapRGBA(icon->format, (Uint8)(plate >> 16), (Uint8)(plate >> 8), (Uint8)plate, 255);
                const int hx = (x - left) / scale;
                const int hy = (y - top) / scale;
                if (x >= left && y >= top && hx < HEAD_W && hy < HEAD_H) {
                    const uint32_t px = ((const uint32_t *)((const uint8_t *)head->pixels + (size_t)hy * (size_t)head->pitch))[hx];
                    Uint8 r;
                    Uint8 g;
                    Uint8 b;
                    Uint8 a;
                    SDL_GetRGBA(px, head->format, &r, &g, &b, &a);
                    if (a >= EDGE_ALPHA) {
                        row[x] = SDL_MapRGBA(icon->format, r, g, b, 255);
                    }
                }
            }
        }
        result = icon;
        icon = NULL;
    }
    SDL_FreeSurface(head);
    SDL_FreeSurface(icon);
    return result;
}

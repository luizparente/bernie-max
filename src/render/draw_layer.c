/*
 * draw_layer.c - See draw_layer.h.
 */
#include "render/draw_layer.h"

#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"

static uint32_t s_pixels[DRAW_LAYER_MAX_W * SCREEN_H];       /* 0xAARRGGBB */
static int s_width;                                          /* 0: none open */

void draw_layer_begin(int width)
{
    s_width = width > 0 && width <= DRAW_LAYER_MAX_W ? width : 0;
    memset(s_pixels, 0, (size_t)s_width * SCREEN_H * sizeof s_pixels[0]);
}

bool draw_layer_active(void)
{
    return s_width > 0;
}

void draw_layer_fill(uint32_t rgb, int x, int y, int w, int h)
{
    const int left = clampi(x, 0, s_width), right = clampi(x + w, 0, s_width), bottom = mini(y + h, SCREEN_H);
    for (int row = clampi(y, 0, SCREEN_H); row < bottom; row++) {
        for (int col = left; col < right; col++) {
            s_pixels[row * s_width + col] = 0xff000000u | rgb;
        }
    }
}

void draw_layer_add(SDL_Renderer *renderer, int x, int y, uint32_t rgb, int alpha)
{
    const int a = clampi(alpha, 0, 255);
    if (!draw_layer_active()) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
        SDL_SetRenderDrawColor(renderer, (Uint8)(rgb >> 16), (Uint8)(rgb >> 8), (Uint8)rgb, (Uint8)a);
        SDL_RenderDrawPoint(renderer, x, y);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        return;
    }
    if (x < 0 || y < 0 || x >= s_width || y >= SCREEN_H) {
        return;
    }
    const uint32_t under = s_pixels[y * s_width + x];
    const int r = mini((int)((under >> 16) & 0xffu) + (int)((rgb >> 16) & 0xffu) * a / 255, 255);
    const int g = mini((int)((under >> 8) & 0xffu) + (int)((rgb >> 8) & 0xffu) * a / 255, 255);
    const int b = mini((int)(under & 0xffu) + (int)(rgb & 0xffu) * a / 255, 255);
    s_pixels[y * s_width + x] = 0xff000000u | (uint32_t)(r << 16 | g << 8 | b);
}

void draw_layer_veil(SDL_Renderer *renderer, int x, int y, uint32_t rgb, int alpha)
{
    const int a = clampi(alpha, 0, 255);
    if (!draw_layer_active()) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, (Uint8)(rgb >> 16), (Uint8)(rgb >> 8), (Uint8)rgb, (Uint8)a);
        SDL_RenderDrawPoint(renderer, x, y);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    } else if (x >= 0 && y >= 0 && x < s_width && y < SCREEN_H) {
        s_pixels[y * s_width + x] = (uint32_t)a << 24 | rgb;
    }
}

void draw_layer_end(SDL_Renderer *renderer)
{
    if (!draw_layer_active()) {
        return;
    }
    SDL_Texture *sheet = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, s_width, SCREEN_H);
    if (sheet != NULL) {
        const SDL_Rect where = { 0, 0, s_width, SCREEN_H };
        SDL_SetTextureBlendMode(sheet, SDL_BLENDMODE_BLEND);
        SDL_UpdateTexture(sheet, NULL, s_pixels, s_width * (int)sizeof s_pixels[0]);
        SDL_RenderCopy(renderer, sheet, NULL, &where);
        SDL_DestroyTexture(sheet);
    }
    s_width = 0;
}

#include "render/paint.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "core/rng.h"

SDL_Surface *paint_surface(int w, int h)
{
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(
        0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
    if (surface == NULL) {
        fprintf(stderr, "SDL_CreateRGBSurface failed: %s\n", SDL_GetError());
        return NULL;
    }
    SDL_FillRect(surface, NULL, 0);     /* fully transparent */
    return surface;
}

SDL_Texture *paint_texture(SDL_Renderer *renderer, SDL_Surface *surface)
{
    if (surface == NULL) {
        return NULL;
    }
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (texture == NULL) {
        fprintf(stderr, "SDL_CreateTextureFromSurface failed: %s\n",
                SDL_GetError());
    }
    SDL_FreeSurface(surface);
    return texture;
}

static Uint8 *pixel_at(const SDL_Surface *s, int x, int y)
{
    return (Uint8 *)s->pixels + (size_t)y * (size_t)s->pitch +
           (size_t)x * sizeof(Uint32);
}

void paint_put(SDL_Surface *s, int x, int y, uint32_t rgb, int alpha)
{
    if (x < 0 || y < 0 || x >= s->w || y >= s->h) {
        return;
    }
    const Uint32 color = SDL_MapRGBA(s->format, (Uint8)(rgb >> 16),
                                     (Uint8)(rgb >> 8), (Uint8)rgb,
                                     (Uint8)alpha);
    memcpy(pixel_at(s, x, y), &color, sizeof color);
}

bool paint_get(const SDL_Surface *s, int x, int y, uint32_t *rgb, int *alpha)
{
    if (x < 0 || y < 0 || x >= s->w || y >= s->h) {
        return false;
    }
    Uint32 color;
    Uint8 r;
    Uint8 g;
    Uint8 b;
    Uint8 a;
    memcpy(&color, pixel_at(s, x, y), sizeof color);
    SDL_GetRGBA(color, s->format, &r, &g, &b, &a);
    *rgb = ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
    *alpha = a;
    return true;
}

void paint_rect(SDL_Surface *s, int x, int y, int w, int h, uint32_t rgb,
                int alpha)
{
    for (int py = y; py < y + h; py++) {
        for (int px = x; px < x + w; px++) {
            paint_put(s, px, py, rgb, alpha);
        }
    }
}

uint32_t rgb_mix(uint32_t a, uint32_t b, int t)
{
    t = t < 0 ? 0 : (t > 256 ? 256 : t);
    const int r = (rgb_r(a) * (256 - t) + rgb_r(b) * t) / 256;
    const int g = (rgb_g(a) * (256 - t) + rgb_g(b) * t) / 256;
    const int bl = (rgb_b(a) * (256 - t) + rgb_b(b) * t) / 256;
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)bl;
}

static const int k_bayer4[4][4] = {
    {  0,  8,  2, 10 },
    { 12,  4, 14,  6 },
    {  3, 11,  1,  9 },
    { 15,  7, 13,  5 },
};

int bayer4(int x, int y)
{
    return k_bayer4[y & 3][x & 3];
}

int dither_level(float value, int x, int y)
{
    const float base = floorf(value);
    const float fraction = value - base;
    return (int)base + ((float)bayer4(x, y) < fraction * 16.0f ? 1 : 0);
}

int dither_banded(float value, int x, int y, float width)
{
    const float base = floorf(value);
    float t = (value - base - (0.5f - width / 2.0f)) / width;
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    t = t * t * (3.0f - 2.0f * t);
    return (int)base + ((float)bayer4(x, y) < t * 16.0f ? 1 : 0);
}

uint32_t hash2(int x, int y, uint32_t salt)
{
    return rng_hash((uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u ^
                    rng_hash(salt));
}

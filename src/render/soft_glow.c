/*
 * soft_glow.c - See soft_glow.h.
 */
#include "render/soft_glow.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_layer.h"
#include "render/paint.h"

static int maxi(int a, int b)
{
    return a > b ? a : b;
}

int soft_glow_alpha(float left, float peak, int x, int y)
{
    left = clampf(left, 0.0f, 1.0f);
    return dither_level(peak / (float)SOFT_GLOW_STEP * left * left * sqrtf(left), x, y) * SOFT_GLOW_STEP;
}

/* How far (x, y) is from the box, 0 inside it. */
static float from_box(SDL_Rect box, int x, int y)
{
    const int dx = x < box.x ? box.x - x : (x >= box.x + box.w ? x - (box.x + box.w - 1) : 0);
    const int dy = y < box.y ? box.y - y : (y >= box.y + box.h ? y - (box.y + box.h - 1) : 0);
    return sqrtf((float)(dx * dx + dy * dy));
}

uint32_t soft_glow_add_rgb(uint32_t under, uint32_t rgb, int alpha)
{
    const int r = mini((int)rgb_r(under) + (int)rgb_r(rgb) * alpha / 255, 255);
    const int g = mini((int)rgb_g(under) + (int)rgb_g(rgb) * alpha / 255, 255);
    const int b = mini((int)rgb_b(under) + (int)rgb_b(rgb) * alpha / 255, 255);
    return (uint32_t)(r << 16 | g << 8 | b);
}

/* Adds the light to one pixel of a surface. */
static void shine(SDL_Surface *s, int x, int y, uint32_t rgb, int alpha)
{
    uint32_t under;
    int under_alpha;
    if (alpha <= 0 || !paint_get(s, x, y, &under, &under_alpha)) {
        return;                                         /* no light, or off the surface */
    }
    if (under_alpha == 0) {
        paint_put(s, x, y, rgb, alpha);                 /* nothing there: a veil of the light */
        return;
    }
    paint_put(s, x, y, soft_glow_add_rgb(under, rgb, alpha), under_alpha > alpha ? under_alpha : alpha);
}

void soft_glow_orb(SDL_Surface *s, int cx, int cy, int radius, uint32_t rgb)
{
    const float beyond = maxf(SOFT_GLOW_SPREAD * (float)radius, SOFT_GLOW_ORB_REACH);
    const int reach = radius + (int)ceilf(beyond);
    for (int y = -reach; y <= reach; y++) {
        for (int x = -reach; x <= reach; x++) {
            const float out = maxf(sqrtf((float)(x * x + y * y)) - (float)radius, 0.0f);      /* (its face is lit as its edge is) */
            shine(s, cx + x, cy + y, rgb, soft_glow_alpha(1.0f - out / beyond, SOFT_GLOW_PEAK, cx + x, cy + y));
        }
    }
}

static bool is_lit(const SDL_Surface *s, int x, int y, const uint32_t *lit, int count)
{
    uint32_t rgb;
    int alpha;
    if (!paint_get(s, x, y, &rgb, &alpha) || alpha < 255) {
        return false;
    }
    for (int i = 0; i < count; i++) {
        if (rgb == lit[i]) {
            return true;
        }
    }
    return false;
}

void soft_glow_lit(SDL_Surface *s, const uint32_t *lit, int count, int reach, uint32_t rgb, float peak)
{
    static int near2[SCREEN_H][DRAW_LAYER_MAX_W];       /* how far the closest lit pixel is, squared (0: lit itself) */
    if (s == NULL || lit == NULL) {
        return;
    }
    const int w = mini(s->w, DRAW_LAYER_MAX_W), h = mini(s->h, SCREEN_H);
    const int none = (reach + 1) * (reach + 1);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            near2[y][x] = none;
        }
    }
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            if (!is_lit(s, x, y, lit, count)) {
                continue;
            }
            for (int dy = maxi(-reach, -y); dy <= mini(reach, h - 1 - y); dy++) {
                for (int dx = -reach; dx <= reach; dx++) {
                    const int at = ((x + dx) % w + w) % w;      /* round the seam of a strip */
                    near2[y + dy][at] = mini(near2[y + dy][at], dx * dx + dy * dy);
                }
            }
        }
    }
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            if (near2[y][x] > 0 && near2[y][x] <= reach * reach) {
                shine(s, x, y, rgb, soft_glow_alpha(1.0f - sqrtf((float)near2[y][x]) / (float)(reach + 1), peak, x, y));
            }
        }
    }
}

void soft_glow_draw(SDL_Renderer *renderer, SDL_Rect lit, int reach, uint32_t rgb, float peak)
{
    for (int y = lit.y - reach; y < lit.y + lit.h + reach; y++) {
        for (int x = lit.x - reach; x < lit.x + lit.w + reach; x++) {
            const float out = from_box(lit, x, y);
            const int alpha = out > 0.0f ? soft_glow_alpha(1.0f - out / (float)(reach + 1), peak, x, y) : 0;
            if (alpha > 0) {
                draw_layer_add(renderer, x, y, rgb, alpha);
            }
        }
    }
}

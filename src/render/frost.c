/*
 * frost.[ch] - The frozen look of a creature (see frost.h).
 */
#include "render/frost.h"

#include <math.h>

#include "render/paint.h"

#define FROST_LEVELS 6

/* Deep blue (the outline, the darkest) up to white. */
static const uint32_t k_frost[FROST_LEVELS] = { 0x2f66ac, 0x5a9be0, 0x92cdf5, 0xbfe7fc, 0xe2f6ff, 0xffffff };

#define FROST_EYE 0xffc3d2          /* a red eye frozen mid-glare */
#define GLEAM_PERIOD 90             /* px of diagonal the gleam crosses before it comes round again */

typedef struct Frost {
    bool on;
    int anchor_x;
    int anchor_y;
    float strength;
    int gleam;
} Frost;

static Frost g_frost;

uint32_t frost_colour(uint32_t rgb, int x, int y, int gleam)
{
    const int r = (int)((rgb >> 16) & 0xffu);
    const int g = (int)((rgb >> 8) & 0xffu);
    const int b = (int)(rgb & 0xffu);
    if (r > 170 && g < 90 && b < 90) {
        return FROST_EYE;
    }
    const float light = (float)(r * 3 + g * 6 + b) / 10.0f / 255.0f;            /* 0 black .. 1 white */
    int level = dither_level(light * (float)(FROST_LEVELS - 1) * 1.05f, x, y);
    level = level < 0 ? 0 : (level >= FROST_LEVELS ? FROST_LEVELS - 1 : level);
    if (level > 0 && (x + 2 * y) % 13 == 0) {                                  /* a glossy sheen in slanting streaks */
        level++;
    }
    if (level >= 2 && hash2(x, y, 0xf205u) % 9u == 0) {                        /* snow settled on it */
        level = FROST_LEVELS - 1;
    }
    if (gleam >= 0 && level > 0) {                                             /* the gleam sweeping across: two pixels wide */
        const int along = (x - y + 64) % GLEAM_PERIOD;
        if (along == gleam % GLEAM_PERIOD || along == (gleam + 1) % GLEAM_PERIOD) {
            level = FROST_LEVELS - 1;
        }
    }
    return k_frost[level >= FROST_LEVELS ? FROST_LEVELS - 1 : level];
}

void frost_begin(int anchor_x, int anchor_y, float strength, float time)
{
    g_frost = (Frost){ true, anchor_x, anchor_y, strength, (int)floorf(time * 40.0f) };
}

void frost_end(void)
{
    g_frost.on = false;
}

bool frost_active(void)
{
    return g_frost.on;
}

void frost_surface(SDL_Surface *s, SDL_Rect rect)
{
    for (int y = 0; y < rect.h; y++) {
        for (int x = 0; x < rect.w; x++) {
            uint32_t rgb;
            int alpha;
            if (paint_get(s, rect.x + x, rect.y + y, &rgb, &alpha) && alpha > 0) {
                paint_put(s, rect.x + x, rect.y + y, frost_colour(rgb, x, y, -1), alpha);
            }
        }
    }
}

uint32_t frost_apply(uint32_t rgb, int x, int y)
{
    const int lx = x - g_frost.anchor_x;
    const int ly = y - g_frost.anchor_y;
    if (bayer4(lx, ly) >= (int)(g_frost.strength * 16.0f)) {
        return rgb;                                                            /* thawed here already */
    }
    return frost_colour(rgb, lx, ly, g_frost.gleam);
}

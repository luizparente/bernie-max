/*
 * sprite_snowball.[ch] - Snowballs: the small flying one and its burst, and
 *   the round ball painter the snowmen are made from.
 */
#include "render/sprite_snowball.h"

#include "render/paint.h"

/* ---- Snowball and its burst (8x8) -------------------------------------- */
BITMAP_PUBLIC(k_snowball,
              "..cccc..",
              ".cwWWwc.",
              "cwWWwwwc",
              "cwWwwwwc",
              "cwwwwwcc",
              "cwwwwccc",
              ".ccccce.",
              "..cccc..");

BITMAP(k_burst_0,
       "..w..w..",
       ".w.ww.w.",
       "..wwWw..",
       ".wwWWww.",
       "..wwww..",
       ".w.ww.w.",
       "..w..w..",
       "........");

BITMAP(k_burst_1,
       "w......w",
       "..w..w..",
       "...ww...",
       ".w....w.",
       "...ww...",
       "..w..w..",
       "w......w",
       "........");

/* ---- Snowmen ---------------------------------------------------------------- */
/*
 * Parts, put together by the renderer (see snowman.h for what moves them).
 * The balls are lit from the upper right like the moon: six tones banded with a
 * short dithered seam, a cool bounce light on the shadow side, a little
 * sparkle, and an outline that is darker where it is in shadow. The head casts
 * a shadow on the bottom ball under the chin. The head comes with a friendly
 * face, an evil one (brows down, a jagged grin, hollow sockets) and a roaring
 * one; the evil eyes are not here, they glow (see render.c).
 */
static const uint32_t k_snow_tone[6] = { 0x6a80b8, 0x8aa2d4, 0xb0c6ea,
                                         0xd2e1f6, 0xedf4ff, 0xffffff };

#define SNOW_BOUNCE 0x93b0e6

#define SNOW_EDGE_LIT 0x5f75b0

#define SNOW_EDGE_DARK 0x3a4a82

void paint_snowball(SDL_Surface *s, int ox, int oy, Ball b, Ball over)
{
    static const float k_light[3] = { 0.50f, -0.62f, 0.60f };   /* toward the light */
    const float rmin = b.rx < b.ry ? b.rx : b.ry;
    for (int y = (int)(b.cy - b.ry) - 1; y <= (int)(b.cy + b.ry) + 1; y++) {
        for (int x = (int)(b.cx - b.rx) - 1; x <= (int)(b.cx + b.rx) + 1; x++) {
            const float dx = ((float)x + 0.5f - b.cx) / b.rx;
            const float dy = ((float)y + 0.5f - b.cy) / b.ry;
            const float d2 = dx * dx + dy * dy;
            if (d2 > 1.0f) {
                continue;
            }
            const float nz = sqrtf(1.0f - d2);
            const float lum = dx * k_light[0] + dy * k_light[1] + nz * k_light[2];
            if ((1.0f - sqrtf(d2)) * rmin < 1.0f) {
                paint_put(s, ox + x, oy + y,
                          lum > 0.1f ? SNOW_EDGE_LIT : SNOW_EDGE_DARK, 255);
                continue;
            }
            float level = 1.15f + lum * 3.3f;
            if (over.rx > 0.0f) {
                const float hx = (float)x + 0.5f - over.cx;
                const float hy = (float)y + 0.5f - over.cy;
                const float near = sqrtf(hx * hx + hy * hy) - over.rx;
                if (near < 2.5f && hy > 0.0f) {
                    level -= (2.5f - near) * 0.55f;         /* under the chin */
                }
            }
            const uint32_t grain = hash2(x, y, 0x5107u);
            level += (grain % 13u == 0u) ? 0.55f : ((grain % 11u == 0u) ? -0.45f : 0.0f);
            int tone = dither_banded(level, x, y, 0.45f);
            tone = tone < 0 ? 0 : (tone > 5 ? 5 : tone);
            uint32_t rgb = k_snow_tone[tone];
            if (lum < 0.0f && (1.0f - sqrtf(d2)) * rmin < 3.5f && dy > -0.2f) {
                rgb = rgb_mix(rgb, SNOW_BOUNCE, 130);        /* light bounced up */
            }
            paint_put(s, ox + x, oy + y, rgb, 255);
        }
    }
}

void snowball_sprites_define(SpriteDef *defs)
{
    defs[SPRITE_SNOWBALL] = (SpriteDef)SINGLE(k_snowball, 8, 8);
    defs[SPRITE_BURST_0] = (SpriteDef)SINGLE(k_burst_0, 8, 8);
    defs[SPRITE_BURST_1] = (SpriteDef)SINGLE(k_burst_1, 8, 8);
}

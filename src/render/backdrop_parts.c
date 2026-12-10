/*
 * backdrop_parts.[ch] - The painters every backdrop is made of (see backdrop_parts.h).
 */
#include "render/backdrop_parts.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "render/paint.h"

#define TWO_PI 6.2831853f
#define HORIZON_Y BACKDROP_HORIZON_Y
#define STRIP_W BACKDROP_STRIP_W

/* ------------------------------------------------------------------------
 * Small helpers
 * ---------------------------------------------------------------------- */

float backdrop_smooth(float v)
{
    v = clampf(v, 0.0f, 1.0f);
    return v * v * (3.0f - 2.0f * v);
}

/* A strip's x wraps; paint into it from any position. */
void backdrop_put_wrapped(SDL_Surface *s, int x, int y, uint32_t rgb, int alpha)
{
    paint_put(s, ((x % s->w) + s->w) % s->w, y, rgb, alpha);
}

#define put_wrapped backdrop_put_wrapped

/* Triangle wave in [0, amplitude] with the given period. */
static int triangle_wave(int x, int period, int amplitude)
{
    const int t = ((x % period) + period) % period;
    const int d = t < period / 2 ? t : period - t;
    return d * amplitude / (period / 2);
}

/* ------------------------------------------------------------------------
 * Sky: a dithered gradient, the moon or sun, the abyss under the floor
 * ---------------------------------------------------------------------- */

/*
 * Steps through the sky palette with a short dithered blend where one colour
 * gives way to the next, so bands stay bands (retro) without a hard line.
 */
static uint32_t sky_colour(const uint32_t *bands, int count, int x, int y)
{
    const float pos = (float)y / (float)HORIZON_Y * (float)(count - 1);
    const int band = clampi((int)pos, 0, count - 2);
    const float into = backdrop_smooth((pos - (float)band - 0.3f) / 0.4f);
    const bool next = (float)bayer4(x, y) < into * 16.0f;
    return bands[band + (next ? 1 : 0)];
}

void backdrop_paint_sky(SDL_Surface *s, const uint32_t *bands, int count)
{
    for (int y = 0; y < HORIZON_Y; y++) {
        for (int x = 0; x < s->w; x++) {
            paint_put(s, x, y, sky_colour(bands, count, x, y), 255);
        }
    }
}

/*
 * Below the horizon is the dark of a pit: wherever the floor is missing,
 * the sky shows a drop, not more sky. It deepens as it falls, with a faint
 * haze rising from the bottom of the pit.
 */
void backdrop_paint_depths(SDL_Surface *s, const uint32_t depth[4])
{
    for (int y = HORIZON_Y; y < SCREEN_H; y++) {
        const float fall = (float)(y - HORIZON_Y) / (float)(SCREEN_H - HORIZON_Y);
        for (int x = 0; x < s->w; x++) {
            const int level = dither_level((1.0f - fall) * 3.0f, x, y);
            paint_put(s, x, y, depth[clampi(level, 0, 3)], 255);
        }
    }
}

/* A sphere lit from the upper right, shaded in four tones. */
void backdrop_paint_orb(SDL_Surface *s, int cx, int cy, const uint32_t k_tone[4], bool with_craters)
{
    const float lx = 0.45f;
    const float ly = -0.55f;
    const float lz = 0.70f;

    for (int y = -BACKDROP_ORB_RADIUS; y <= BACKDROP_ORB_RADIUS; y++) {
        for (int x = -BACKDROP_ORB_RADIUS; x <= BACKDROP_ORB_RADIUS; x++) {
            const float nx = ((float)x + 0.5f) / (float)BACKDROP_ORB_RADIUS;
            const float ny = ((float)y + 0.5f) / (float)BACKDROP_ORB_RADIUS;
            const float r2 = nx * nx + ny * ny;
            if (r2 > 1.0f) {
                continue;
            }
            const float nz = sqrtf(1.0f - r2);
            const float light = clampf(nx * lx + ny * ly + nz * lz, 0.0f, 1.0f);
            int tone = clampi(dither_banded(light * 3.2f - 0.1f, x, y, 0.35f), 0, 3);

            /* Maria and craters: darker, each with a lit lip toward the moon. */
            const float d1 = (float)((x + 5) * (x + 5) + (y - 3) * (y - 3));
            const float d2 = (float)((x - 5) * (x - 5) + (y + 5) * (y + 5));
            const float d3 = (float)((x - 4) * (x - 4) + (y - 6) * (y - 6));
            const bool crater = with_craters && (d1 < 7.0f || d2 < 4.5f || d3 < 3.0f);
            const bool lip = with_craters && ((d1 >= 7.0f && d1 < 11.0f && x > -5 && y < 3) ||
                             (d2 >= 4.5f && d2 < 8.0f && x > 5));
            if (crater) {
                tone = clampi(tone - 1, 0, 3);
            } else if (lip && tone < 3) {
                tone++;
            }
            paint_put(s, cx + x, cy + y, k_tone[tone], 255);
        }
    }
}

/* ------------------------------------------------------------------------
 * Clouds: lit on top, shaded underneath
 * ---------------------------------------------------------------------- */

typedef struct Ellipse {
    float cx, cy, rx, ry;
} Ellipse;

#define CLOUD_MAX_PARTS 6

static bool in_ellipse(const Ellipse *e, float x, float y)
{
    const float dx = (x - e->cx) / e->rx;
    const float dy = (y - e->cy) / e->ry;
    return dx * dx + dy * dy <= 1.0f;
}

static void paint_cloud(SDL_Surface *s, int cx, int cy, int w, int h,
                        uint32_t salt, const BackdropClouds *tones)
{
    Ellipse parts[CLOUD_MAX_PARTS];
    int count = 0;

    /* A flat base with a few puffs piled on it. */
    parts[count++] = (Ellipse){ (float)cx, (float)cy, (float)w / 2.0f,
                                (float)h * 0.28f };
    for (int i = 1; i < CLOUD_MAX_PARTS; i++) {
        const float t = (float)i / (float)CLOUD_MAX_PARTS;
        const uint32_t r = hash2(i, (int)salt, 0xc10u);
        const float rise = 0.55f - fabsf(t - 0.5f);
        parts[count++] = (Ellipse){
            (float)cx + ((float)w * (t - 0.5f)) * 0.9f,
            (float)cy - (float)h * 0.22f * rise * 2.0f,
            (float)w * (0.10f + 0.10f * (float)(r % 100u) / 100.0f),
            (float)h * (0.22f + 0.22f * rise) };
    }

    const int x0 = cx - w / 2 - 2;
    const int x1 = cx + w / 2 + 2;
    for (int x = x0; x <= x1; x++) {
        int top = SCREEN_H;
        int bottom = -1;
        for (int y = cy - h; y <= cy + h; y++) {
            for (int i = 0; i < count; i++) {
                if (in_ellipse(&parts[i], (float)x + 0.5f, (float)y + 0.5f)) {
                    top = y < top ? y : top;
                    bottom = y > bottom ? y : bottom;
                    break;
                }
            }
        }
        for (int y = top; y <= bottom; y++) {
            bool inside = false;
            for (int i = 0; i < count && !inside; i++) {
                inside = in_ellipse(&parts[i], (float)x + 0.5f, (float)y + 0.5f);
            }
            if (!inside) {
                continue;
            }
            const float depth = (float)(y - top) / (float)(bottom - top + 1);
            uint32_t rgb = tones->base;
            int alpha = tones->alpha;
            if (depth < 0.16f) {
                rgb = tones->top;
            } else if (depth < 0.5f) {
                rgb = tones->mid;
            }
            if (bottom - y < 2 && ((x + y) & 1) != 0) {
                continue;                       /* feathered underside */
            }
            if (y - top < 1 && ((x + y) & 1) != 0) {
                alpha = tones->edge_alpha;
            }
            put_wrapped(s, x, y, rgb, alpha);
        }
    }
}

SDL_Surface *backdrop_build_clouds(const BackdropClouds *tones, uint32_t salt)
{
    return backdrop_build_clouds_sized(tones, salt, 100);
}

SDL_Surface *backdrop_build_clouds_sized(const BackdropClouds *tones, uint32_t salt, int size_percent)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    for (int i = 0; i < tones->count; i++) {
        const uint32_t r = hash2(i, 9, salt);
        const int cx = i * STRIP_W / tones->count + (int)(r % 60u);
        const int cy = tones->y_min + (int)((r >> 8) % (uint32_t)tones->y_span);
        const int w = (80 + (int)((r >> 16) % 90u)) * size_percent / 100;
        paint_cloud(s, cx, cy, w, (12 + (int)((r >> 4) % 12u)) * size_percent / 100, (uint32_t)i, tones);
    }
    return s;
}

/* ------------------------------------------------------------------------
 * Mountains, lit on the side that faces the light and hazy toward the base
 * ---------------------------------------------------------------------- */

/* Every mountain range carries a small ripple of this period (in x). */
#define RANGE_RIPPLE_PERIOD 22

/*
 * Ranges are sums of triangle waves with periods P and 22, so a strip repeats
 * seamlessly when its width is a multiple of both. These are the smallest
 * such widths for the two ranges below.
 */
#define FAR_RANGE_PERIOD   96
#define NEAR_RANGE_PERIOD  64
#define FAR_STRIP_WIDTH    1056     /* lcm(96, 22) */
#define NEAR_STRIP_WIDTH    704     /* lcm(64, 22) */

_Static_assert(FAR_STRIP_WIDTH % FAR_RANGE_PERIOD == 0 &&
               FAR_STRIP_WIDTH % RANGE_RIPPLE_PERIOD == 0,
               "far mountains must tile seamlessly");
_Static_assert(NEAR_STRIP_WIDTH % NEAR_RANGE_PERIOD == 0 &&
               NEAR_STRIP_WIDTH % RANGE_RIPPLE_PERIOD == 0,
               "near mountains must tile seamlessly");

/*
 * A slow swell on top of the peaks makes neighbours different heights. Its
 * period must divide the strip and be a multiple of the ripple's, to stay
 * seamless.
 */
#define SWELL_PERIOD 352

_Static_assert(SWELL_PERIOD % RANGE_RIPPLE_PERIOD == 0 &&
               FAR_STRIP_WIDTH % SWELL_PERIOD == 0 &&
               NEAR_STRIP_WIDTH % SWELL_PERIOD == 0,
               "the swell must tile seamlessly");

/* Both ranges hold this many peaks per strip. */
#define STRIP_PEAKS 11

_Static_assert(FAR_STRIP_WIDTH == STRIP_PEAKS * FAR_RANGE_PERIOD &&
               NEAR_STRIP_WIDTH == STRIP_PEAKS * NEAR_RANGE_PERIOD,
               "a strip must hold a whole number of peaks");


static int range_height(const BackdropRange *r, int x)
{
    return r->min_height + triangle_wave(x + r->phase, r->period, r->amplitude) +
           triangle_wave(x * 3 + r->phase, RANGE_RIPPLE_PERIOD, 5) +
           triangle_wave(x + r->salt_phase, SWELL_PERIOD, r->swell);
}

/*
 * How lit the ground at pixel (x, y) is, from 0 (shade) to 4 (moonlit).
 *
 * Each peak has a ridge running down from its summit: left of it the rock
 * faces away from the moon, right of it toward it. The ridge is a jagged
 * diagonal, a different slant for every peak, so it never reads as a straight
 * seam. Toward the valleys the tone eases back to the middle, so where one
 * peak's lit face meets the next peak's shaded face the colours already
 * agree. The result is dithered, like all soft shading here.
 */
static int mountain_light(const BackdropRange *r, int x, int y)
{
    const int along = x + r->phase;
    const int cell = (along / r->period) % STRIP_PEAKS;   /* wraps with the strip */
    const int d = along % r->period - r->period / 2;     /* from the summit */
    const float slant = ((float)(hash2(cell, 1, r->salt) % 100u) / 100.0f -
                         0.5f) * 0.9f;                   /* px per row */
    const int summit_y = HORIZON_Y - (r->min_height + r->amplitude + 5);
    const float jag = (float)triangle_wave(y, 12, 4) - 2.0f;

    const float ridge = (float)d - slant * (float)(y - summit_y) + jag;
    const float side = clampf(ridge / 5.0f, -1.0f, 1.0f);
    const float valley = backdrop_smooth(((float)(r->period / 2) - (float)abs(d)) /
                                ((float)r->period / 4.0f));
    const int level = dither_level((side * valley + 1.0f) * 2.0f, x, y);
    return clampi(level, 0, 4);
}

static void paint_mountains(SDL_Surface *s, const BackdropRange *r)
{
    for (int x = 0; x < s->w; x++) {
        const int height = range_height(r, x);
        const int top = HORIZON_Y - height;

        for (int y = top; y < HORIZON_Y; y++) {
            const int depth = y - top;
            const int light = mountain_light(r, x, y);
            const bool lit = light >= 2;
            const bool snow = height > r->snow_line &&
                              depth < (height - r->snow_line) / 2 + 2;
            uint32_t rgb;
            if (snow) {
                rgb = rgb_mix(r->snow_shade, r->snow_lit, light * 64);
                if (depth == 0 && light >= 3) {
                    rgb = 0xffffff;                 /* a glint along the ridge */
                } else if (depth > (height - r->snow_line) / 2 &&
                           (x & 1) == (y & 1)) {
                    rgb = rgb_mix(rgb, rgb_mix(r->shade, r->lit, light * 64),
                                  110);
                }
            } else {
                rgb = rgb_mix(r->shade, r->lit, light * 64);
                /* Ledges and gullies: short slanted dashes of shade. */
                const uint32_t n = hash2((x + y / 2) / 3, y / 4, r->salt);
                if ((n & 15u) == 0 && depth > 4) {
                    rgb = rgb_mix(rgb, lit ? r->shade : 0x0e1a3c, 70);
                }
                /* Haze gathers at the foot of the range. */
                const float fog = clampf((float)(y - (HORIZON_Y - 44)) / 44.0f,
                                         0.0f, 1.0f);
                const int level = dither_level(fog * 4.0f, x, y);
                rgb = rgb_mix(rgb, r->haze, clampi(level * 52, 0, 256));
            }
            paint_put(s, x, y, rgb, 255);
        }
    }
}

SDL_Surface *backdrop_build_mountains(const BackdropRange *range, int width)
{
    SDL_Surface *s = paint_surface(width, SCREEN_H);
    if (s != NULL) {
        paint_mountains(s, range);
    }
    return s;
}

/* ------------------------------------------------------------------------
 * Mist: low banks of fog, quantised and dithered
 * ------------------------------------------------------------------------ */

SDL_Surface *backdrop_build_mist(int centre_y, int thickness, uint32_t rgb,
                               int max_alpha, float phase)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    for (int x = 0; x < s->w; x++) {
        const float u = (float)x / (float)STRIP_W * TWO_PI;
        /* Integer multiples of the strip width, so it repeats seamlessly. */
        const float shape = 0.62f + 0.22f * sinf(u * 3.0f + phase) +
                            0.16f * sinf(u * 8.0f + phase * 2.3f);
        const float half = (float)thickness * shape;
        for (int y = centre_y - thickness; y <= centre_y + thickness; y++) {
            const float a = 1.0f - fabsf((float)(y - centre_y)) / half;
            if (a <= 0.0f) {
                continue;
            }
            const int level = dither_level(a * a * 4.0f, x, y);
            if (level > 0) {
                paint_put(s, x, y, rgb, clampi(level * max_alpha / 4, 0, 255));
            }
        }
    }
    return s;
}

/* ------------------------------------------------------------------------
 * Pine silhouettes
 * ---------------------------------------------------------------------- */

static void paint_pine(SDL_Surface *s, int x, int base_y, int tiers,
                       int tier_h, int base_half, const BackdropPine *c)
{
    paint_rect(s, x - 1, base_y - 3, 3, 3, c->trunk, 255);      /* trunk */
    for (int t = 0; t < tiers; t++) {
        const int bottom = base_y - 3 - t * (tier_h - 2);
        const int half_base = base_half - t * 2;
        for (int row = 0; row < tier_h; row++) {
            const int half = 1 + row * half_base / tier_h;
            for (int dx = -half; dx <= half; dx++) {
                uint32_t rgb = dx > half / 3 ? c->lit : c->body;      /* moonlit side */
                if (row <= 1) {
                    rgb = dx > 0 ? c->snow : rgb_mix(c->snow, c->body, 110);
                }
                put_wrapped(s, x + dx, bottom - tier_h + row, rgb, 255);
            }
        }
    }
}

/* Pines spaced irregularly along the strip, clear of its ends. */
void backdrop_paint_pines(SDL_Surface *s, uint32_t seed, int min_gap, int jitter, int tiers_low, int tier_h, int base_half,
                          const BackdropPine *colours, int skip_from, int skip_to)
{
    int x = 10;
    uint32_t state = seed;

    while (x < s->w - 10) {
        state = rng_hash(state + 0x9e3779b9u);
        if (x < skip_from || x > skip_to) {
            paint_pine(s, x, HORIZON_Y, tiers_low + (int)((state >> 16) & 1u),
                       tier_h, base_half, colours);
        }
        x += min_gap + (int)((state >> 8) % (uint32_t)jitter);
    }
}


void backdrop_paint_halo(SDL_Surface *s, int cx, int cy, int radius, uint32_t tint)
{
    for (int y = cy - radius; y <= cy + radius; y++) {
        for (int x = cx - radius; x <= cx + radius; x++) {
            const float d = sqrtf((float)((x - cx) * (x - cx) + (y - cy) * (y - cy)));
            uint32_t rgb;
            int alpha;
            if (d > (float)radius || !paint_get(s, x, y, &rgb, &alpha)) {
                continue;
            }
            const float fall = 1.0f - d / (float)radius;
            const int level = dither_level(fall * fall * 3.0f, x, y);
            if (level > 0) {
                paint_put(s, x, y, rgb_mix(rgb, tint, level * 52), 255);
            }
        }
    }
}

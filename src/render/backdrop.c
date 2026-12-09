#include "render/backdrop.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "render/paint.h"
#include "core/rng.h"

#define TWO_PI 6.2831853f

/* Where the ground starts: the mountains and pines stand on this line. */
#define HORIZON_Y (SCREEN_H - 2 * TILE_SIZE)

/* Every layer strip is this wide, so each repeats seamlessly. */
#define STRIP_W 1056

/* ------------------------------------------------------------------------
 * Small helpers
 * ---------------------------------------------------------------------- */

static float clampf(float v, float low, float high)
{
    return v < low ? low : (v > high ? high : v);
}

static int clampi(int v, int low, int high)
{
    return v < low ? low : (v > high ? high : v);
}

static float smooth(float v)
{
    v = clampf(v, 0.0f, 1.0f);
    return v * v * (3.0f - 2.0f * v);
}

/* A strip's x wraps; paint into it from any position. */
static void put_wrapped(SDL_Surface *s, int x, int y, uint32_t rgb, int alpha)
{
    paint_put(s, ((x % s->w) + s->w) % s->w, y, rgb, alpha);
}

/* Triangle wave in [0, amplitude] with the given period. */
static int triangle_wave(int x, int period, int amplitude)
{
    const int t = ((x % period) + period) % period;
    const int d = t < period / 2 ? t : period - t;
    return d * amplitude / (period / 2);
}

/* ------------------------------------------------------------------------
 * Sky: a dithered gradient, the moon, the abyss under the floor
 * ---------------------------------------------------------------------- */

static const uint32_t k_sky[] = {
    0x050920, 0x0a1137, 0x101a52, 0x182a6c, 0x233f88, 0x3157a4, 0x4875ba,
    0x6a94c9, 0x93b5d8,
};
#define SKY_COUNT ((int)(sizeof k_sky / sizeof k_sky[0]))

/*
 * Steps through the sky palette with a short dithered blend where one colour
 * gives way to the next, so bands stay bands (retro) without a hard line.
 */
static uint32_t sky_colour(int x, int y)
{
    const float pos = (float)y / (float)HORIZON_Y * (float)(SKY_COUNT - 1);
    const int band = clampi((int)pos, 0, SKY_COUNT - 2);
    const float into = smooth((pos - (float)band - 0.3f) / 0.4f);
    const bool next = (float)bayer4(x, y) < into * 16.0f;
    return k_sky[band + (next ? 1 : 0)];
}

static void paint_sky(SDL_Surface *s)
{
    for (int y = 0; y < HORIZON_Y; y++) {
        for (int x = 0; x < s->w; x++) {
            paint_put(s, x, y, sky_colour(x, y), 255);
        }
    }
    /*
     * Below the horizon is the dark of a pit: wherever the floor is missing,
     * the sky shows a drop into the night, not more sky. It deepens as it
     * falls, with a faint cold haze rising from the bottom of the pit.
     */
    for (int y = HORIZON_Y; y < SCREEN_H; y++) {
        const float depth = (float)(y - HORIZON_Y) /
                            (float)(SCREEN_H - HORIZON_Y);
        for (int x = 0; x < s->w; x++) {
            const int level = dither_level((1.0f - depth) * 3.0f, x, y);
            static const uint32_t k_abyss[4] = { 0x03050f, 0x060a1c, 0x0a1230,
                                                 0x101a44 };
            paint_put(s, x, y, k_abyss[clampi(level, 0, 3)], 255);
        }
    }
}

#define MOON_RADIUS 14

/* A moon lit from the upper right, shaded as a sphere in four tones. */
static void paint_moon(SDL_Surface *s, int cx, int cy)
{
    static const uint32_t k_tone[4] = { 0xb9b490, 0xd9d4ae, 0xf1ecc8,
                                        0xfffbe2 };
    const float lx = 0.45f;
    const float ly = -0.55f;
    const float lz = 0.70f;

    for (int y = -MOON_RADIUS; y <= MOON_RADIUS; y++) {
        for (int x = -MOON_RADIUS; x <= MOON_RADIUS; x++) {
            const float nx = ((float)x + 0.5f) / (float)MOON_RADIUS;
            const float ny = ((float)y + 0.5f) / (float)MOON_RADIUS;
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
            const bool crater = d1 < 7.0f || d2 < 4.5f || d3 < 3.0f;
            const bool lip = (d1 >= 7.0f && d1 < 11.0f && x > -5 && y < 3) ||
                             (d2 >= 4.5f && d2 < 8.0f && x > 5);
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
 * Stars
 * ---------------------------------------------------------------------- */

static void make_stars(Backdrop *bd)
{
    uint32_t seed = 0x2545f491u;    /* fixed seed: the sky never changes */
    const int wanted = 78 * bd->view_w / MIN_SCREEN_W;
    int count = 0;

    for (int i = 0; i < wanted * 3 && count < BACKDROP_MAX_STARS &&
                    count < wanted; i++) {
        seed = rng_hash(seed + 0x9e3779b9u);
        const int x = (int)(seed % (uint32_t)bd->view_w);
        seed = rng_hash(seed);
        /* More stars high up, thinning toward the horizon. */
        const float t = (float)(seed % 1000u) / 1000.0f;
        const int y = (int)(t * t * 124.0f);
        const int dx = x - bd->moon_x;
        const int dy = y - bd->moon_y;
        if (dx * dx + dy * dy < 24 * 24) {
            continue;               /* the moon outshines them */
        }
        seed = rng_hash(seed);
        const uint32_t pick = seed % 10u;
        Star *star = &bd->stars[count++];
        star->x = x;
        star->y = y;
        star->phase = (float)(seed % 628u) / 100.0f;
        star->rate = 0.8f + (float)((seed >> 8) % 300u) / 100.0f;
        star->rgb = pick < 6 ? 0xdce8ff : (pick < 8 ? 0xfff2b0 : 0xb9d2ff);
        star->bright = pick == 9 || (seed >> 20) % 9u == 0;
    }
    bd->star_count = count;
}

/* ------------------------------------------------------------------------
 * Aurora: shimmering curtains of light, painted once, rippled when drawn
 * ---------------------------------------------------------------------- */

#define AURORA_H 84
#define AURORA_SLICE 4

static SDL_Texture *make_aurora(SDL_Renderer *renderer, int width)
{
    SDL_Surface *s = paint_surface(width, AURORA_H);
    if (s == NULL) {
        return NULL;
    }
    static const uint32_t k_green = 0x42ffae;
    static const uint32_t k_teal = 0x2fcfe0;
    static const uint32_t k_violet = 0x8a62ff;

    for (int x = 0; x < width; x++) {
        const float fx = (float)x;
        /* Curtain height varies slowly across; the rays vary quickly. */
        const float envelope = 0.55f + 0.30f * sinf(fx * 0.017f + 0.8f) +
                               0.15f * sinf(fx * 0.049f + 2.1f);
        const float ray = 0.6f + 0.4f * (float)(hash2(x / 2, 0, 0xa0u) % 100u) /
                                     100.0f;
        const float reach = (float)AURORA_H * envelope * ray;
        for (int y = 0; y < AURORA_H; y++) {
            const float up = (float)(AURORA_H - 1 - y);    /* from the bottom */
            float v = 1.0f - up / reach;
            if (v <= 0.0f) {
                continue;
            }
            v = powf(v, 1.35f);
            v *= smooth(up / 5.0f);                        /* crisp-ish hem */
            const int level = dither_level(v * 4.0f, x, y);
            if (level <= 0) {
                continue;
            }
            uint32_t rgb = v > 0.5f ? rgb_mix(k_teal, k_green, (int)((v - 0.5f) * 512.0f))
                                    : rgb_mix(k_violet, k_teal, (int)(v * 512.0f));
            paint_put(s, x, y, rgb, clampi(level * 255 / 4, 0, 255));
        }
    }
    SDL_Texture *texture = paint_texture(renderer, s);
    if (texture != NULL) {
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_ADD);
    }
    return texture;
}

/* ------------------------------------------------------------------------
 * Clouds: lit on top by the moon, shaded underneath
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
                        uint32_t salt)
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
            uint32_t rgb = 0x2b3f7c;
            int alpha = 150;
            if (depth < 0.16f) {
                rgb = 0x86a6dc;
            } else if (depth < 0.5f) {
                rgb = 0x506fb0;
            }
            if (bottom - y < 2 && ((x + y) & 1) != 0) {
                continue;                       /* feathered underside */
            }
            if (y - top < 1 && ((x + y) & 1) != 0) {
                alpha = 90;
            }
            put_wrapped(s, x, y, rgb, alpha);
        }
    }
}

static SDL_Surface *build_clouds(void)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    const int count = 7;
    for (int i = 0; i < count; i++) {
        const uint32_t r = hash2(i, 9, 0xc10dU);
        const int cx = i * STRIP_W / count + (int)(r % 60u);
        const int cy = 44 + (int)((r >> 8) % 62u);
        const int w = 80 + (int)((r >> 16) % 90u);
        paint_cloud(s, cx, cy, w, 12 + (int)((r >> 4) % 12u), (uint32_t)i);
    }
    return s;
}

/* ------------------------------------------------------------------------
 * Mountains, lit on the side that faces the moon and hazy toward the base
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

typedef struct Range {
    int phase;
    int period;
    int amplitude;
    int swell;          /* peak-to-peak height of the slow swell, in pixels */
    int min_height;
    int snow_line;
    uint32_t lit;       /* faces the moon */
    uint32_t shade;
    uint32_t haze;      /* what the foot of the range fades into */
    uint32_t snow_lit;
    uint32_t snow_shade;
    uint32_t salt;
    int salt_phase;     /* where the swell starts */
} Range;

static int range_height(const Range *r, int x)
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
static int mountain_light(const Range *r, int x, int y)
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
    const float valley = smooth(((float)(r->period / 2) - (float)abs(d)) /
                                ((float)r->period / 4.0f));
    const int level = dither_level((side * valley + 1.0f) * 2.0f, x, y);
    return clampi(level, 0, 4);
}

static void paint_mountains(SDL_Surface *s, const Range *r)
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

static SDL_Surface *build_far_mountains(void)
{
    SDL_Surface *s = paint_surface(FAR_STRIP_WIDTH, SCREEN_H);
    if (s != NULL) {
        const Range far_range = { 30, FAR_RANGE_PERIOD, 40, 14, 28, 50,
                                  0x3b5c9c, 0x2a4580, 0x6f93c6,
                                  0xe6f1ff, 0xa5bde3, 0xfa11u, 40 };
        paint_mountains(s, &far_range);
    }
    return s;
}

static SDL_Surface *build_near_mountains(void)
{
    SDL_Surface *s = paint_surface(NEAR_STRIP_WIDTH, SCREEN_H);
    if (s != NULL) {
        const Range near_range = { 0, NEAR_RANGE_PERIOD, 22, 8, 14, 40,
                                   0x273f78, 0x1a2c5c, 0x3e5c98,
                                   0xc4d6f2, 0x8ea6d4, 0x4ea2u, 170 };
        paint_mountains(s, &near_range);
    }
    return s;
}

/* ------------------------------------------------------------------------
 * Mist: low banks of fog, quantised and dithered
 * ------------------------------------------------------------------------ */

static SDL_Surface *build_mist(int centre_y, int thickness, uint32_t rgb,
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
 * Forests, and a cabin with a lit window
 * ---------------------------------------------------------------------- */

static void paint_pine(SDL_Surface *s, int x, int base_y, int tiers,
                       int tier_h, int base_half, uint32_t body, uint32_t lit,
                       uint32_t snow)
{
    paint_rect(s, x - 1, base_y - 3, 3, 3, 0x241824, 255);      /* trunk */
    for (int t = 0; t < tiers; t++) {
        const int bottom = base_y - 3 - t * (tier_h - 2);
        const int half_base = base_half - t * 2;
        for (int row = 0; row < tier_h; row++) {
            const int half = 1 + row * half_base / tier_h;
            for (int dx = -half; dx <= half; dx++) {
                uint32_t rgb = dx > half / 3 ? lit : body;      /* moonlit side */
                if (row <= 1) {
                    rgb = dx > 0 ? snow : rgb_mix(snow, body, 110);
                }
                put_wrapped(s, x + dx, bottom - tier_h + row, rgb, 255);
            }
        }
    }
}

/* Pines spaced irregularly along the strip, clear of its ends. */
static void paint_pines(SDL_Surface *s, uint32_t seed, int min_gap, int jitter,
                        int tiers_low, int tier_h, int base_half,
                        uint32_t body, uint32_t lit, uint32_t snow,
                        int skip_from, int skip_to)
{
    int x = 10;
    uint32_t state = seed;

    while (x < s->w - 10) {
        state = rng_hash(state + 0x9e3779b9u);
        if (x < skip_from || x > skip_to) {
            paint_pine(s, x, HORIZON_Y, tiers_low + (int)((state >> 16) & 1u),
                       tier_h, base_half, body, lit, snow);
        }
        x += min_gap + (int)((state >> 8) % (uint32_t)jitter);
    }
}

#define CABIN_X 520

/* A little cabin in the distance; returns its window's position. */
static void paint_cabin(SDL_Surface *s, BackdropLight *window)
{
    const int cx = CABIN_X;
    const int base = HORIZON_Y;

    paint_rect(s, cx - 13, base - 14, 26, 14, 0x2a2142, 255);   /* walls */
    paint_rect(s, cx + 6, base - 14, 7, 14, 0x211a37, 255);     /* shaded end */
    paint_rect(s, cx + 7, base - 24, 4, 8, 0x241c38, 255);      /* chimney */
    paint_rect(s, cx + 6, base - 25, 6, 2, 0xcfdcf3, 255);
    for (int row = 0; row < 11; row++) {                        /* roof */
        const int half = 17 - row * 17 / 11;
        for (int dx = -half; dx <= half; dx++) {
            uint32_t rgb = row < 3 ? (dx > 0 ? 0xe8f2ff : 0xb4c8ea)
                                   : (dx > 0 ? 0x6e7fb8 : 0x4a5a94);
            paint_put(s, cx + dx, base - 14 - row, rgb, 255);
        }
    }
    paint_rect(s, cx - 8, base - 10, 5, 4, 0x4a3550, 255);      /* window */
    paint_rect(s, cx - 7, base - 9, 3, 2, 0xffd26e, 255);
    paint_put(s, cx - 7, base - 9, 0xfff3c0, 255);
    paint_rect(s, cx + 1, base - 8, 4, 8, 0x150f26, 255);       /* door */
    for (int i = 0; i < 4; i++) {                               /* smoke */
        paint_put(s, cx + 9 + (i % 2), base - 28 - i * 3, 0xa8b8dc, 110 - i * 22);
    }
    window->x = cx - 5;
    window->y = base - 8;
}

static SDL_Surface *build_far_forest(BackdropLight *window)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s != NULL) {
        paint_pines(s, 0x7f0e5a11u, 8, 9, 2, 8, 6, 0x14224e, 0x213b74,
                    0x7c98d0, CABIN_X - 22, CABIN_X + 22);
        paint_cabin(s, window);
    }
    return s;
}

static SDL_Surface *build_near_pines(void)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s != NULL) {
        paint_pines(s, 0x9e3779b9u, 22, 20, 2, 7, 8, 0x0b1636, 0x16285c,
                    0x8aa4d6, 0, 0);
    }
    return s;
}

/* ------------------------------------------------------------------------
 * Creation
 * ---------------------------------------------------------------------- */

bool backdrop_layer_make(ParallaxLayer *layer, SDL_Renderer *renderer,
                       SDL_Surface *surface, int speed_percent, float drift)
{
    if (surface == NULL) {
        return false;
    }
    layer->width = surface->w;
    layer->speed_percent = speed_percent;
    layer->drift = drift;
    layer->texture = paint_texture(renderer, surface);
    if (layer->texture != NULL) {
        SDL_SetTextureBlendMode(layer->texture, SDL_BLENDMODE_BLEND);
    }
    return layer->texture != NULL;
}

enum {
    LAYER_CLOUDS,
    LAYER_FAR_MOUNTAINS,
    LAYER_FAR_MIST,
    LAYER_NEAR_MOUNTAINS,
    LAYER_FAR_FOREST,
    LAYER_LOW_MIST,
    LAYER_NEAR_PINES
};

_Static_assert(LAYER_NEAR_PINES + 1 == BACKDROP_LAYERS, "layer list mismatch");

static bool build_layers(Backdrop *bd, SDL_Renderer *renderer)
{
    BackdropLight window = { LAYER_FAR_FOREST, 0, 0 };

    /* Each surface is made as its layer is reached: a layer that fails leaves no later picture unclaimed. */
    const bool ok =
        backdrop_layer_make(&bd->layers[LAYER_CLOUDS], renderer, build_clouds(), 4,
                   2.2f) &&
        backdrop_layer_make(&bd->layers[LAYER_FAR_MOUNTAINS], renderer,
                   build_far_mountains(), 9, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_FAR_MIST], renderer,
                   build_mist(HORIZON_Y - 18, 22, 0x9ab6e2, 150, 0.4f), 14,
                   3.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_NEAR_MOUNTAINS], renderer,
                   build_near_mountains(), 20, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_FAR_FOREST], renderer,
                   build_far_forest(&window), 34, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_LOW_MIST], renderer,
                   build_mist(HORIZON_Y - 6, 13, 0xb4c8ee, 130, 2.0f), 44,
                   -2.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_NEAR_PINES], renderer, build_near_pines(),
                   58, 0.0f);
    if (ok) {
        bd->lights[bd->light_count++] = window;
    }
    return ok;
}

bool backdrop_create(Backdrop *bd, SDL_Renderer *renderer, int view_w)
{
    memset(bd, 0, sizeof *bd);
    if (view_w < MIN_SCREEN_W) {
        return false;
    }
    bd->view_w = view_w;
    bd->moon_x = view_w * 206 / MIN_SCREEN_W;   /* upper right, at any width */
    bd->moon_y = 38;
    bd->aurora_h = AURORA_H;

    SDL_Surface *sky = paint_surface(view_w, SCREEN_H);
    if (sky != NULL) {
        paint_sky(sky);
        paint_moon(sky, bd->moon_x, bd->moon_y);
    }
    bd->sky = paint_texture(renderer, sky);
    bd->aurora = make_aurora(renderer, view_w);
    make_stars(bd);

    if (bd->sky == NULL || bd->aurora == NULL || !build_layers(bd, renderer)) {
        backdrop_destroy(bd);
        return false;
    }
    return true;
}

void backdrop_destroy(Backdrop *bd)
{
    if (bd->sky != NULL) {
        SDL_DestroyTexture(bd->sky);
    }
    if (bd->aurora != NULL) {
        SDL_DestroyTexture(bd->aurora);
    }
    for (int i = 0; i < BACKDROP_LAYERS; i++) {
        if (bd->layers[i].texture != NULL) {
            SDL_DestroyTexture(bd->layers[i].texture);
        }
    }
    memset(bd, 0, sizeof *bd);
}

/* ------------------------------------------------------------------------
 * Drawing
 * ---------------------------------------------------------------------- */

static void draw_stars(SDL_Renderer *renderer, const Backdrop *bd, float time)
{
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < bd->star_count; i++) {
        const Star *star = &bd->stars[i];
        /* Mostly steady with a brighter beat now and then: a sharper curve
         * reads as twinkling, not as a slow fade. */
        const float wave = sinf(time * star->rate + star->phase);
        const float b = clampf(0.62f + 0.5f * wave, 0.25f, 1.0f);
        const int alpha = (int)(b * 255.0f);
        const SDL_Rect dot = { star->x, star->y, 1, 1 };
        SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(star->rgb),
                               (Uint8)rgb_g(star->rgb),
                               (Uint8)rgb_b(star->rgb), (Uint8)alpha);
        SDL_RenderFillRect(renderer, &dot);
        if (star->bright && b > 0.85f) {
            const SDL_Rect arms[4] = { { star->x - 1, star->y, 1, 1 },
                                       { star->x + 1, star->y, 1, 1 },
                                       { star->x, star->y - 1, 1, 1 },
                                       { star->x, star->y + 1, 1, 1 } };
            SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(star->rgb),
                                   (Uint8)rgb_g(star->rgb),
                                   (Uint8)rgb_b(star->rgb), 120);
            SDL_RenderFillRects(renderer, arms, 4);
        }
    }
}

/* The aurora is drawn in narrow slices, each rippled and pulsed on its own. */
static void draw_aurora(SDL_Renderer *renderer, const Backdrop *bd, float time)
{
    const int base_y = 20;

    for (int x = 0; x < bd->view_w; x += AURORA_SLICE) {
        const float fx = (float)x;
        const float sway = 3.0f * sinf(time * 0.45f + fx * 0.025f) +
                           4.0f * sinf(time * 0.21f + fx * 0.011f + 1.0f);
        const float pulse = 0.5f + 0.5f * sinf(time * 0.33f + fx * 0.016f);
        const SDL_Rect src = { x, 0, AURORA_SLICE, bd->aurora_h };
        const SDL_Rect dst = { x, base_y + (int)floorf(sway + 0.5f),
                               AURORA_SLICE, bd->aurora_h };
        SDL_SetTextureAlphaMod(bd->aurora, (Uint8)(20.0f + 58.0f * pulse));
        SDL_RenderCopy(renderer, bd->aurora, &src, &dst);
    }
}

static int layer_shift(const ParallaxLayer *layer, int camera_px, float time)
{
    const int scrolled = camera_px * layer->speed_percent / 100 +
                         (int)floorf(time * layer->drift);
    return ((scrolled % layer->width) + layer->width) % layer->width;
}

static void draw_layer(SDL_Renderer *renderer, const ParallaxLayer *layer,
                       int shift, int view_w)
{
    for (int x = -shift; x < view_w; x += layer->width) {
        const SDL_Rect dst = { x, 0, layer->width, SCREEN_H };
        SDL_RenderCopy(renderer, layer->texture, NULL, &dst);
    }
}

void backdrop_layer_draw(SDL_Renderer *renderer, const ParallaxLayer *layer,
                         int camera_px, float time, int view_w)
{
    draw_layer(renderer, layer, layer_shift(layer, camera_px, time), view_w);
}

/* Lit windows flicker like a fire behind the glass. */
static void draw_lights(SDL_Renderer *renderer, const Backdrop *bd,
                        const Lighting *lighting, int layer_index, int shift,
                        float time)
{
    for (int i = 0; i < bd->light_count; i++) {
        const BackdropLight *light = &bd->lights[i];
        if (light->layer != layer_index) {
            continue;
        }
        const ParallaxLayer *layer = &bd->layers[layer_index];
        const float flicker = 0.78f + 0.12f * sinf(time * 9.0f + (float)light->x) +
                              0.10f * sinf(time * 23.7f);
        for (int x = light->x - shift; x < bd->view_w + 16; x += layer->width) {
            lighting_glow(renderer, lighting, GLOW_WARM, x, light->y,
                          (int)(flicker * 190.0f));
        }
    }
}

void backdrop_draw(SDL_Renderer *renderer, const Backdrop *bd,
                   const Lighting *lighting, int camera_px, float time)
{
    const SDL_Rect screen = { 0, 0, bd->view_w, SCREEN_H };

    SDL_RenderCopy(renderer, bd->sky, NULL, &screen);
    draw_stars(renderer, bd, time);
    draw_aurora(renderer, bd, time);
    lighting_glow(renderer, lighting, GLOW_MOON, bd->moon_x, bd->moon_y,
                  (int)(120.0f + 14.0f * sinf(time * 0.6f)));

    for (int i = 0; i < BACKDROP_LAYERS; i++) {
        const int shift = layer_shift(&bd->layers[i], camera_px, time);
        draw_layer(renderer, &bd->layers[i], shift, bd->view_w);
        draw_lights(renderer, bd, lighting, i, shift, time);
    }
}

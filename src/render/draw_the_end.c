/*
 * draw_the_end.[ch] - See draw_the_end.h.
 */
#include "render/draw_the_end.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_toon.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/soft_glow.h"

#define OUTLINE 0x3c0c14
#define GOLD 0xffc830
#define GOLD_HI 0xfff6c0
#define SNOW 0xf4faff
#define TALL 46.0f
#define HALF_STROKE 5.0f
#define MAX_PATH 9
#define MAX_PATHS 3

#define P(x, y) toon_pt((x), (y))

typedef struct Path {
    int count;
    float at[MAX_PATH][2];
} Path;

typedef struct Letter {
    float width;
    int paths;
    Path path[MAX_PATHS];
} Letter;

static const Letter k_t = { 30.0f, 2, { { 2, { { 0, 0 }, { 30, 0 } } }, { 2, { { 15, 0 }, { 15, TALL } } } } };
static const Letter k_h = { 26.0f, 3, { { 2, { { 0, 0 }, { 0, TALL } } }, { 2, { { 26, 0 }, { 26, TALL } } }, { 2, { { 0, 23 }, { 26, 23 } } } } };
static const Letter k_e = { 23.0f, 2, { { 4, { { 23, 0 }, { 0, 0 }, { 0, TALL }, { 23, TALL } } }, { 2, { { 0, 23 }, { 17, 23 } } } } };
static const Letter k_n = { 28.0f, 1, { { 4, { { 0, TALL }, { 0, 0 }, { 28, TALL }, { 28, 0 } } } } };
static const Letter k_d = { 28.0f, 2, { { 2, { { 0, 0 }, { 0, TALL } } }, { 7, { { 0, 0 }, { 13, 0 }, { 24, 8 }, { 28, 23 }, { 24, 38 }, { 13, TALL }, { 0, TALL } } } } };

static const Letter *const k_word[6] = { &k_t, &k_h, &k_e, &k_e, &k_n, &k_d };
static const int k_gap_after[6] = { 14, 14, 34, 14, 14, 0 };

static float segment_length(const Path *p, int i)
{
    return hypotf(p->at[i + 1][0] - p->at[i][0], p->at[i + 1][1] - p->at[i][1]);
}

static float word_length(void)
{
    float total = 0.0f;
    for (int l = 0; l < 6; l++) {
        for (int k = 0; k < k_word[l]->paths; k++) {
            for (int i = 0; i + 1 < k_word[l]->path[k].count; i++) {
                total += segment_length(&k_word[l]->path[k], i);
            }
        }
    }
    return total;
}

static int word_width(void)
{
    int w = 0;
    for (int l = 0; l < 6; l++) {
        w += (int)k_word[l]->width + k_gap_after[l];
    }
    return w;
}

static void four_point(SDL_Renderer *renderer, int x, int y, int arm, uint32_t rgb)
{
    fill_row(renderer, x - arm, y, 2 * arm + 1, rgb);
    for (int i = -arm; i <= arm; i++) {
        fill_square(renderer, rgb, x, y + i, 1);
    }
    fill_square(renderer, 0xffffff, x - 1, y - 1, 3);
}

/* One letter as far as `left` px of pen have gone; returns the pen still unspent, and where the pen is if it stops inside this letter. */
static float letter(SDL_Renderer *renderer, const Letter *l, int x, int y, float left, ToonPt *pen, int *writing)
{
    if (left <= 0.0f) {
        return left;
    }
    const float mid = l->width / 2.0f, begin = left;
    toon_begin(44, -TALL / 2.0f, (ToonStance){ 1, 1.0f, 1.0f, 0.0f });
    for (int pass = 0; pass < 2; pass++) {                  /* the gold, then the light along it */
        float ink = begin;
        for (int k = 0; k < l->paths && ink > 0.0f; k++) {
            for (int i = 0; i + 1 < l->path[k].count && ink > 0.0f; i++) {
                const Path *p = &l->path[k];
                const float length = segment_length(p, i), u = minf(ink / length, 1.0f);
                const ToonPt a = P(p->at[i][0] - mid, p->at[i][1]);
                const ToonPt b = toon_mix(a, P(p->at[i + 1][0] - mid, p->at[i + 1][1]), u);
                if (pass == 0) {
                    toon_limb(a, b, HALF_STROKE, HALF_STROKE, GOLD, TOON_ROUND, i == 0 && k == 0 ? TOON_NEW : TOON_JOIN);
                } else {
                    toon_limb(P(a.x - 1.5f, a.y - 1.5f), P(b.x - 1.5f, b.y - 1.5f), 1.0f, 1.0f, GOLD_HI, TOON_FLAT, TOON_JOIN);
                }
                ink -= length;
                if (pass == 0 && ink <= 0.0f && u < 1.0f) {
                    *pen = P((float)x + b.x + mid, (float)y + b.y);
                    *writing = 1;
                }
            }
        }
        if (pass == 1) {
            left = ink;
        }
    }
    if (left > 0.0f) {                                       /* finished: snow settles on its tops */
        for (int k = 0; k < l->paths; k++) {
            for (int i = 0; i + 1 < l->path[k].count; i++) {
                const Path *p = &l->path[k];
                if (p->at[i][1] == 0.0f && p->at[i + 1][1] == 0.0f) {
                    for (float at = 0.0f; at <= segment_length(p, i); at += 4.0f) {
                        const ToonPt a = toon_mix(P(p->at[i][0] - mid, 0.0f), P(p->at[i + 1][0] - mid, 0.0f), at / segment_length(p, i));
                        toon_ellipse(P(a.x, -HALF_STROKE + 0.5f), 3.6f, 2.4f + (float)((int)at % 3) * 0.4f, 0.0f, SNOW, TOON_ROUND, at == 0.0f ? TOON_NEW : TOON_JOIN);
                    }
                }
            }
        }
    }
    toon_end(renderer, x + (int)mid, y, OUTLINE, 60);
    return left;
}

/* A rocket's bloom: a ring of embers going out and falling. */
static void firework(SDL_Renderer *renderer, int x, int y, float age, uint32_t rgb)
{
    if (age < 0.0f || age > 1.3f) {
        return;
    }
    const float reach = 34.0f * (1.0f - (1.0f - age / 1.3f) * (1.0f - age / 1.3f));
    for (int i = 0; i < 18; i++) {
        const float a = (float)i * 0.349f;
        for (int tail = 0; tail < 3; tail++) {
            const float r = reach - (float)tail * 4.0f;
            if (r > 0.0f && age + (float)tail * 0.2f < 1.3f) {
                fill_square(renderer, tail == 0 ? 0xffffff : rgb, x + (int)lroundf(cosf(a) * r), y + (int)lroundf(sinf(a) * r + age * age * 12.0f), tail == 0 && age < 0.6f ? 2 : 1);
            }
        }
    }
}

static void lights(SDL_Renderer *renderer, int view_w, float t)
{
    static const uint32_t k_bulb[4] = { 0xff4050, 0x50e070, 0x50a0ff, 0xffd030 };
    for (int x = 0; x < view_w; x++) {                       /* two swags of wire */
        const float u = fmodf((float)x / (float)view_w * 2.0f, 1.0f);
        const int y = 12 + (int)lroundf(4.0f * u * (1.0f - u) * 22.0f);
        fill_square(renderer, 0x1c4430, x, y, 1);
        if (x % 17 == 8) {
            const int which = (x / 17) % 4;
            const bool on = ((int)(t * 3.0f) + x / 17) % 3 != 0;
            if (on) {
                soft_glow_draw(renderer, (SDL_Rect){ x - 2, y + 4, 5, 6 }, 7, k_bulb[which], SOFT_GLOW_PEAK);
            }
            fill_square(renderer, 0x2a6448, x - 1, y + 1, 3);
            for (int row = 0; row < 6; row++) {
                const int w = row == 0 || row == 5 ? 3 : 5;
                fill_row(renderer, x - w / 2, y + 4 + row, w, on ? k_bulb[which] : rgb_mix(k_bulb[which], 0x101030, 150));
            }
            if (on) {
                fill_square(renderer, 0xffffff, x - 1, y + 5, 1);
            }
        }
    }
}

void draw_the_end(SDL_Renderer *renderer, int view_w, float t)
{
    const int x0 = (view_w - word_width()) / 2, y = 90;
    const float written = clampf(t / THE_END_WRITING, 0.0f, 1.0f);
    for (int i = 0; i < 70; i++) {                           /* snow */
        const uint32_t h = hash2(i, 5, 0x35u);
        const float fall = fmodf((float)((h >> 8) % 224u) + t * (14.0f + (float)(h % 20u)), (float)SCREEN_H);
        fill_square(renderer, 0xdce8ff, (int)(h % (uint32_t)view_w) + (int)lroundf(sinf(t * 1.3f + (float)i) * 5.0f), (int)fall, i % 7 == 0 ? 2 : 1);
    }
    if (written >= 1.0f) {
        const float since = t - THE_END_WRITING;
        static const struct { float x, y, at; uint32_t rgb; } k_bloom[6] = { { 0.16f, 66, 0.0f, 0xff5060 }, { 0.83f, 58, 0.4f, 0x60e080 }, { 0.5f, 44, 0.9f, 0xffd040 },
                                                                            { 0.26f, 172, 1.3f, 0x60b0ff }, { 0.72f, 180, 1.8f, 0xe070ff }, { 0.9f, 140, 2.2f, 0xffb040 } };
        for (int i = 0; i < 6; i++) {
            firework(renderer, (int)(k_bloom[i].x * (float)view_w), (int)k_bloom[i].y, fmodf(since + 3.0f - k_bloom[i].at, 2.6f), k_bloom[i].rgb);
        }
        lights(renderer, view_w, t);
    }
    float left = written < 1.0f ? word_length() * written : word_length() + 1.0f;          /* done: no rounding leaves the last stroke short */
    ToonPt pen = { 0.0f, 0.0f };
    int writing = 0;
    for (int l = 0, x = x0; l < 6; x += (int)k_word[l]->width + k_gap_after[l], l++) {
        const float bounce = written >= 1.0f ? sinf((t - THE_END_WRITING) * 2.6f - (float)l * 0.6f) * 2.0f : 0.0f;
        left = letter(renderer, k_word[l], x, y + (int)lroundf(bounce), left, &pen, &writing);
    }
    if (writing != 0) {                                      /* the comet that writes it */
        for (int i = 0; i < 24; i++) {
            const float u = fmodf(t * 2.3f + (float)i * 0.131f, 1.0f), a = (float)i * 2.4f;
            fill_square(renderer, u < 0.3f ? 0xffffff : u < 0.65f ? 0xfff0a0 : 0x90d0ff, (int)(pen.x + cosf(a) * u * 20.0f), (int)(pen.y + sinf(a) * u * 14.0f + u * u * 18.0f), u < 0.4f ? 2 : 1);
        }
        four_point(renderer, (int)pen.x, (int)pen.y, 7, 0xfff0a0);
    } else {
        for (int i = 0; i < 12; i++) {                       /* glints that wink about the letters */
            const float u = fmodf(t * 0.7f + (float)i * 0.283f, 1.0f);
            const uint32_t h = hash2(i, (int)(t * 0.7f + (float)i * 0.283f), 0x71u);
            if (u < 0.6f) {
                four_point(renderer, x0 - 8 + (int)(h % (uint32_t)(word_width() + 16)), y - 10 + (int)((h >> 9) % (uint32_t)(TALL + 20.0f)), 1 + (int)(sinf(u / 0.6f * 3.14159f) * 4.0f), 0xfff8d0);
            }
        }
    }
}

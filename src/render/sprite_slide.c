/*
 * sprite_slide.[ch] - Glacier Slide's obstacles (see sprite_slide.h).
 */
#include "render/sprite_slide.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/part_shapes.h"
#include "render/paint.h"
#include "render/shape_tone.h"
#include "render/sprites.h"

#define OUTLINE 0x1b2440u           /* the navy ink of the brief's style, mixed into what it borders by paint_outline */

#define STONE 0x9aa3b8u
#define ROCK 0x565d78u
#define ROCK_LIT 0x8a93ac
#define SNOW 0xf4f9ffu
#define SNOW_SHADE 0xb6c9eeu
#define ICE 0x6cc4f6u
#define ICE_DEEP 0x2c7ed0u
#define ICE_GLINT 0xeaf9ffu
#define COAL 0x1d1a26u
#define CARROT 0xff8a2au
#define CARROT_SHADE 0xc2561au
#define TWIG 0x6b4a30u
#define CAP_RED 0xd8322eu
#define CAP_BAND 0x8c1d28u
#define GOLD 0xffd25cu
#define TOP_HAT 0x2a2536u
#define HAT_BAND 0xb8323au

static const uint32_t k_scarves[SLIDE_SNOWMAN_LOOKS][2] = {
    { 0xd8322eu, 0xff6a54u },       /* red */
    { 0x2fa8a0u, 0x7fe8d8u },       /* teal */
    { 0xf2b02eu, 0xffe08au },       /* sun yellow */
};

/* A pixel of the sprite: x from its middle, `up` from its ground line. */
typedef struct Spot {
    float x;
    float up;
} Spot;

static Spot spot(int col, int row, int w, int h)
{
    return (Spot){ (float)col - ((float)w - 1.0f) / 2.0f, (float)(h - 1 - SLIDE_FOOT - row) };
}

/* Snow on the top of a rounded form: the upper `depth` px of its silhouette, thicker toward the lit right. */
static bool snow_cap(Spot s, float cx, float cy, float rx, float ry, float depth)
{
    const float dy = (s.up - cy) / ry;
    const float dx = (s.x - cx) / rx;
    return dx * dx + dy * dy <= 1.0f && s.up > cy + ry - depth - 1.5f * dx - (dx > 0.2f ? 0.0f : 0.6f) * (1.0f + dx);
}

/* ---- Stones ------------------------------------------------------------------------------------- */

static int stone_colour(int look, Spot s)
{
    static const float k_rx[SLIDE_STONE_LOOKS] = { 7.0f, 8.5f, 6.0f, 8.0f };
    static const float k_ry[SLIDE_STONE_LOOKS] = { 5.2f, 5.0f, 5.8f, 4.4f };
    const float rx = k_rx[look];
    const float ry = k_ry[look];
    const float cy = 0.5f;
    if (!part_in_ellipse(s.x, s.up, 0.0f, cy, rx, ry) || s.up < -0.5f) {
        return -1;
    }
    if (snow_cap(s, 0.0f, cy, rx, ry, 1.8f)) {
        return (int)(s.x > 0.0f ? SNOW : rgb_mix(SNOW, SNOW_SHADE, 90));
    }
    return (int)part_tone(STONE, s.x, s.up, 0.0f, cy, rx, ry);
}

static void paint_stone(SDL_Surface *surface, int x, int y, int look)
{
    for (int row = 0; row < SLIDE_STONE_H; row++) {
        for (int col = 0; col < SLIDE_STONE_W; col++) {
            const int c = stone_colour(look, spot(col, row, SLIDE_STONE_W, SLIDE_STONE_H));
            if (c >= 0) {
                paint_put(surface, x + col, y + row, (uint32_t)c, 255);
            }
        }
    }
    paint_outline(surface, (SDL_Rect){ x, y, SLIDE_STONE_W, SLIDE_STONE_H }, OUTLINE, 150);
}

/* ---- Rocks: dark and faceted ------------------------------------------------------------------------ */

float sprite_slide_rock_height(int size)
{
    return 13.0f + 3.4f * (float)clampi(size, 0, SLIDE_ROCK_SIZES - 1);        /* 13, 16, 20, 23 px: 0.8 .. 1.4 m */
}

/* A boulder is three lumps (ellipses) fused: where each stands and how big depends on its look, so each of the three reads as a different rock. */
typedef struct Lump {
    float cx, cy, rx, ry;
} Lump;

static void rock_lumps(int look, float h, Lump out[3])
{
    static const float k_x[SLIDE_ROCK_LOOKS][3] = { { 0.0f, -0.52f, 0.5f }, { 0.05f, -0.46f, 0.55f }, { -0.1f, -0.6f, 0.38f } };
    static const float k_up[SLIDE_ROCK_LOOKS][3] = { { 0.46f, 0.30f, 0.62f }, { 0.55f, 0.36f, 0.28f }, { 0.50f, 0.26f, 0.40f } };
    static const float k_rx[SLIDE_ROCK_LOOKS][3] = { { 0.86f, 0.46f, 0.44f }, { 0.78f, 0.50f, 0.40f }, { 0.74f, 0.44f, 0.5f } };
    static const float k_ry[SLIDE_ROCK_LOOKS][3] = { { 0.46f, 0.30f, 0.38f }, { 0.52f, 0.32f, 0.26f }, { 0.50f, 0.28f, 0.34f } };
    for (int i = 0; i < 3; i++) {
        out[i] = (Lump){ k_x[look][i] * h, k_up[look][i] * h, k_rx[look][i] * h, k_ry[look][i] * h };
    }
}

/* The lump covering (x, up) that the light reaches first (the top-right-most), or -1; and the highest the rock stands at x. */
static int rock_lump_at(const Lump lumps[3], float x, float up)
{
    int best = -1;
    for (int i = 0; i < 3; i++) {
        if (part_in_ellipse(x, up, lumps[i].cx, lumps[i].cy, lumps[i].rx, lumps[i].ry) && (best < 0 || lumps[i].cy > lumps[best].cy)) {
            best = i;
        }
    }
    return best;
}

static float rock_top(const Lump lumps[3], float x)
{
    float top = -1.0f;
    for (int i = 0; i < 3; i++) {
        const float dx = (x - lumps[i].cx) / lumps[i].rx;
        if (dx * dx <= 1.0f) {
            top = fmaxf(top, lumps[i].cy + lumps[i].ry * sqrtf(1.0f - dx * dx));
        }
    }
    return top;
}

static int rock_colour(int arg, Spot s)
{
    const int look = arg % SLIDE_ROCK_LOOKS;
    const float h = sprite_slide_rock_height(arg / SLIDE_ROCK_LOOKS);
    Lump lumps[3];
    rock_lumps(look, h * 1.06f, lumps);
    const int lump = rock_lump_at(lumps, s.x, s.up);
    if (lump < 0 || s.up < -0.5f) {
        return -1;
    }
    const float top = rock_top(lumps, s.x);
    if (s.up > top - (s.x > 0.0f ? 2.6f : 2.0f) && top > h * 0.34f) {
        return (int)(s.x > -h * 0.2f ? SNOW : SNOW_SHADE);                         /* snow settled on top, thicker on the lit side */
    }
    const Lump *l = &lumps[lump];
    uint32_t c = part_tone(ROCK, s.x, s.up, l->cx, l->cy, l->rx, l->ry);
    /* A light facet on the upper right of each lump, a dark seam where the lumps meet, a crack, and a rim light on the right edge. */
    if (rock_lump_at(lumps, s.x + 1.3f, s.up) < 0) {
        c = rgb_mix(c, 0xbcc6e6u, 150);
    } else if ((s.x - l->cx) > l->rx * 0.35f && (s.up - l->cy) > -l->ry * 0.2f) {
        c = rgb_mix(c, ROCK_LIT, 120);
    }
    for (int i = 0; i < 3; i++) {
        if (i != lump && part_in_ellipse(s.x, s.up, lumps[i].cx, lumps[i].cy, lumps[i].rx + 0.9f, lumps[i].ry + 0.9f) && lumps[i].cy < l->cy) {
            c = rgb_dim(c);
        }
    }
    const float crack = s.x - (l->cx + 1.0f - (s.up - l->cy) * (look == 1 ? -0.5f : 0.4f));
    if (fabsf(crack) < 0.5f && s.up > h * 0.12f && s.up < top - 3.0f) {
        c = rgb_mix(ROCK, 0x14182cu, 200);
    }
    return (int)c;
}

static void paint_rock(SDL_Surface *surface, int x, int y, int arg)
{
    for (int row = 0; row < SLIDE_ROCK_H; row++) {
        for (int col = 0; col < SLIDE_ROCK_W; col++) {
            const int c = rock_colour(arg, spot(col, row, SLIDE_ROCK_W, SLIDE_ROCK_H));
            if (c >= 0) {
                paint_put(surface, x + col, y + row, (uint32_t)c, 255);
            }
        }
    }
    paint_outline(surface, (SDL_Rect){ x, y, SLIDE_ROCK_W, SLIDE_ROCK_H }, OUTLINE, 170);
}

/* ---- Ice blocks: glass, a bright edge, a cracked heart ------------------------------------------------- */

static int ice_colour(int look, Spot s)
{
    const float half = 6.6f;
    const float top = 13.0f;
    if (fabsf(s.x) > half || s.up < -0.5f || s.up > top) {
        return -1;
    }
    const float corner = (fabsf(s.x) > half - 1.2f && (s.up < 1.0f || s.up > top - 1.2f)) ? 1.0f : 0.0f;
    if (corner > 0.0f) {
        return -1;
    }
    const float u = clampf((top - s.up) / top, 0.0f, 1.0f);                 /* 0 the top .. 1 the foot */
    uint32_t c = rgb_mix(ICE, ICE_DEEP, (int)(u * 150.0f + (s.x < 0.0f ? 40.0f : 0.0f)));
    if (s.up > top - 1.5f || s.x > half - 1.3f) {
        c = ICE_GLINT;                                                       /* the lit top and right edges */
    }
    const float streak = s.x + s.up * 0.8f;
    if (fabsf(streak - (look == 0 ? 0.5f : look == 1 ? -3.0f : 2.5f)) < 0.7f && s.up > 3.0f && s.up < top - 2.5f) {
        c = rgb_mix(c, ICE_GLINT, 200);                                      /* a diagonal gleam */
    }
    if (fabsf(s.x + (float)(look - 1) * 1.5f - (s.up - 5.0f) * (look == 2 ? -0.6f : 0.5f)) < 0.5f && s.up > 2.0f && s.up < 9.0f) {
        c = rgb_mix(ICE_DEEP, 0x0f3f8fu, 120);                               /* the crack in its heart */
    }
    return (int)c;
}

static void paint_ice(SDL_Surface *surface, int x, int y, int look)
{
    for (int row = 0; row < SLIDE_ICE_H; row++) {
        for (int col = 0; col < SLIDE_ICE_W; col++) {
            const int c = ice_colour(look, spot(col, row, SLIDE_ICE_W, SLIDE_ICE_H));
            if (c >= 0) {
                paint_put(surface, x + col, y + row, (uint32_t)c, 255);
            }
        }
    }
    paint_outline(surface, (SDL_Rect){ x, y, SLIDE_ICE_W, SLIDE_ICE_H }, 0x0d2a5eu, 190);
}

/* ---- Snowmen ----------------------------------------------------------------------------------------- */

/* The three balls (radius, up) and the head. */
#define BALL_R 7.0f
#define BALL_UP 6.5f
#define MID_R 5.2f
#define MID_UP 15.4f
#define HEAD_R 4.2f
#define HEAD_UP 23.2f

static int snowman_colour(int arg, Spot s)
{
    const int look = arg / SLIDE_HATS;
    const int hat = arg % SLIDE_HATS;
    const uint32_t scarf = k_scarves[look][0];
    const uint32_t scarf_lit = k_scarves[look][1];

    /* The hat, in front of the head. */
    if (hat == 1) {                                                         /* a top hat */
        if (part_in_rect(s.x, s.up, -3.3f, 26.4f, 3.3f, 33.0f)) {
            return (int)(s.up < 28.4f ? HAT_BAND : part_tone_rect(TOP_HAT, s.x, s.up, -3.3f, 26.4f, 3.3f, 33.0f));
        }
        if (part_in_rect(s.x, s.up, -5.6f, 25.2f, 5.6f, 26.4f)) {
            return (int)part_tone_rect(TOP_HAT, s.x, s.up, -5.6f, 25.2f, 5.6f, 26.4f);
        }
    } else if (hat == 2) {                                                  /* the red cap of the Baron's army: a peak out front, a gold badge */
        if (part_in_ellipse(s.x, s.up, 0.0f, 25.6f, 4.6f, 3.2f) && s.up > 25.0f) {
            return (int)(part_in_ellipse(s.x, s.up, 1.6f, 27.0f, 1.0f, 1.0f) ? GOLD : part_tone(CAP_RED, s.x, s.up, 0.0f, 25.6f, 4.6f, 3.2f));
        }
        if (part_in_rect(s.x, s.up, -1.0f, 24.4f, 6.2f, 25.4f)) {
            return (int)CAP_BAND;
        }
    }
    /* A face: coal eyes, a carrot pointing right, a grin of coals. */
    if (part_in_rect(s.x, s.up, 1.0f, 22.4f, 3.0f, 22.6f + 1.0f) ) {
        return (int)COAL;
    }
    if (part_in_rect(s.x, s.up, -2.4f, 24.0f, -1.2f, 24.9f) || part_in_rect(s.x, s.up, 0.4f, 24.0f, 1.6f, 24.9f)) {
        return (int)COAL;
    }
    if (part_near_stroke(s.x, s.up, 1.2f, 23.2f, 6.4f, 22.2f, 0.7f)) {
        return (int)(s.up > 22.7f ? CARROT : CARROT_SHADE);
    }
    /* The scarf round the neck and its tail blowing back. */
    if (part_in_rect(s.x, s.up, -4.8f, 17.8f, 4.8f, 19.8f)) {
        return (int)(s.up > 19.0f ? scarf_lit : scarf);
    }
    if (part_in_rect(s.x, s.up, -7.4f, 14.8f, -4.0f, 18.4f) && s.x + s.up * 0.35f < -1.0f) {
        return (int)scarf;
    }
    /* Twig arms. */
    if (part_near_stroke(s.x, s.up, 4.6f, 15.8f, 9.8f, 19.6f, 0.45f) || part_near_stroke(s.x, s.up, -4.6f, 15.8f, -9.6f, 18.6f, 0.45f)) {
        return (int)TWIG;
    }
    /* Coal buttons down the middle ball. */
    if (part_in_ellipse(s.x, s.up, 0.8f, 16.0f, 0.8f, 0.8f) || part_in_ellipse(s.x, s.up, 0.8f, 12.6f, 0.8f, 0.8f) ||
        part_in_ellipse(s.x, s.up, 0.8f, 9.4f, 0.8f, 0.8f)) {
        return (int)COAL;
    }
    /* A grin of coals. */
    if (s.up > 20.4f && s.up < 21.4f && fabsf(s.x - 0.6f) < 3.2f && fabsf(s.x - 0.6f) > 0.8f) {
        return (int)COAL;
    }
    if (part_in_ellipse(s.x, s.up, 0.0f, HEAD_UP, HEAD_R, HEAD_R)) {
        return (int)part_tone(SNOW, s.x, s.up, 0.0f, HEAD_UP, HEAD_R, HEAD_R);
    }
    if (part_in_ellipse(s.x, s.up, 0.0f, MID_UP, MID_R, MID_R)) {
        return (int)part_tone(SNOW, s.x, s.up, 0.0f, MID_UP, MID_R, MID_R);
    }
    if (part_in_ellipse(s.x, s.up, 0.0f, BALL_UP, BALL_R, BALL_R) && s.up > -0.5f) {
        return (int)part_tone(SNOW, s.x, s.up, 0.0f, BALL_UP, BALL_R, BALL_R);
    }
    return -1;
}

static void paint_snowman(SDL_Surface *surface, int x, int y, int arg)
{
    for (int row = 0; row < SLIDE_SNOWMAN_H; row++) {
        for (int col = 0; col < SLIDE_SNOWMAN_W; col++) {
            const int c = snowman_colour(arg, spot(col, row, SLIDE_SNOWMAN_W, SLIDE_SNOWMAN_H));
            if (c >= 0) {
                paint_put(surface, x + col, y + row, (uint32_t)c, 255);
            }
        }
    }
    paint_outline(surface, (SDL_Rect){ x, y, SLIDE_SNOWMAN_W, SLIDE_SNOWMAN_H }, OUTLINE, 170);
}

void slide_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < SLIDE_STONE_LOOKS; i++) {
        sprite_define(defs, SPRITE_SLIDE_STONE_0 + i, SLIDE_STONE_W, SLIDE_STONE_H, paint_stone, i);
    }
    for (int i = 0; i < SLIDE_ROCK_LOOKS * SLIDE_ROCK_SIZES; i++) {
        sprite_define(defs, SPRITE_SLIDE_ROCK_0 + i, SLIDE_ROCK_W, SLIDE_ROCK_H, paint_rock, i);
    }
    for (int i = 0; i < SLIDE_ICE_LOOKS; i++) {
        sprite_define(defs, SPRITE_SLIDE_ICE_0 + i, SLIDE_ICE_W, SLIDE_ICE_H, paint_ice, i);
    }
    for (int i = 0; i < SLIDE_SNOWMAN_LOOKS * SLIDE_HATS; i++) {
        sprite_define(defs, SPRITE_SLIDE_SNOWMAN_0 + i, SLIDE_SNOWMAN_W, SLIDE_SNOWMAN_H, paint_snowman, i);
    }
}

SpriteId sprite_slide_stone(int look)
{
    return SPRITE_SLIDE_STONE_0 + clampi(look, 0, SLIDE_STONE_LOOKS - 1);
}

SpriteId sprite_slide_rock(int look, float height)
{
    int size = 0;
    for (int i = 1; i < SLIDE_ROCK_SIZES; i++) {
        if (fabsf(height - sprite_slide_rock_height(i)) < fabsf(height - sprite_slide_rock_height(size))) {
            size = i;
        }
    }
    return SPRITE_SLIDE_ROCK_0 + size * SLIDE_ROCK_LOOKS + clampi(look, 0, SLIDE_ROCK_LOOKS - 1);
}

SpriteId sprite_slide_ice(int look)
{
    return SPRITE_SLIDE_ICE_0 + clampi(look, 0, SLIDE_ICE_LOOKS - 1);
}

SpriteId sprite_slide_snowman(int look, int hat)
{
    return SPRITE_SLIDE_SNOWMAN_0 + clampi(look, 0, SLIDE_SNOWMAN_LOOKS - 1) * SLIDE_HATS + clampi(hat, 0, SLIDE_HATS - 1);
}

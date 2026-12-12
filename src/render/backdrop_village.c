/*
 * backdrop_village.[ch] - The scenery behind Gingerbread Village (see backdrop_village.h).
 */
#include "render/backdrop_village.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "render/backdrop_parts.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define STRIP_W BACKDROP_STRIP_W

/* The golden hour: lavender overhead, peach at the horizon. The forest's night repainted in the village's sugar, with the same painters. */
static const uint32_t k_sky[] = { 0x5a4a9a, 0x7058a8, 0x8e66b2, 0xb074b6, 0xd484b2, 0xf098a4, 0xfaaf9c, 0xffc8a0, 0xffe0b4 };
#define SKY_COUNT ((int)(sizeof k_sky / sizeof k_sky[0]))

static const uint32_t k_depths[4] = { 0x1c0c06, 0x2c160a, 0x44240e, 0x5e3414 };

static const uint32_t k_sun[4] = { 0xf2902c, 0xffb44a, 0xffd678, 0xfff2c0 };

static const BackdropClouds k_clouds = { 0xfff6ea, 0xffd8d0, 0xd8a0b8, 225, 130, 5, 38, 56 };

/* Chocolate mountains capped with whipped cream, the far ones lost in the peach haze. */
static const BackdropRange k_far_range = { 52, 96, 44, 16, 30, 50, 0xa87a6a, 0x7c5460, 0xe8b0a8, 0xfff6ec, 0xe4c4cc, 0xfa11u, 40 };

static const BackdropRange k_near_range = { 21, 64, 24, 8, 14, 40, 0x8a5638, 0x5e3a2a, 0xd8988c, 0xfff0e0, 0xe0b4b0, 0x4ea2u, 170 };

#define HAZE_RGB          0xe6a898
#define HOUSES_HAZE_PERCENT 100         /* of 256: the houses are well into the haze... */
#define TREES_HAZE_PERCENT   26         /* ...the gumdrop trees barely */
#define SUN_HALO_RADIUS      54

#define OUTLINE   0x2c1608
#define ICING     0xfff4ec
#define ICING_SH  0xdcc0cc
#define WALL_LIT  0x9a6440
#define WALL      0x76492c
#define WALL_SH   0x5a3320
#define WINDOW    0xffd26a
#define CHIMNEY_HOT 0xff9a3a

/* ---- The sky and the sun -------------------------------------------------------------------------------- */

static SDL_Surface *paint_sky(int view_w, int *sun_x, int *sun_y)
{
    SDL_Surface *s = paint_surface(view_w, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    backdrop_paint_sky(s, k_sky, SKY_COUNT);
    backdrop_paint_depths(s, k_depths);
    *sun_x = view_w * 206 / MIN_SCREEN_W;           /* where the forest's moon is: upper right, at any width */
    *sun_y = 58;                                    /* ...but lower: the sun is going down */
    backdrop_paint_halo(s, *sun_x, *sun_y, SUN_HALO_RADIUS, 0xffc890);
    backdrop_paint_orb(s, *sun_x, *sun_y, k_sun, false);
    return s;
}

/* ---- Shapes ------------------------------------------------------------------------------------------------ */

/* Blends every painted pixel of `s` toward `haze` by `percent`/256: distance. */
static void haze_strip(SDL_Surface *s, uint32_t haze, int percent)
{
    for (int y = 0; y < s->h; y++) {
        for (int x = 0; x < s->w; x++) {
            uint32_t rgb;
            int alpha;
            if (paint_get(s, x, y, &rgb, &alpha) && alpha > 0) {
                paint_put(s, x, y, rgb_mix(rgb, haze, percent), alpha);
            }
        }
    }
}

/* A dome (a gumdrop): half an ellipse standing on `base_y`, lit from the upper right in four tones (hi, lit, base, shade), ringed in ink. */
static void paint_dome(SDL_Surface *s, int cx, int base_y, int rx, int ry, const uint32_t tone[4], uint32_t salt)
{
    for (int y = -ry; y <= 0; y++) {
        for (int x = -rx; x <= rx; x++) {
            const float nx = (float)x / (float)rx;
            const float ny = (float)y / (float)ry;
            const float e = nx * nx + ny * ny;
            if (e > 1.0f) {
                continue;
            }
            const float light = 0.55f * nx - 0.65f * ny;
            uint32_t rgb = tone[2];
            if (light > 0.55f) {
                rgb = tone[0];
            } else if (light > 0.12f) {
                rgb = tone[1];
            } else if (light < -0.4f) {
                rgb = tone[3];
            }
            if (e > 0.78f) {
                rgb = rgb_mix(rgb, OUTLINE, 150);
            }
            if (hash2(x, y, salt) % 41u == 0) {
                rgb = 0xffffff;                                     /* a grain of sugar */
            }
            backdrop_put_wrapped(s, cx + x, base_y + y, rgb, 255);
        }
    }
}

/* ---- The houses ----------------------------------------------------------------------------------------------- */

/* One gingerbread house with its feet at (x, base_y): a wall, a steep roof under a thick coat of icing, a lit window or two, a door and a chimney. */
static void paint_house(SDL_Surface *s, int x, int base_y, int w, int wall_h, int roof_h, uint32_t salt, int *chimney_x, int *chimney_y)
{
    for (int py = 0; py < wall_h; py++) {
        for (int px = 0; px < w; px++) {
            uint32_t rgb = px > w * 2 / 3 ? WALL_LIT : (px < w / 4 ? WALL_SH : WALL);
            if (py % 5 == 4) {
                rgb = WALL_SH;                                      /* the courses of cookie bricks */
            }
            backdrop_put_wrapped(s, x + px, base_y - py, (px == 0 || px == w - 1) ? OUTLINE : rgb, 255);
        }
    }
    for (int px = 0; px < w; px++) {
        backdrop_put_wrapped(s, x + px, base_y - wall_h, OUTLINE, 255);
    }
    const int half = w / 2 + 3;                                     /* the roof overhangs the wall */
    const int mid = x + w / 2;
    for (int r = 0; r < roof_h; r++) {
        const int span = half * (roof_h - r) / roof_h;
        for (int dx = -span; dx <= span; dx++) {
            uint32_t rgb = dx > 0 ? ICING : ICING_SH;
            if (r == 1 && ((dx + 99) / 3) % 2 == 0) {
                rgb = ICING_SH;                                     /* the scalloped eaves */
            }
            const bool edge = dx == -span || dx == span || r == 0;
            backdrop_put_wrapped(s, mid + dx, base_y - wall_h - 1 - r, edge ? OUTLINE : rgb, 255);
        }
    }
    const int door_x = x + w / 2 - 2;
    for (int py = 0; py < 8 && py < wall_h - 1; py++) {
        for (int px = 0; px < 4; px++) {
            backdrop_put_wrapped(s, door_x + px, base_y - py, py == 7 ? OUTLINE : 0x4a2a1c, 255);
        }
    }
    const int windows = w > 32 ? 2 : 1;
    for (int i = 0; i < windows; i++) {
        const int wx = windows == 1 ? x + w / 2 - 2 : x + 4 + i * (w - 12);
        const int wy = base_y - wall_h + 4 + (int)(hash2(i, (int)salt, 0x11u) % 3u);
        if (windows == 1 && wall_h > 12) {
            continue;                                               /* the door has the middle of a small house */
        }
        for (int py = 0; py < 5; py++) {
            for (int px = 0; px < 5; px++) {
                backdrop_put_wrapped(s, wx + px, wy + py, (px == 2 || py == 2) ? ICING : WINDOW, 255);
            }
        }
    }
    const int cx = x + w / 4;                                       /* the chimney, through the roof on the left, its top glowing */
    const int ctop = base_y - wall_h - roof_h * 2 / 3 - 6;
    for (int py = 0; py < 8; py++) {
        for (int px = 0; px < 4; px++) {
            backdrop_put_wrapped(s, cx + px, ctop + py, (px == 0 || px == 3) ? OUTLINE : WALL_LIT, 255);
        }
    }
    for (int px = 0; px < 4; px++) {
        backdrop_put_wrapped(s, cx + px, ctop, CHIMNEY_HOT, 255);
    }
    *chimney_x = cx + 2;
    *chimney_y = ctop;
}

static SDL_Surface *paint_houses(VillageBackdrop *bd)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    uint32_t state = 0x70d5e5a1u;
    int x = 24;
    bd->chimney_count = 0;
    for (;;) {
        state = rng_hash(state + 0x9e3779b9u);
        const int w = 26 + (int)((state >> 8) % 17u);
        if (x + w + 24 >= STRIP_W) {
            break;
        }
        const int wall_h = 14 + (int)((state >> 14) % 9u);
        const int roof_h = 12 + (int)((state >> 20) % 7u);
        int cx;
        int cy;
        paint_house(s, x, BACKDROP_HORIZON_Y - 1, w, wall_h, roof_h, state, &cx, &cy);
        if (bd->chimney_count < VILLAGE_CHIMNEYS) {
            bd->chimney_x[bd->chimney_count] = cx;
            bd->chimney_y[bd->chimney_count] = cy;
            bd->chimney_count++;
        }
        x += w + 8 + (int)((state >> 26) % 24u);
    }
    haze_strip(s, HAZE_RGB, HOUSES_HAZE_PERCENT);
    return s;
}

/* ---- Gumdrop trees and rock candy ----------------------------------------------------------------------------------- */

static const uint32_t k_gumdrops[4][4] = {      /* hi, lit, base, shade */
    { 0xffc0c8, 0xff6a80, 0xd82a4a, 0x8a1634 },
    { 0xd8ffd0, 0x7ee088, 0x2eaa58, 0x146a34 },
    { 0xfff0b0, 0xffd04a, 0xe89a1c, 0x9a5a0c },
    { 0xffd8f0, 0xf08ad0, 0xc4469a, 0x782a64 }
};

/* A tree: a candy-cane trunk (a stripe turning round it) under one to three gumdrops stacked, the biggest at the foot. */
static void paint_gumdrop_tree(SDL_Surface *s, int x, int base_y, uint32_t salt)
{
    const int height = 16 + (int)(salt % 15u);
    for (int py = 0; py < height; py++) {
        for (int px = -1; px <= 1; px++) {
            const uint32_t rgb = ((py + px + 8) / 3) % 2 == 0 ? 0xe0324a : ICING;
            backdrop_put_wrapped(s, x + px, base_y - py, px == -1 ? rgb_mix(rgb, OUTLINE, 110) : rgb, 255);
        }
    }
    const int drops = 1 + (int)((salt >> 6) % 3u);
    int rx = 8 + (int)((salt >> 9) % 5u);
    int y = base_y - height + 3;
    for (int i = 0; i < drops; i++) {
        paint_dome(s, x, y, rx, rx * 4 / 5, k_gumdrops[(salt >> (12 + i)) % 4u], salt + (uint32_t)i * 17u);
        y -= rx * 3 / 5;
        rx = rx * 3 / 4;
    }
}

/* A spire of rock candy: a hexagonal crystal, cyan and white, lit on the right, ringed in a deep blue. */
static void paint_crystal(SDL_Surface *s, int x, int base_y, int w, int h)
{
    for (int py = 0; py < h; py++) {
        const int span = py > h - 5 ? w / 2 - (py - (h - 5)) * w / 10 : w / 2;     /* the point */
        for (int dx = -span; dx <= span; dx++) {
            uint32_t rgb = dx > span / 3 ? 0xe8fdff : (dx < -span / 3 ? 0x5aaed0 : 0xa6e6f2);
            if (hash2(dx, py, 0xc4b5u) % 9u == 0) {
                rgb = 0xffffff;
            }
            const bool edge = dx == -span || dx == span || py == h - 1;
            backdrop_put_wrapped(s, x + dx, base_y - py, edge ? 0x2a5a78 : rgb, 255);
        }
    }
}

static SDL_Surface *paint_near_trees(void)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    uint32_t state = 0x61a17d0eu;
    int x = 40;
    for (;;) {
        state = rng_hash(state + 0x9e3779b9u);
        if (x + 60 >= STRIP_W) {
            break;
        }
        if (state % 5u == 0) {
            paint_crystal(s, x, BACKDROP_HORIZON_Y + 2, 7 + (int)((state >> 8) % 4u), 18 + (int)((state >> 12) % 16u));
            x += 20 + (int)((state >> 20) % 24u);
        } else {
            paint_gumdrop_tree(s, x, BACKDROP_HORIZON_Y + 2, state >> 4);
            x += 46 + (int)((state >> 20) % 70u);
        }
    }
    haze_strip(s, HAZE_RGB, TREES_HAZE_PERCENT);
    return s;
}

/* ---- The foundry, on the horizon at the end ---------------------------------------------------------------------------- */

#define STACKS 3

static const int k_stack_x[STACKS] = { 36, 92, 142 };
static const int k_stack_h[STACKS] = { 96, 112, 84 };

static SDL_Surface *paint_foundry(void)
{
    SDL_Surface *s = paint_surface(VILLAGE_FOUNDRY_W, VILLAGE_FOUNDRY_H);
    if (s == NULL) {
        return NULL;
    }
    const int ground = VILLAGE_FOUNDRY_H - 1;
    for (int py = 0; py < 58; py++) {                                       /* the hall */
        for (int px = 8; px < VILLAGE_FOUNDRY_W - 6; px++) {
            uint32_t rgb = px > VILLAGE_FOUNDRY_W - 40 ? 0x4a3244 : 0x2c1c2a;
            if (py % 9 == 8) {
                rgb = 0x1a1018;
            }
            paint_put(s, px, ground - py, (px == 8 || px == VILLAGE_FOUNDRY_W - 7 || py == 57) ? 0x120a14 : rgb, 255);
        }
    }
    for (int i = 0; i < 9; i++) {                                           /* its vents glow */
        for (int py = 0; py < 3; py++) {
            for (int px = 0; px < 6; px++) {
                paint_put(s, 20 + i * 17 + px, ground - 24 - py, (i % 3 == 1) ? 0xffc15a : 0xff7a24, 255);
            }
        }
    }
    for (int i = 0; i < STACKS; i++) {                                      /* three stacks, their rims red-hot */
        for (int py = 0; py < k_stack_h[i]; py++) {
            for (int px = 0; px < 12; px++) {
                const uint32_t rgb = px > 8 ? 0x4a3244 : (px < 3 ? 0x1e1220 : 0x2c1c2a);
                paint_put(s, k_stack_x[i] + px, ground - py, (px == 0 || px == 11) ? 0x120a14 : rgb, 255);
            }
        }
        for (int px = 0; px < 14; px++) {
            paint_put(s, k_stack_x[i] - 1 + px, ground - k_stack_h[i], px % 3 == 1 ? 0xffc15a : 0xff7a24, 255);
        }
    }
    for (int i = 0; i < 40; i++) {                                          /* the Baron's cannon, a long barrel pointing up and away over the hall */
        for (int py = 0; py < 8; py++) {
            paint_put(s, 10 + i, ground - 58 - 4 - i / 4 + py / 2 - py % 2, py == 0 || py == 7 ? 0x120a14 : 0x3a2838, 255);
        }
    }
    return s;
}

/* ---- Creation ------------------------------------------------------------------------------------------------------------ */

enum {
    LAYER_CLOUDS,
    LAYER_FAR_MOUNTAINS,
    LAYER_FAR_MIST,
    LAYER_NEAR_MOUNTAINS,
    LAYER_HOUSES,
    LAYER_LOW_MIST,
    LAYER_TREES
};

_Static_assert(LAYER_TREES + 1 == VILLAGE_BACKDROP_LAYERS, "layer list mismatch");

bool backdrop_village_create(VillageBackdrop *bd, SDL_Renderer *renderer, int view_w)
{
    memset(bd, 0, sizeof *bd);
    if (view_w < MIN_SCREEN_W) {
        return false;
    }
    bd->view_w = view_w;
    SDL_Surface *sky = paint_sky(view_w, &bd->sun_x, &bd->sun_y);
    bd->sky = paint_texture(renderer, sky);
    bd->foundry = paint_texture(renderer, paint_foundry());
    const bool ok = bd->sky != NULL && bd->foundry != NULL &&
        backdrop_layer_make(&bd->layers[LAYER_CLOUDS], renderer, backdrop_build_clouds(&k_clouds, 0xc1ceu), 4, 2.2f) &&
        backdrop_layer_make(&bd->layers[LAYER_FAR_MOUNTAINS], renderer, backdrop_build_mountains(&k_far_range, BACKDROP_FAR_STRIP_W), 9, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_FAR_MIST], renderer, backdrop_build_mist(BACKDROP_HORIZON_Y - 18, 22, 0xffd8c0, 150, 0.4f), 14, 3.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_NEAR_MOUNTAINS], renderer, backdrop_build_mountains(&k_near_range, BACKDROP_NEAR_STRIP_W), 20, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_HOUSES], renderer, paint_houses(bd), VILLAGE_HOUSES_LAYER_PERCENT, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_LOW_MIST], renderer, backdrop_build_mist(BACKDROP_HORIZON_Y - 6, 13, 0xffe6d4, 130, 2.0f), 44, -2.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_TREES], renderer, paint_near_trees(), 58, 0.0f);
    if (!ok) {
        backdrop_village_destroy(bd);
    }
    return ok;
}

void backdrop_village_destroy(VillageBackdrop *bd)
{
    if (bd->sky != NULL) {
        SDL_DestroyTexture(bd->sky);
    }
    if (bd->foundry != NULL) {
        SDL_DestroyTexture(bd->foundry);
    }
    for (int i = 0; i < VILLAGE_BACKDROP_LAYERS; i++) {
        if (bd->layers[i].texture != NULL) {
            SDL_DestroyTexture(bd->layers[i].texture);
        }
    }
    memset(bd, 0, sizeof *bd);
}

/* ---- Drawing -------------------------------------------------------------------------------------------------------------- */

#define DUSK_STEPS 6                        /* the day goes down in this many steps, not a smooth wash */

/* The colour a texture is multiplied by at `dusk` (0..100): white to a smoky caramel, in DUSK_STEPS steps. */
static void dusk_tint(SDL_Texture *texture, int dusk)
{
    const int step = clampi(dusk, 0, 100) * DUSK_STEPS / 100;
    SDL_SetTextureColorMod(texture, (Uint8)(255 - step * 15), (Uint8)(255 - step * 26), (Uint8)(255 - step * 20));
}

/* A puff of sugar smoke: a ring of dithered squares that thins as it swells. */
static void draw_puff(SDL_Renderer *renderer, int cx, int cy, int radius, int density_16, uint32_t rgb)
{
    for (int y = -radius; y <= radius; y++) {
        for (int x = -radius; x <= radius; x++) {
            if (x * x + y * y <= radius * radius && bayer4(cx + x, cy + y) < density_16) {
                fill_square(renderer, rgb, cx + x, cy + y, 1);
            }
        }
    }
}

static void draw_chimneys(SDL_Renderer *renderer, const VillageBackdrop *bd, const Lighting *lighting, int camera_px, float time, int dusk)
{
    const ParallaxLayer *houses = &bd->layers[LAYER_HOUSES];
    const int shift = (camera_px * houses->speed_percent / 100) % houses->width;
    for (int i = 0; i < bd->chimney_count; i++) {
        const int at = ((bd->chimney_x[i] - shift) % houses->width + houses->width) % houses->width;
        for (int x = at - houses->width; x < bd->view_w + 8; x += houses->width) {
            if (x < -8) {
                continue;
            }
            const int top = bd->chimney_y[i];
            lighting_glow(renderer, lighting, GLOW_WARM, x, top, (int)(70.0f + 18.0f * sinf(time * 3.0f + (float)i * 1.7f)));
            for (int k = 0; k < 3; k++) {
                const float t = fmodf(time * 0.32f + (float)i * 0.37f + (float)k / 3.0f, 1.0f);
                const int px = x + (int)(t * 9.0f + 2.0f * sinf(t * 6.0f + (float)i));
                const int py = top - 2 - (int)(t * 24.0f);
                draw_puff(renderer, px, py, 1 + (int)(t * 3.0f), (int)((1.0f - t) * 9.0f) + 1, dusk > 60 ? 0xd8b8b0 : 0xfff0e0);
            }
        }
    }
}

void backdrop_village_draw(SDL_Renderer *renderer, const VillageBackdrop *bd, const Lighting *lighting, int camera_px, float time,
                           int dusk, int foundry_dx)
{
    const SDL_Rect screen = { 0, 0, bd->view_w, SCREEN_H };
    dusk_tint(bd->sky, dusk);
    SDL_RenderCopy(renderer, bd->sky, NULL, &screen);
    lighting_glow(renderer, lighting, GLOW_MOON, bd->sun_x, bd->sun_y, (int)((120.0f + 14.0f * sinf(time * 0.6f)) * (float)(100 - dusk / 2) / 100.0f));
    for (int i = 0; i < VILLAGE_BACKDROP_LAYERS; i++) {
        dusk_tint(bd->layers[i].texture, dusk);
        backdrop_layer_draw(renderer, &bd->layers[i], camera_px, time, bd->view_w);
        if (i == LAYER_HOUSES) {
            draw_chimneys(renderer, bd, lighting, camera_px, time, dusk);
        }
    }
    if (foundry_dx < VILLAGE_FOUNDRY_W) {
        const SDL_Rect dst = { bd->view_w - VILLAGE_FOUNDRY_W + foundry_dx, BACKDROP_HORIZON_Y - VILLAGE_FOUNDRY_H + 6, VILLAGE_FOUNDRY_W,
                               VILLAGE_FOUNDRY_H };
        SDL_RenderCopy(renderer, bd->foundry, NULL, &dst);
        for (int i = 0; i < STACKS; i++) {                          /* the stacks' glow and their smoke, a heavy brown that climbs and thins */
            const int top_x = dst.x + k_stack_x[i] + 6;
            const int top_y = dst.y + VILLAGE_FOUNDRY_H - 1 - k_stack_h[i];
            lighting_glow(renderer, lighting, GLOW_EMBER, top_x, top_y, (int)(150.0f + 40.0f * sinf(time * 2.2f + (float)i)));
            for (int k = 0; k < 4; k++) {
                const float t = fmodf(time * 0.22f + (float)i * 0.31f + (float)k / 4.0f, 1.0f);
                draw_puff(renderer, top_x + (int)(t * 16.0f), top_y - 4 - (int)(t * 40.0f), 3 + (int)(t * 6.0f), (int)((1.0f - t) * 12.0f) + 1, 0x3a2430);
            }
        }
    }
}

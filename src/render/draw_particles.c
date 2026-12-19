/*
 * draw_particles.[ch] - Fx particles: snow dust, vapour, sparkles, flecks and
 *   smoke.
 */
#include "render/draw_particles.h"

#include "render/draw_util.h"
#include "render/paint.h"

#define SHARD_FADE_FROM 0.7f        /* a shard is whole until this share of its life, then thins away */

/* The ice of the icicles' own painter (draw_icicles.c): rim, light, middle and the deep blue of the shadow side. */
#define SHARD_RIM  0xf4fbff
#define SHARD_HI   0xcfe6fb
#define SHARD_MID  0x8fb6e8
#define SHARD_DEEP 0x5b82c4
#define SHARD_INK  0x1b2b5a         /* the icicle's own outline: it keeps a splinter readable against the pale sky and snow */

#define CONTRAIL_ALPHA 150          /* the plane's smoke at its densest, of 255: faint but there */

/* The colours a sparkle can take (indexed by Tint). */
static const uint32_t k_tint_rgb[TINT_COUNT] = {
    [TINT_SNOW] = 0xf2f8ff, [TINT_GOLD] = 0xffd84a, [TINT_RED] = 0xff5a4a,
    [TINT_GREEN] = 0x5fe07c, [TINT_ICE] = 0xa6d2ff,
    /* the colours of the present boxes themselves: their glow and smoke */
    [TINT_BOX_0] = 0xe0352b, [TINT_BOX_1] = 0x2f9a4a, [TINT_BOX_2] = 0x4a7de0,
    [TINT_FLAME] = 0xff9a2e, [TINT_EMBER] = 0xff5a1e,
    [TINT_DIRT] = 0x7a5a40, [TINT_PLUM] = 0xb078c0,
    [TINT_WATER] = 0x9ad8ff, [TINT_FUR] = 0xb07c50, [TINT_FEATHER] = 0xe6edf8,
    [TINT_SOOT] = 0x3a3548, [TINT_MAGIC_GREEN] = 0x6dffa0, [TINT_MAGIC_PINK] = 0xff6ad5, [TINT_MAGIC_VIOLET] = 0xb98aff,
    [TINT_SYRUP] = 0xe39a2e, [TINT_CREAM] = 0xfff0d2, [TINT_MINT] = 0x7fe8b8, [TINT_CANDY] = 0xff4466, [TINT_COCOA] = 0x8a5632,
};

/* A puff that swells through the sizes `first` to `max_sizes - 1` of the dust balls as it ages, thinning to nothing. */
static void draw_puff_from(SDL_Renderer *renderer, const SpriteSheet *sheet,
                           const Particle *p, int origin_x, int origin_y, int first, int max_sizes,
                           int max_alpha)
{
    const float t = particle_progress(p);
    const int size = first + (int)(t * (float)(max_sizes - first));
    const SpriteId id = SPRITE_PUFF_0 + (size >= max_sizes ? max_sizes - 1
                                                           : size);
    const SDL_Rect *src = &sheet->rects[id];
    const SDL_Rect dst = { origin_x + to_pixel(p->pos.x) - src->w / 2,
                           origin_y + to_pixel(p->pos.y) - src->h / 2, src->w, src->h };
    const int alpha = fade_alpha(t, max_alpha);

    if (alpha > 0) {
        SDL_SetTextureAlphaMod(sheet->atlas, (Uint8)alpha);
        SDL_RenderCopy(renderer, sheet->atlas, src, &dst);
    }
}

static void draw_puff(SDL_Renderer *renderer, const SpriteSheet *sheet,
                      const Particle *p, int origin_x, int origin_y, int max_sizes,
                      int max_alpha)
{
    draw_puff_from(renderer, sheet, p, origin_x, origin_y, 0, max_sizes, max_alpha);
}

/* The four turns of a splinter as it tumbles: each is four dots (dx, dy), the first on the shadow side, the last the lit tip. */
static const int k_shard_turn[4][4][2] = {
    { { -1, 0 }, { 0, 0 }, { 1, 0 }, { 1, 1 } },
    { { -1, 1 }, { 0, 0 }, { 1, -1 }, { 0, 1 } },
    { { 0, -1 }, { 0, 0 }, { 0, 1 }, { -1, 1 } },
    { { -1, -1 }, { 0, 0 }, { 1, 1 }, { 0, -1 } },
};

/* A piece of ice from a shattered icicle: a splinter in the icicle's own four blues, outlined in its ink on the shadow side (down and left: the light is from the upper right), that turns over as it falls;
 * every other one is a chunk (each dot two pixels across). */
static void draw_shard(SDL_Renderer *renderer, int x, int y, int seed, float age, float t)
{
    static const uint32_t k_ice[4] = { SHARD_DEEP, SHARD_MID, SHARD_HI, SHARD_RIM };
    const int turn = ((int)(age * 14.0f) + seed) % 4;
    const int size = seed % 2 == 0 ? 2 : 1;
    const int alpha = t < SHARD_FADE_FROM ? 255 : fade_alpha((t - SHARD_FADE_FROM) / (1.0f - SHARD_FADE_FROM), 255);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int layer = 0; layer < 2; layer++) {                                    /* the outline first, one pixel down and left, then the ice over it */
        for (int dot = 0; dot < 4; dot++) {
            const uint32_t rgb = layer == 0 ? SHARD_INK : k_ice[dot];
            const SDL_Rect rect = { x + k_shard_turn[turn][dot][0] * size - (layer == 0 ? 1 : 0), y + k_shard_turn[turn][dot][1] * size + (layer == 0 ? 1 : 0), size, size };
            SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb), (Uint8)rgb_g(rgb), (Uint8)rgb_b(rgb), (Uint8)alpha);
            SDL_RenderFillRect(renderer, &rect);
        }
    }
}

void draw_particles(SDL_Renderer *renderer, const SpriteSheet *sheet,
                    const Fx *fx, int origin_x)
{
    draw_particles_over(renderer, sheet, fx, origin_x, 0);
}

void draw_particles_over(SDL_Renderer *renderer, const SpriteSheet *sheet,
                         const Fx *fx, int origin_x, int origin_y)
{
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        const Particle *p = &fx->particles[i];
        if (!p->active) {
            continue;
        }
        const float t = particle_progress(p);
        const int x = origin_x + to_pixel(p->pos.x);
        const int y = origin_y + to_pixel(p->pos.y);

        switch (p->kind) {
        case PARTICLE_PUFF:
            draw_puff(renderer, sheet, p, origin_x, origin_y, 3, 215);
            break;
        case PARTICLE_BREATH:
            draw_puff(renderer, sheet, p, origin_x, origin_y, 3, 120);
            break;
        case PARTICLE_SMOKE: {
            /* The white puff, tinted to the box it came off. */
            const uint32_t rgb = k_tint_rgb[p->tint];
            SDL_SetTextureColorMod(sheet->atlas, (Uint8)rgb_r(rgb),
                                   (Uint8)rgb_g(rgb), (Uint8)rgb_b(rgb));
            draw_puff(renderer, sheet, p, origin_x, origin_y, 3, 120);
            SDL_SetTextureColorMod(sheet->atlas, 255, 255, 255);
            break;
        }
        case PARTICLE_CONTRAIL:
            draw_puff_from(renderer, sheet, p, origin_x, origin_y, 2, PUFF_SIZES, CONTRAIL_ALPHA);   /* from 7 px to 9 px across, thinning as it goes */
            break;
        case PARTICLE_FLECK: {
            const int alpha = fade_alpha(t, 240);
            const uint32_t rgb = k_tint_rgb[p->tint];
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb),
                                   (Uint8)rgb_g(rgb), (Uint8)rgb_b(rgb),
                                   (Uint8)alpha);
            put_dot(renderer, x, y, t < 0.35f ? 2 : 1);
            break;
        }
        case PARTICLE_SHARD:
            draw_shard(renderer, x, y, i, p->age, t);
            break;
        case PARTICLE_EMBER: {
            /* A speck of fire cooling: white-yellow, orange, red, then it is gone. Added to what is behind it. */
            static const uint32_t k_cooling[4] = { 0xffe9a0, 0xffa83a, 0xe0501c, 0x7a2412 };
            const uint32_t rgb = k_cooling[t < 0.2f ? 0 : t < 0.5f ? 1 : t < 0.8f ? 2 : 3];
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
            SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb), (Uint8)rgb_g(rgb), (Uint8)rgb_b(rgb),
                                   (Uint8)fade_alpha(t, 255));
            put_dot(renderer, x, y, t < 0.5f ? 2 : 1);
            break;
        }
        case PARTICLE_SPARKLE: {
            /* A twinkle: dot, cross, dot, ... it never sits still. */
            const int phase = ((int)(p->age * 16.0f) + i) % 3;
            const uint32_t rgb = k_tint_rgb[p->tint];
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
            SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb),
                                   (Uint8)rgb_g(rgb), (Uint8)rgb_b(rgb),
                                   (Uint8)fade_alpha(t, 255));
            put_dot(renderer, x, y, 1);
            if (phase == 1) {
                put_dot(renderer, x - 1, y, 1);
                put_dot(renderer, x + 1, y, 1);
                put_dot(renderer, x, y - 1, 1);
                put_dot(renderer, x, y + 1, 1);
            }
            break;
        }
        }
    }
    SDL_SetTextureAlphaMod(sheet->atlas, 255);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

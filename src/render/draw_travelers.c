/*
 * draw_travelers.[ch] - The frozen travelers of Blizzard Pass (see draw_travelers.h).
 */
#include "render/draw_travelers.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/lighting.h"

#define NONE       0u
#define OUTLINE    0x0e1430
#define SKIN       0xe6b08e
#define SKIN_SHADE 0xb47e66
#define FUR        0xe8e6f0
#define FUR_SHADE  0xa8aac8
#define PACK       0x7a5a3c
#define PACK_DARK  0x4a3424
#define BOOT       0x2a2438
#define LANTERN    0x30344c
#define FLAME      0xffb347
#define FLAME_HOT  0xffe9a8
#define ICE_EDGE   0x2c4a96
#define ICE_FILL   0x9fc8f0
#define ICE_DITHER 0xb8d8f8
#define ICE_BEVEL  0xf2faff
#define ICE_CRACK  0x1c2f6e
#define ICE_GLINT  0xffffff

static const uint32_t k_cloak[VILLAGER_VARIANTS][2] = {     /* body, shade */
    { 0xc83a48, 0x862438 }, { 0x2f9aa6, 0x1c6678 }, { 0xe0a040, 0xa06c24 }, { 0x7a62d0, 0x4c3c98 } };

static bool in_ellipse(int x, int up, int cx, int cy, int rx, int ry)
{
    const float dx = (float)(x - cx) / (float)rx;
    const float dy = (float)(up - cy) / (float)ry;
    return dx * dx + dy * dy <= 1.0f;
}

/* The traveler: bundled, hooded, a pack on the back (the left: they walk into the wind), the right hand up with a lantern. 0 = nothing. */
static uint32_t figure_at(int x, int up, bool free, int variant)
{
    const uint32_t *cloak = k_cloak[variant];
    if (x >= 3 && x <= 8 && up >= 20 && up <= 25) {                                   /* the lantern: a little cage with a flame */
        const bool frame = x == 3 || x == 8 || up == 20 || up == 25;
        if (x == 5 && up == 26) {
            return LANTERN;
        }
        if (frame) {
            return LANTERN;
        }
        return (x == 5 || x == 6) && up >= 22 && up <= 23 ? (up == 22 ? FLAME_HOT : FLAME) : (free ? FLAME : 0xd9a050);
    }
    if (x >= 3 && x <= 5 && up >= 14 && up <= 19) {                                    /* the raised arm */
        return x == 5 ? cloak[1] : cloak[0];
    }
    if (x == 4 && up == 20) {
        return SKIN;                                                                   /* the hand */
    }
    if (x >= -9 && x <= -4 && up >= 6 && up <= 17) {                                   /* the pack */
        return x < -7 ? PACK_DARK : (up > 15 ? 0x8a6a4a : PACK);
    }
    if (in_ellipse(x, up, 0, 17, 4, 4)) {                                              /* the hood, with the fur trim round the face */
        if (x >= 1 && x <= 3 && up >= 15 && up <= 18) {
            return x == 3 ? SKIN_SHADE : SKIN;
        }
        if (x == 2 && up == 17) {
            return OUTLINE;                                                            /* an eye */
        }
        return in_ellipse(x, up, 1, 17, 2, 3) ? FUR : (x > 0 ? cloak[0] : cloak[1]);
    }
    if (x >= -4 && x <= 4 && up >= 5 && up <= 13) {                                    /* the cloak, wider at the hem */
        const int half = 3 + (13 - up) / 4;
        if (x >= -half && x <= half) {
            if (up == 12 || up == 5) {
                return FUR_SHADE;                                                      /* a scarf wound at the neck, a ragged hem */
            }
            return x >= half - 1 ? cloak[0] : (x <= -half + 1 ? cloak[1] : cloak[0]);
        }
    }
    if (up >= 0 && up <= 4 && ((x >= -3 && x <= -1) || (x >= 1 && x <= 3))) {         /* the boots, in snow to the ankle */
        return up < 2 ? FUR_SHADE : BOOT;
    }
    return NONE;
}

/* The block: a jagged, tall crystal, narrower at the top. 1 edge, 2 inside, 0 out. */
static int block_at(int x, int up)
{
    const int half = up > 26 ? 7 - (up - 26) / 2 : 9;
    const int jag = (up * 5 / 3) % 3 == 0 ? 1 : 0;                                      /* the left edge is rough */
    const int left = -half + jag;
    if (up < 0 || up > 31 || x < left - 1 || x > half + 1) {
        return 0;
    }
    return (x <= left || x >= half || up == 0 || up == 31) ? 1 : 2;
}

static uint32_t crack_at(int x, int up, float crack)
{
    if (crack <= 0.0f || up > (int)(30.0f * crack) + 1) {
        return NONE;
    }
    const int zig = (up * 3) % 8;
    const int a = (zig < 4 ? zig : 8 - zig) - 2;
    const int b = 2 - (zig < 4 ? zig : 8 - zig);
    return x == a || (crack > 0.45f && x == b) ? ICE_CRACK : NONE;
}

static uint32_t mix(uint32_t a, uint32_t b, float t)
{
    const float ar = (float)((a >> 16) & 0xff), ag = (float)((a >> 8) & 0xff), ab = (float)(a & 0xff);
    const float br = (float)((b >> 16) & 0xff), bg = (float)((b >> 8) & 0xff), bb = (float)(b & 0xff);
    return ((uint32_t)(ar + (br - ar) * t) << 16) | ((uint32_t)(ag + (bg - ag) * t) << 8) | (uint32_t)(ab + (bb - ab) * t);
}

void draw_traveler_at(SDL_Renderer *renderer, const SpriteSheet *sheet, const Villager *traveler, int sx, int sy, float time)
{
    const VillagerPose pose = villager_pose(traveler);
    const bool free = pose.state == VILLAGER_FREE;
    const int hop = (int)floorf(pose.hop + 0.5f);
    const int shake = pose.state == VILLAGER_CRACKING ? ((int)floorf(time * 50.0f) % 3) - 1 : 0;
    for (int dy = -TRAVELER_REACH_UP; dy <= 0; dy++) {
        for (int dx = -TRAVELER_REACH_X; dx <= TRAVELER_REACH_X; dx++) {
            const int up = -dy - hop * (free ? 1 : 0);
            uint32_t colour = NONE;
            if (free) {
                colour = figure_at(dx, up, true, pose.variant);
                if (colour == NONE && (figure_at(dx - 1, up, true, pose.variant) != NONE || figure_at(dx + 1, up, true, pose.variant) != NONE ||
                                       figure_at(dx, up - 1, true, pose.variant) != NONE || figure_at(dx, up + 1, true, pose.variant) != NONE)) {
                    colour = OUTLINE;
                }
            } else {
                const int in_block = block_at(dx + shake, up);
                const uint32_t figure = figure_at(dx + shake, up, false, pose.variant);
                if (in_block == 1) {
                    colour = ICE_EDGE;
                } else if (in_block == 2) {
                    colour = figure != NONE ? mix(figure, 0xcfe4fa, 0.55f) : (((dx + up) & 1) ? ICE_FILL : ICE_DITHER);
                    if (dx + shake >= 8 || up >= 30) {
                        colour = ICE_BEVEL;                                           /* the bevel, lit at the upper right */
                    }
                    if (crack_at(dx + shake, up, pose.crack) != NONE) {
                        colour = ICE_CRACK;
                    }
                    if ((dx + shake == 6 && up >= 22 && up <= 26) || (dx + shake == 5 && up == 27)) {
                        colour = ICE_GLINT;
                    }
                    if (figure == FLAME || figure == FLAME_HOT || (figure != NONE && in_block == 2 && figure == 0xd9a050)) {
                        colour = mix(0xffd68a, 0xcfe4fa, 0.2f);                       /* the lantern still glows through the ice */
                    }
                }
            }
            if (colour != NONE) {
                fill_square(renderer, colour, sx + dx, sy + dy, 1);
            }
        }
    }
    const float flicker = 0.5f + 0.5f * sinf(time * 9.0f + (float)sx);
    lighting_glow(renderer, &sheet->lighting, GLOW_WARM, sx + 5, sy - 22 - (free ? hop : 0), (free ? 130 : 50) + (int)(30.0f * flicker));
}

void draw_travelers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *traveler = &game->villagers.items[i];
        const int sx = origin_x + to_pixel(traveler->feet.x);
        if (traveler->active && sx > -TRAVELER_REACH_X - 2 && sx < view_w + TRAVELER_REACH_X + 2) {
            draw_traveler_at(renderer, sheet, traveler, sx, to_pixel(traveler->feet.y), time);
        }
    }
}

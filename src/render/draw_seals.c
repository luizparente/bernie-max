/*
 * draw_seals.[ch] - Arctic Falls' trapped seal pups (see draw_seals.h).
 */
#include "render/draw_seals.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"

#define NONE 0u

#define POCKET_FILL    0x9ee4f0
#define POCKET_DITHER  0x86d6e6
#define POCKET_EDGE    0x7fd0e0
#define POCKET_OUTLINE 0x1f6f88
#define POCKET_GLINT   0xffffff
#define POCKET_CRACK   0x3d8fa8
#define INK            0x24384a
#define NOSE           0x141c26
#define EYE            0x0e121c
#define EYE_GLINT      0xffffff
#define FLIPPER        0x56687c
#define CHEEK          0xf2a0b0

/* A pup's fur: lit, base, shade, belly (white, silver, cream, blue-grey). */
static const uint32_t k_fur[VILLAGER_VARIANTS][4] = {
    { 0xffffff, 0xeef3f6, 0xb4c2d0, 0xffffff },
    { 0xe6ecf0, 0xc9d1d9, 0x8e9db0, 0xeef2f5 },
    { 0xfff6e4, 0xeedfc4, 0xbfa88a, 0xfff9ee },
    { 0xd4e2ee, 0xaebfd0, 0x7488a0, 0xe4eef6 },
};

static bool in_ellipse(int x, int up, int cx, int cy, int rx, int ry)
{
    const float a = (float)(x - cx) / (float)rx;
    const float b = (float)(up - cy) / (float)ry;
    return a * a + b * b <= 1.0f;
}

/* The pup (picture pixel x right of its middle, up from its feet): NONE outside it. */
static uint32_t pup_at(int x, int up, bool free, int variant)
{
    const uint32_t *fur = k_fur[variant % VILLAGER_VARIANTS];
    if (up >= 12 && up <= 14 && ((x >= -3 && x <= -2) || (x >= 2 && x <= 3))) {                /* the eyes: big, dark, with a glint at the upper right */
        return up == 14 && (x == -2 || x == 3) ? EYE_GLINT : EYE;
    }
    if (x >= -1 && x <= 0 && up >= 10 && up <= 11) {
        return NOSE;                                                                          /* the nose */
    }
    if ((x == -5 || x == -4 || x == 4 || x == 5) && up == 10) {
        return INK;                                                                           /* whisker dots */
    }
    if (free && up == 9 && x >= -2 && x <= 2 && x != 0) {
        return INK;                                                                           /* a smile */
    }
    if (free && up == 11 && (x == -4 || x == 4)) {
        return CHEEK;
    }
    if (in_ellipse(x, up, 0, 12, 6, 5)) {                                                      /* the head */
        return x >= 3 ? fur[0] : (x <= -4 ? fur[2] : fur[1]);
    }
    const bool flipper_up = free;                                                              /* the flippers: down at the sides, or up for joy */
    if (!flipper_up && (in_ellipse(x, up, -7, 4, 2, 3) || in_ellipse(x, up, 7, 4, 2, 3))) {
        return FLIPPER;
    }
    if (flipper_up && (in_ellipse(x, up, -8, 11, 2, 3) || in_ellipse(x, up, 8, 11, 2, 3))) {
        return FLIPPER;
    }
    if (in_ellipse(x, up, 0, 4, 4, 3)) {
        return fur[3];                                                                        /* the belly */
    }
    if (in_ellipse(x, up, 0, 5, 7, 5)) {                                                       /* the body */
        return x >= 4 ? fur[0] : (x <= -5 ? fur[2] : fur[1]);
    }
    if (up <= 1 && ((x >= -5 && x <= -2) || (x >= 2 && x <= 5))) {
        return FLIPPER;                                                                       /* the tail flippers, side by side at the foot */
    }
    return NONE;
}

/* The pocket of ice: rounded corners, a bevel. 1 = edge, 2 = inside, 0 = outside. */
static int pocket_at(int x, int up)
{
    if (x < -8 || x > 7 || up < 0 || up > 23) {
        return 0;
    }
    if ((x == -8 || x == 7) && (up == 0 || up == 23)) {
        return 0;
    }
    return (x == -8 || x == 7 || up == 0 || up == 23) ? 1 : 2;
}

static bool is_crack(int x, int up, float crack)
{
    if (crack <= 0.0f || up > (int)(23.0f * crack) + 2) {
        return false;
    }
    const int zig = (up * 3) % 8;
    const int line_a = (zig < 4 ? zig : 8 - zig) - 4 + 2;
    const int line_b = 3 - (zig < 4 ? zig : 8 - zig);
    return x == line_a || (crack > 0.45f && x == line_b);
}

static uint32_t tint(uint32_t a, uint32_t b, float t)
{
    const float ar = (float)((a >> 16) & 0xff), ag = (float)((a >> 8) & 0xff), ab = (float)(a & 0xff);
    const float br = (float)((b >> 16) & 0xff), bg = (float)((b >> 8) & 0xff), bb = (float)(b & 0xff);
    return ((uint32_t)(ar + (br - ar) * t) << 16) | ((uint32_t)(ag + (bg - ag) * t) << 8) | (uint32_t)(ab + (bb - ab) * t);
}

void draw_seal_at(SDL_Renderer *renderer, const Villager *pup, int sx, int sy, float time)
{
    const VillagerPose pose = villager_pose(pup);
    const bool free = pose.state == VILLAGER_FREE;
    const int hop = (int)floorf(pose.hop + 0.5f);
    const int shake = pose.state == VILLAGER_CRACKING ? ((int)floorf(time * 50.0f) % 3) - 1 : 0;
    for (int dy = -SEAL_REACH_UP; dy <= 0; dy++) {
        for (int dx = -SEAL_REACH_X; dx <= SEAL_REACH_X; dx++) {
            const int up = -dy - hop * (free ? 1 : 0);
            uint32_t colour = NONE;
            if (free) {
                colour = pup_at(dx, up, true, pose.variant);
                if (colour == NONE) {
                    const bool edge = pup_at(dx - 1, up, true, pose.variant) != NONE || pup_at(dx + 1, up, true, pose.variant) != NONE ||
                                      pup_at(dx, up - 1, true, pose.variant) != NONE || pup_at(dx, up + 1, true, pose.variant) != NONE;
                    colour = edge ? INK : NONE;
                }
            } else {
                const int in_pocket = pocket_at(dx + shake, up);
                const uint32_t figure = pup_at(dx + shake, up, false, pose.variant);
                if (in_pocket == 1) {
                    colour = POCKET_OUTLINE;
                } else if (in_pocket == 2) {
                    colour = figure != NONE ? tint(figure, 0xcff3fa, 0.12f) : (((dx + up) & 1) ? POCKET_FILL : POCKET_DITHER);
                    if (figure == NONE && (pup_at(dx + shake - 1, up, false, pose.variant) != NONE || pup_at(dx + shake + 1, up, false, pose.variant) != NONE ||
                                           pup_at(dx + shake, up + 1, false, pose.variant) != NONE || pup_at(dx + shake, up - 1, false, pose.variant) != NONE)) {
                        colour = INK;                                                    /* its outline, seen through the ice */
                    }
                    if (dx + shake == 6 || up == 22) {
                        colour = POCKET_EDGE;                                            /* the bevel, lit at the upper right */
                    }
                    if (is_crack(dx + shake, up, pose.crack)) {
                        colour = POCKET_CRACK;
                    }
                    if ((dx + shake == 5 && up >= 17 && up <= 20) || (dx + shake == 4 && up == 21)) {
                        colour = POCKET_GLINT;
                    }
                }
            }
            if (colour != NONE) {
                fill_square(renderer, colour, sx + dx, sy + dy, 1);
            }
        }
    }
}

void draw_seals(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *pup = &game->villagers.items[i];
        const int sx = origin_x + to_pixel(pup->feet.x);
        if (pup->active && sx > -SEAL_REACH_X - 2 && sx < view_w + SEAL_REACH_X + 2) {
            draw_seal_at(renderer, pup, sx, to_pixel(pup->feet.y), time);
        }
    }
}

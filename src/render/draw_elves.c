/*
 * draw_elves.[ch] - The Elf Workshop's locked-up elves (see draw_elves.h).
 */
#include "render/draw_elves.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define NONE 0u

#define OUTLINE     0x2a1408
#define SKIN        0xf4c8a0
#define SKIN_SHADE  0xd49a78
#define TUNIC       0x2e9a54
#define TUNIC_LIT   0x58c878
#define TUNIC_SHADE 0x1c6a3c
#define BELT        0xf0c050
#define BOOT        0x6a3a1c
#define WHITE       0xfff6ec
#define RED         0xd0303a
#define WOOD        0x7a4e2c
#define WOOD_LIT    0x9c6a3c
#define WOOD_DARK   0x573520
#define BAR         0x8a8aa0
#define BAR_LIT     0xd8dce8
#define BRASS       0xf0c050
#define INSIDE      0x2e2028

static const uint32_t k_cap[VILLAGER_VARIANTS] = { 0xd0303a, 0x2c5cc0, 0x8a50d0, 0xe8801c };

static bool in_ellipse(float x, float up, float cx, float cy, float rx, float ry)
{
    const float a = (x - cx) / rx;
    const float b = (up - cy) / ry;
    return a * a + b * b <= 1.0f;
}

/* The elf (picture pixel x right of its middle, up from its feet): NONE outside. */
static uint32_t elf_at(int x, int up, bool free, int variant)
{
    const float fx = (float)x;
    const float fu = (float)up;
    /* The cap: a cone that droops to the right, a white band, a gold bell on its tip. */
    if (in_ellipse(fx, fu, 6.0f, 21.0f, 1.2f, 1.2f)) {
        return BELT;
    }
    if (up >= 18 && up <= 19 && x >= -5 && x <= 5) {
        return WHITE;
    }
    if (up >= 20 && up <= 23 && x >= -4 + (up - 20) && x <= 4 + (up - 20) / 2 - (up - 20) / 3) {
        return x > 1 ? 0xff6a6a : k_cap[variant];
    }
    if (in_ellipse(fx, fu, 4.6f, 21.4f, 2.4f, 1.6f)) {
        return k_cap[variant];
    }
    /* The face: round, rosy, two dark eyes, a smile (or a worried mouth); pointed ears either side. */
    if (in_ellipse(fx, fu, 0.0f, 15.0f, 4.6f, 3.9f)) {
        if (up == 15 && (x == -2 || x == 2)) {
            return 0x2a1418;
        }
        if (up == 13 && x >= -1 && x <= 1) {
            return free ? 0xc84a58 : 0x6a3a38;
        }
        if (free && up == 14 && (x == -3 || x == 3)) {
            return 0xff8a9a;
        }
        return x > 1 ? SKIN : (x < -2 ? SKIN_SHADE : SKIN);
    }
    if (up >= 15 && up <= 17 && ((x >= -7 && x <= -5 && up - 15 <= x + 7) || (x >= 5 && x <= 7 && up - 15 <= 7 - x))) {
        return SKIN;
    }
    /* The tunic with its gold belt and buckle; arms down, or up in a cheer. */
    if (up >= 6 && up <= 12 && x >= -4 && x <= 4) {
        if (up == 8 || up == 9) {
            return (x >= -1 && x <= 0 && up == 8) ? WHITE : BELT;
        }
        return x >= 3 ? TUNIC_LIT : (x <= -3 ? TUNIC_SHADE : TUNIC);
    }
    if (!free && up >= 5 && up <= 11 && ((x >= -6 && x <= -5) || (x >= 5 && x <= 6))) {
        return up <= 6 ? SKIN : TUNIC;
    }
    if (free && up >= 10 && up <= 17 && ((x >= -7 && x <= -5 && up - 10 >= -5 - x - 1) || (x >= 5 && x <= 7 && up - 10 >= x - 5 - 1))) {
        return up >= 16 ? SKIN : TUNIC;
    }
    /* Striped stockings and curled boots. */
    if (up >= 2 && up <= 5 && ((x >= -3 && x <= -1) || (x >= 1 && x <= 3))) {
        return up % 2 == 0 ? WHITE : RED;
    }
    if (up >= 0 && up <= 1 && ((x >= -4 && x <= -1) || (x >= 1 && x <= 4))) {
        return BOOT;
    }
    if ((x == 5 || x == -5) && up == 1) {
        return BOOT;                                                /* the curled toes */
    }
    return NONE;
}

/* The cage (opaque parts only): posts, planks, three bars, a padlock. `crack` 0 .. 1 breaks the bars from the middle outwards. NONE where one sees through. */
static uint32_t cage_at(int x, int up, float crack)
{
    if (x < -8 || x > 7 || up < 0 || up > 23) {
        return NONE;
    }
    if (x <= -7 || x >= 6) {
        return x == -8 || x == 7 ? WOOD_DARK : (x == 6 ? WOOD_LIT : WOOD);       /* the posts: lit on the right */
    }
    if (up <= 1 || up >= 22) {
        const bool broken = crack > 0.5f && up >= 22 && x > 0;                    /* the top plank splinters */
        if (!broken) {
            return up == 23 ? WOOD_LIT : (up == 22 ? WOOD : WOOD_DARK);
        }
    }
    const bool lock = x >= 1 && x <= 3 && up >= 9 && up <= 11;
    if (lock && crack < 0.35f) {
        return (x == 2 && up == 10) ? OUTLINE : BRASS;
    }
    const int bar = x == -4 ? 0 : (x == 0 ? 1 : (x == 4 ? 2 : -1));
    if (bar >= 0) {
        const bool gone = (bar == 1 && crack > 0.3f) || (bar != 1 && crack > 0.65f);
        if (!gone) {
            return x == 4 ? BAR_LIT : BAR;
        }
    }
    return NONE;
}

static uint32_t mix(uint32_t a, uint32_t b, float t)
{
    return rgb_mix(a, b, (int)(t * 100.0f));
}

void draw_elf_at(SDL_Renderer *renderer, const Villager *elf, int sx, int sy, float time)
{
    const VillagerPose pose = villager_pose(elf);
    const bool free = pose.state == VILLAGER_FREE;
    const int hop = (int)floorf(pose.hop + 0.5f);
    const int shake = pose.state == VILLAGER_CRACKING ? ((int)floorf(time * 50.0f) % 3) - 1 : 0;
    for (int dy = -VILLAGER_REACH_UP; dy <= 0; dy++) {
        for (int dx = -VILLAGER_REACH_X; dx <= VILLAGER_REACH_X; dx++) {
            const int up = -dy - hop * (free ? 1 : 0);
            uint32_t colour = NONE;
            if (free) {
                colour = elf_at(dx, up, true, pose.variant);
                if (colour == NONE && (elf_at(dx - 1, up, true, pose.variant) != NONE || elf_at(dx + 1, up, true, pose.variant) != NONE ||
                                       elf_at(dx, up - 1, true, pose.variant) != NONE || elf_at(dx, up + 1, true, pose.variant) != NONE)) {
                    colour = OUTLINE;
                }
            } else {
                const int cx = dx + shake;
                const uint32_t cage = cage_at(cx, up, pose.crack);
                const bool inside = cx > -7 && cx < 6 && up > 1 && up < 22;
                const uint32_t figure = elf_at(cx, up, false, pose.variant);
                if (cage != NONE) {
                    colour = cage;
                } else if (inside) {
                    colour = figure != NONE ? mix(figure, INSIDE, 0.18f) : INSIDE;
                } else if (cage_at(cx - 1, up, pose.crack) != NONE || cage_at(cx + 1, up, pose.crack) != NONE ||
                           cage_at(cx, up - 1, pose.crack) != NONE || cage_at(cx, up + 1, pose.crack) != NONE) {
                    colour = OUTLINE;
                }
                if (figure != NONE && cage == NONE && !inside && up > 22) {
                    colour = figure;                                         /* the cap pokes out of the top */
                } else if (figure == NONE && cage == NONE && !inside && up > 22 &&
                           (elf_at(cx - 1, up, false, pose.variant) != NONE || elf_at(cx + 1, up, false, pose.variant) != NONE ||
                            elf_at(cx, up - 1, false, pose.variant) != NONE || elf_at(cx, up + 1, false, pose.variant) != NONE)) {
                    colour = OUTLINE;
                }
            }
            if (colour != NONE) {
                fill_square(renderer, colour, sx + dx, sy + dy, 1);
            }
        }
    }
}

void draw_elves(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *elf = &game->villagers.items[i];
        const int sx = origin_x + to_pixel(elf->feet.x);
        if (elf->active && sx > -VILLAGER_REACH_X - 2 && sx < view_w + VILLAGER_REACH_X + 2) {
            draw_elf_at(renderer, elf, sx, to_pixel(elf->feet.y), time);
        }
    }
}

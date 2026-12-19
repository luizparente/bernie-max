/*
 * draw_miners.[ch] - The trapped elf miners of Abandoned Mine (see draw_miners.h).
 */
#include "render/draw_miners.h"

#include <math.h>

#include "core/config.h"
#include "core/rng.h"
#include "render/draw_util.h"
#include "render/lighting.h"

#define NONE        0u
#define OUTLINE     0x10131e
#define SKIN        0xf0b894
#define SKIN_LIT    0xffd2b0
#define SKIN_SHADE  0xb47e66
#define CHEEK       0xe08878
#define BEARD       0xd2762e
#define BEARD_LIT   0xf09a48
#define BEARD_SHADE 0x94491c
#define HELMET      0xc9a23a
#define HELMET_LIT  0xf6dc78
#define HELMET_DARK 0x80651e
#define LAMP        0xfff0a8
#define OVERALL     0x56627a
#define OVERALL_LIT 0x7c8caa
#define OVERALL_DK  0x363f52
#define SHIRT       0xb8473d
#define SHIRT_LIT   0xdc6a56
#define BELT        0x5a3e24
#define BUCKLE      0xe8c050
#define BOOT        0x2e2634
#define BOOT_LIT    0x5a4e66
#define HANDLE      0x8a6840
#define HANDLE_LIT  0xb08a58
#define IRON        0xa0a8ba
#define IRON_LIT    0xd8deea
#define EYE_WHITE   0xf4f4ee
#define ROCK_LIT    0x8791a6
#define ROCK        0x5c667c
#define ROCK_DARK   0x363d50
#define ROCK_CRACK  0x14161f
#define GOLD_FLECK  0xe8c050
#define DUST        0xaab2c6

static bool in_ellipse(int x, int up, int cx, int cy, int rx, int ry)
{
    const float dx = (float)(x - cx) / (float)rx;
    const float dy = (float)(up - cy) / (float)ry;
    return dx * dx + dy * dy <= 1.0f;
}

/* The pickaxe in the raised right hand: a handle with a lit edge, an iron head across the top with a point at each end. */
static uint32_t pick_at(int x, int up, bool swing)
{
    if ((x == 4 || x == 5) && up >= 15 && up <= 26) {
        return x == 5 ? HANDLE_LIT : HANDLE;
    }
    if (up == 27 && x >= 0 && x <= 9 && !swing) {
        return x >= 5 ? IRON_LIT : IRON;
    }
    if (up == 26 && (x == 0 || x == 9) && !swing) {
        return IRON;
    }
    if (up == 25 && x == 0 && !swing) {
        return IRON_LIT;
    }
    return NONE;
}

/* The miner: a gold helmet with its lamp, pointed ears, a round face with eyes and a nose, a big ginger beard, a stocky body in overalls with straps and a belt, boots; the right arm up with a pickaxe. 0 = nothing. */
static uint32_t figure_at(int x, int up, bool free, float wave)
{
    const bool swing = free && wave > 0.5f;
    if (free || up >= 14) {
        const uint32_t pick = pick_at(x, up, swing);
        if (pick != NONE) {
            return pick;
        }
    }
    if (up >= 16 && up <= 17 && (x == 4 || x == 5)) {
        return x == 5 ? SKIN_LIT : SKIN;                                               /* the hand round the handle */
    }
    if (in_ellipse(x, up, 0, 22, 5, 4) && up >= 21) {                                   /* the helmet's dome */
        if (x >= -1 && x <= 1 && up >= 22 && up <= 24) {
            return (x == 0 && up == 23) || (x == 1 && up == 23) ? LAMP : IRON;         /* the lamp in its housing, on the front */
        }
        return x >= 3 ? HELMET_LIT : (x <= -3 ? HELMET_DARK : (x >= 1 && up >= 24 ? HELMET_LIT : HELMET));
    }
    if (up >= 20 && up <= 21 && x >= -7 && x <= 7 && !(up == 21 && (x < -5 || x > 5))) {
        return up == 20 ? HELMET_DARK : (x >= 2 ? HELMET_LIT : HELMET);                 /* the brim */
    }
    if ((x == -6 || x == -5 || x == 5 || x == 6) && up >= 17 && up <= 19) {
        return (x == -6 || x == 6) ? SKIN_SHADE : (x > 0 ? SKIN_LIT : SKIN);            /* the ears */
    }
    if ((x == -7 || x == 7) && up == 20) {
        return x > 0 ? SKIN_LIT : SKIN_SHADE;                                           /* ...and their points */
    }
    if (in_ellipse(x, up, 0, 17, 5, 4) && up >= 15 && up <= 19) {                       /* the face */
        if (up == 18 && (x == -3 || x == -2 || x == 1 || x == 2)) {
            return (x == -2 || x == 2) ? OUTLINE : EYE_WHITE;                           /* the eyes: white, and a pupil each */
        }
        if (up == 19 && ((x >= -3 && x <= -2) || (x >= 1 && x <= 2))) {
            return BEARD_SHADE;                                                         /* the brows */
        }
        if (up == 17 && x == 0) {
            return CHEEK;                                                               /* the nose */
        }
        if (up == 17 && (x == -4 || x == 4)) {
            return CHEEK;
        }
        if (up == 16 && x >= -3 && x <= 3 && x != 0) {
            return x > 0 ? BEARD_LIT : BEARD;                                           /* the moustache */
        }
        return x >= 3 ? SKIN_LIT : (x <= -3 ? SKIN_SHADE : SKIN);
    }
    if (in_ellipse(x, up, 0, 12, 6, 5) && up <= 15) {                                   /* the beard, over the chest, in strands */
        if (up <= 11 && ((x + up) & 1) == 0 && x < 3) {
            return BEARD_SHADE;
        }
        return x >= 3 ? BEARD_LIT : (x <= -3 ? BEARD_SHADE : BEARD);
    }
    if (x >= -6 && x <= -5 && up >= 9 && up <= 13) {
        return x == -6 ? SHIRT : SHIRT_LIT;                                             /* the far arm: a red sleeve hanging... */
    }
    if (x == -6 && up == 8) {
        return SKIN;                                                                    /* ...and its hand */
    }
    if (x >= 5 && x <= 6 && up >= 12 && up <= 15) {
        return x == 6 ? SHIRT_LIT : SHIRT;                                              /* the near arm's sleeve, going up to the pick */
    }
    if (x >= -5 && x <= 5 && up >= 7 && up <= 14) {                                     /* the body in overalls */
        if (up == 7) {
            return x == 0 ? BUCKLE : BELT;                                              /* the belt and its buckle */
        }
        if (up >= 13 && (x < -3 || x > 3)) {
            return x > 0 ? SHIRT_LIT : SHIRT;                                           /* the shirt's shoulders */
        }
        if ((x == -3 || x == 3) && up >= 11) {
            return up == 12 ? BUCKLE : OVERALL_LIT;                                     /* the straps, and a button on each */
        }
        if (x >= -2 && x <= -1 && up >= 9 && up <= 10) {
            return OVERALL_DK;                                                          /* the pocket */
        }
        return x >= 3 ? OVERALL_LIT : (x <= -4 ? OVERALL_DK : OVERALL);
    }
    if (up >= 3 && up <= 6 && ((x >= -4 && x <= -1) || (x >= 1 && x <= 4))) {          /* the legs, with a turned-up cuff */
        return up == 3 ? OVERALL_LIT : ((x == -4 || x == 1) ? OVERALL_DK : OVERALL);
    }
    if (up >= 0 && up <= 2 && ((x >= -5 && x <= -1) || (x >= 1 && x <= 5))) {          /* the boots */
        return up == 0 ? OUTLINE : ((x == -1 || x == 5) && up == 2 ? BOOT_LIT : BOOT);
    }
    return NONE;
}

/* The heap of fallen rock he is behind: a rough mound, higher in the middle. 1 edge, 2 rock, 0 out. */
static int heap_at(int x, int up)
{
    const int half = 11 - up / 2;
    const int jag = ((x + 20) * 7 + up * 3) % 4 == 0 ? 1 : 0;
    if (up < 0 || up > 11 || x < -half - 1 + jag || x > half + 1) {
        return 0;
    }
    if (x <= -half + jag || x >= half || up == 0 || up == 11 - jag) {
        return 1;
    }
    return 2;
}

/* The rubble: rocks laid like loose bricks, each lit along its top and right edge and dark along its bottom and left (the light is from the upper right), a few of them flecked with gold. */
static uint32_t rock_colour(int x, int up)
{
    const int row = up / 4;
    const int shift = (int)(rng_hash((uint32_t)row * 2246822519u) % 5u);          /* each course is laid a little differently: a heap, not a wall */
    const int col = (x + shift + 20) / 5;
    const int lx = (x + shift + 20) % 5;
    const int ly = (up + (int)(rng_hash((uint32_t)col * 3266489917u + (uint32_t)row) % 2u)) % 4;
    const uint32_t h = rng_hash((uint32_t)(col * 7919 + row * 104729));
    const uint32_t tone = h % 3u == 0u ? ROCK_LIT : (h % 3u == 1u ? ROCK : ROCK_DARK);
    if (ly == 0 || lx == 0) {
        return ROCK_DARK;
    }
    if (ly == 3) {
        return tone == ROCK_DARK ? ROCK : ROCK_LIT;
    }
    if (lx == 4) {
        return tone == ROCK_LIT ? ROCK_LIT : ROCK;
    }
    return h % 23u == 5u && lx == 2 && ly == 1 ? GOLD_FLECK : tone;
}

/* A timber that held the roof, snapped, sticking out of the rubble at the left: a plank across the heap. */
static bool timber_at(int x, int up)
{
    const int along = x + 11;
    return along >= 0 && along <= 9 && up >= 1 + along && up <= 3 + along && up <= 11 && ((up - along) == 1 || (up - along) == 2 || (up - along) == 3);
}

/* The left hand, gripping the rim of the rubble. */
static uint32_t grip_at(int x, int up)
{
    if (x >= -7 && x <= -5 && up >= 11 && up <= 12) {
        return up == 12 ? SKIN_LIT : SKIN_SHADE;
    }
    return NONE;
}

static uint32_t crack_colour(int x, int up, float crack)
{
    if (crack <= 0.0f || up > (int)(11.0f * crack) + 1) {
        return NONE;
    }
    const int zig = (up * 3) % 8;
    const int a = (zig < 4 ? zig : 8 - zig) - 2;
    return x == a || (crack > 0.45f && x == -a + 3) ? ROCK_CRACK : NONE;
}

void draw_miner_body(SDL_Renderer *renderer, const Villager *miner, int sx, int sy, float time)
{
    const VillagerPose pose = villager_pose(miner);
    const bool free = pose.state == VILLAGER_FREE;
    const int hop = (int)floorf(pose.hop + 0.5f);
    const int shake = pose.state == VILLAGER_CRACKING ? ((int)floorf(time * 50.0f) % 3) - 1 : 0;
    const float wave = free ? 0.5f + 0.5f * sinf(time * 7.0f + (float)sx) : 0.0f;
    for (int dy = -MINER_REACH_UP; dy <= 0; dy++) {
        for (int dx = -MINER_REACH_X; dx <= MINER_REACH_X; dx++) {
            const int up = -dy - hop * (free ? 1 : 0);
            uint32_t colour = NONE;
            const uint32_t figure = figure_at(dx + shake, up, free, wave);
            if (free) {
                colour = figure;
                if (colour == NONE && (figure_at(dx - 1, up, true, wave) != NONE || figure_at(dx + 1, up, true, wave) != NONE ||
                                       figure_at(dx, up - 1, true, wave) != NONE || figure_at(dx, up + 1, true, wave) != NONE)) {
                    colour = OUTLINE;
                }
            } else {
                const int heap = heap_at(dx + shake, -dy);
                if (grip_at(dx + shake, -dy) != NONE) {
                    colour = grip_at(dx + shake, -dy);
                } else if (heap == 2 && timber_at(dx + shake, -dy)) {
                    colour = (dx + shake + -dy) % 3 == 0 ? HANDLE_LIT : HANDLE;
                } else if (heap == 1) {
                    colour = ROCK_DARK;
                } else if (heap == 2) {
                    colour = rock_colour(dx + shake, -dy);
                    if (crack_colour(dx + shake, -dy, pose.crack) != NONE) {
                        colour = ROCK_CRACK;
                    }
                } else if (figure != NONE && up >= 8) {
                    colour = figure;                                                    /* the helmet, the face and the raised pick show over the heap */
                } else if (up >= 8 && (figure_at(dx - 1, up, true, 0.0f) != NONE || figure_at(dx + 1, up, true, 0.0f) != NONE || figure_at(dx, up + 1, true, 0.0f) != NONE)) {
                    colour = OUTLINE;
                }
            }
            if (colour != NONE) {
                fill_square(renderer, colour, sx + dx, sy + dy, 1);
            }
        }
    }
    if (pose.state == VILLAGER_CRACKING) {                                              /* dust shaken loose */
        for (int k = 0; k < 6; k++) {
            fill_square(renderer, DUST, sx - 8 + k * 3 + shake, sy - 17 - (int)fmodf(time * 20.0f + (float)k * 3.0f, 8.0f), 1);
        }
    }
}

void draw_miner_at(SDL_Renderer *renderer, const SpriteSheet *sheet, const Villager *miner, int sx, int sy, float time)
{
    draw_miner_body(renderer, miner, sx, sy, time);
    const VillagerPose pose = villager_pose(miner);
    const bool free = pose.state == VILLAGER_FREE;
    const int hop = (int)floorf(pose.hop + 0.5f);
    const float flicker = 0.5f + 0.5f * sinf(time * 8.0f + (float)sx);
    lighting_glow(renderer, &sheet->lighting, GLOW_WARM, sx + 1, sy - 23 - (free ? hop : 0), (free ? 120 : 70) + (int)(30.0f * flicker));      /* the helmet's lamp */
}

void draw_miners(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *miner = &game->villagers.items[i];
        const int sx = origin_x + to_pixel(miner->feet.x);
        if (miner->active && sx > -MINER_REACH_X - 2 && sx < view_w + MINER_REACH_X + 2) {
            draw_miner_at(renderer, sheet, miner, sx, to_pixel(miner->feet.y), time);
        }
    }
}

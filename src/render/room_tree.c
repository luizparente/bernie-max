/*
 * room_tree.c - The slim Christmas tree: seven tiers of pine, red, gold and green baubles, a silver
 *   star on top, a white skirt round its foot, and lights that blink (they are recorded, not painted:
 *   draw_room.c blinks them on top).
 */
#include "render/room_painters.h"

#include <stdlib.h>

#include "render/paint.h"
#include "render/room_colors.h"

enum {
    TIERS = 7,
    TIER_H = 26,            /* one tier's height... */
    TIER_STEP = 19,         /* ...and how far down the next one starts, so each overlaps the one below */
    TOP = 13,               /* where the first tier starts, under the star */
    BAUBLE_ROWS = 27,       /* the grid the baubles are scattered on: rows of it, and columns each side of the middle */
    BAUBLE_COLS = 5,
    LIGHTS_END = 144,       /* no lights lower than this (the presents hide the foot of the tree) */
    LIGHT_ROWS = 27,        /* a close grid, 5 px by 6 (it was 7 by 8 when the tree was drawn 2/3 the size: the bulbs are not bigger, so the same spacing in the room) */
    LIGHT_COLS = 6
};

static int tier_base(int k)
{
    return 7 + k * 43 / 10;                     /* half width at the bottom of tier k */
}

/* Half the width of tier k at its row t: a cone, with the tips of its branches sticking out. */
static int row_half_width(int k, int t)
{
    const int tip = (t % 5 == 4) ? 2 : 0;
    return tier_base(k) * (t + 1) / TIER_H + tip;
}

/* Half the tree's width at row y of the piece: the wider of the tier that row starts and the tier above it, whose hem hangs over it. */
static int half_width(int y)
{
    int k = (y - TOP) / TIER_STEP;
    k = k < 0 ? 0 : (k >= TIERS ? TIERS - 1 : k);
    const int t = y - (TOP + k * TIER_STEP);
    int hw = row_half_width(k, t);
    if (k > 0 && t + TIER_STEP < TIER_H) {
        const int above = row_half_width(k - 1, t + TIER_STEP);
        hw = above > hw ? above : hw;
    }
    return hw;
}

static void tier(const RoomPen *pen, int k)
{
    const int cx = pen->w / 2;
    const int y0 = TOP + k * TIER_STEP;
    for (int t = 0; t < TIER_H; t++) {
        const int y = y0 + t;
        const int hw = row_half_width(k, t);
        for (int x = cx - hw; x <= cx + hw; x++) {
            const int u = hw > 0 ? (x - cx) * 8 / hw : 0;            /* -8 .. 8 across the row */
            const uint32_t n = hash2(x, y, 0x7ee5u) % 8u;
            uint32_t rgb = PINE;
            if (u > 3) {
                rgb = n < 5 ? PINE_HI : PINE;
            } else if (u > -3) {
                rgb = n < 3 ? PINE_HI : (n < 6 ? PINE : PINE_LO);
            } else {
                rgb = n < 4 ? PINE_LO : PINE_DK;
            }
            if (t < 3 && k > 0) {
                rgb = rgb_mix(rgb, PINE_DK, 70 - t * 20);             /* under the tier above */
            }
            if (t >= TIER_H - 2) {
                rgb = rgb_mix(rgb, PINE_DK, 120);                     /* the underside of the branches */
            }
            pen_dot(pen, x, y, rgb);
        }
    }
    /* A shadow on the tier below, under this one's hem. */
    const int hem = tier_base(k) + 2;
    for (int s = 0; s < 3 && k < TIERS - 1; s++) {
        for (int x = cx - hem; x <= cx + hem; x++) {
            if (bayer4(pen->wx + x, pen->wy + y0 + TIER_H + s) < 10 - s * 3) {
                pen_dot(pen, x, y0 + TIER_H + s, PINE_DK);
            }
        }
    }
}

static void star(const RoomPen *pen)
{
    static const char *const k_star[] = {
        "......#......", "......#......", ".....###.....", "#############", ".###########.",
        "..#########..", "...#######...", "...#######...", "..####.####..", "..###...###..",
        ".##.......##.", ".#.........#."
    };
    const int cx = pen->w / 2 - 6;
    for (int y = 0; y < 12; y++) {
        for (int x = 0; x < 13; x++) {
            if (k_star[y][x] == '#') {
                pen_dot(pen, cx + x, y + 1, (x > 6 && y < 7) ? WHITE_HI : (x < 5 ? WHITE_LO : WHITE));
            }
        }
    }
    pen_dot(pen, cx + 6, 4, WHITE_HI);
    pen_dot(pen, cx + 7, 4, GOLD_HI);
}

static void bauble(const RoomPen *pen, int x, int y, int kind, bool big)
{
    static const uint32_t k_lit[5] = { RED_HI, RED_HI, GOLD_HI, PINE_HI, WHITE_HI };
    static const uint32_t k_mid[5] = { RED, RED, GOLD, PINE, WHITE };
    static const uint32_t k_shade[5] = { RED_LO, RED_LO, GOLD_LO, PINE_LO, WHITE_LO };
    const int s = big ? 4 : 3;
    pen_round(pen, x, y, s, s, k_mid[kind]);
    pen_dot(pen, x + s - 1, y + 1, k_mid[kind]);
    pen_box(pen, x, y + s - 1, s - 1, 1, k_shade[kind]);                 /* the shaded foot */
    pen_dot(pen, x + s - 2, y, k_lit[kind]);                             /* the glint */
    pen_dot(pen, x + s - 1, y + 1, k_lit[kind]);
    pen_dot(pen, x + (s - 1) / 2, y - 1, GOLD_LO);                       /* its cap */
}

void room_tree_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int cx = pen->w / 2;
    for (int k = TIERS - 1; k >= 0; k--) {                  /* the lowest first: each tier overlaps the one below */
        tier(pen, k);
    }
    star(pen);

    /* The baubles, one in most cells of a loose grid over the body (so they spread evenly, none of them
     * at its edge), in the colours of the photograph: mostly red, then gold, green and white. */
    static const int k_kind[10] = { 0, 0, 0, 1, 2, 2, 3, 3, 4, 0 };
    for (int row = 0; row < BAUBLE_ROWS; row++) {
        for (int col = -BAUBLE_COLS; col <= BAUBLE_COLS; col++) {
            const uint32_t h = hash2(col, row, 0xba5u);
            const int y = TOP + 8 + row * 5 + (int)(h % 3u) - 1;
            const int x = cx + col * 7 + (int)((h >> 4) % 5u) - 2;
            if (abs(x - cx) > half_width(y) - 5 || (h >> 9) % 10u >= 4) {
                continue;
            }
            bauble(pen, x, y, k_kind[(h >> 13) % 10u], y > 50 && ((h >> 17) & 1u) != 0);
        }
    }

    /* The lights: dark until they blink, in every colour there is, on a close grid. */
    static const uint32_t k_light[9] = { 0xff4a3a, 0xff9a2a, 0xffe27a, 0x5aff8a, 0x3ae8ff, 0x5a8aff,
                                         0xb06aff, 0xff6ac8, 0xe8f4ff };
    for (int row = 0; row < LIGHT_ROWS; row++) {
        for (int col = -LIGHT_COLS; col <= LIGHT_COLS; col++) {
            const uint32_t h = hash2(col, row, 0x119u);
            const int y = TOP + 6 + row * 5 + (int)(h % 4u) - 1;
            const int x = cx + col * 6 + (int)((h >> 4) % 5u) - 2;
            if (abs(x - cx) > half_width(y) - 3 || y > LIGHTS_END || (h >> 9) % 10u >= 8) {
                continue;
            }
            const uint32_t rgb = k_light[(h >> 13) % 9u];
            pen_dot(pen, x, y, rgb_mix(rgb, PINE_DK, 150));
            pen_light(pen, x, y, rgb);
        }
    }
    pen_glow(pen, cx, 6);                                   /* the star's colourful glow */

    /* The skirt round the foot: white, fluffy at its edge. */
    const int base = pen->h - 8;
    pen_disc(pen, cx, base, 32, 6, WHITE, WHITE_LO);
    pen_run(pen, cx - 24, cx + 26, base - 4, WHITE_HI);
    pen_speckle(pen, cx - 32, base - 6, 65, 13, WHITE_HI, 40, 0x5c1u);
    pen_run(pen, cx - 26, cx + 20, base + 4, WHITE_LO);
}

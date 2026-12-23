/*
 * backdrop_catacombs.[ch] - See backdrop_catacombs.h. Three depths: the far vault (a quarter of the camera), the brick wall with its niches (half), and the things hanging in front of it.
 */
#include "render/backdrop_catacombs.h"

#include <math.h>
#include <stdlib.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define FAR_DRIFT 20.0f         /* px the near arch moves for the far vault behind it to slide one */
#define FAR_SHIFT_MAX 12.0f     /* and never past the near arch's opening */
#define BAY 144                 /* from one pillar to the next on the near wall */
#define FLOOR_LINE (SCREEN_H - 32)

static void block(SDL_Renderer *renderer, uint32_t rgb, int x, int y, int w, int h)
{
    for (int row = 0; row < h; row++) {
        fill_row(renderer, x, y + row, w, rgb);
    }
}

/* A pointed arch's half width at `dy` px below its crown, for an arch `half` wide whose curve takes `rise` px. */
static int arch_half(int half, int rise, int dy)
{
    if (dy >= rise) {
        return half;
    }
    const float u = 1.0f - (float)dy / (float)rise;
    return (int)lroundf((float)half * sqrtf(maxf(1.0f - u * u, 0.0f)));
}

static void arch(SDL_Renderer *renderer, uint32_t rgb, int mid, int crown, int half, int rise, int foot)
{
    for (int y = crown; y < foot; y++) {
        const int w = arch_half(half, rise, y - crown);
        fill_row(renderer, mid - w, y, 2 * w, rgb);
    }
}

/*
 * How far the vault seen through an arch stands off the arch's middle: it is deeper, so it lags behind, more the farther the arch is from the middle of the screen. It follows the
 * arch's place on the screen alone and so moves as evenly as the wall does: never a jump back (the user, 2026-12-23).
 */
static int far_vault_shift(int mid, int view_w)
{
    return (int)lroundf(clampf((float)(view_w / 2 - mid) / FAR_DRIFT, -FAR_SHIFT_MAX, FAR_SHIFT_MAX));
}

static void bricks(SDL_Renderer *renderer, int camera, int view_w)
{
    const int off = camera / 2;
    block(renderer, 0x2a2036, 0, 0, view_w, FLOOR_LINE);
    block(renderer, 0x07040c, 0, FLOOR_LINE, view_w, SCREEN_H - FLOOR_LINE);     /* a pit is a drop into black */
    for (int course = 0; course * 9 < FLOOR_LINE; course++) {
        const int y = course * 9;
        fill_row(renderer, 0, y, view_w, 0x1c1426);
        for (int k = (off - 20) / 22 - 1; k * 22 - off < view_w + 22; k++) {
            const int x = k * 22 - off + (course % 2) * 11;
            const uint32_t h = hash2(k, course, 0x3fu);
            if (h % 5u == 0u) {
                block(renderer, 0x30253e, x + 1, y + 1, 21, 8);
            } else if (h % 11u == 0u) {
                block(renderer, 0x221a2e, x + 1, y + 1, 21, 8);
            }
            block(renderer, 0x1c1426, x, y + 1, 1, 8);
            fill_row(renderer, x + 1, y + 1, 20, h % 3u == 0u ? 0x3a2e48 : 0x342842);
        }
    }
}

static void skull_in_niche(SDL_Renderer *renderer, int x, int y, int look)
{
    static const char *const k_rows[7] = { "..oooo..", ".oooooo.", "o##oo##o", "o##oo##o", ".ooo#oo.", "..o#o#..", "..oooo.." };
    for (int r = 0; r < 7; r++) {
        for (int c = 0; c < 8; c++) {
            const char ch = k_rows[r][look != 0 ? 7 - c : c];
            if (ch == 'o') {
                fill_square(renderer, r < 2 || c < 2 ? 0x9c8c94 : 0x7c6c78, x + c, y + r, 1);
            } else if (ch == '#') {
                fill_square(renderer, 0x140c1c, x + c, y + r, 1);
            }
        }
    }
}

/* A niche cut into the wall, with its skulls on a ledge of bones. */
static void niche(SDL_Renderer *renderer, int mid, int top, uint32_t h)
{
    arch(renderer, 0x4a3a56, mid, top, 17, 12, top + 27);
    arch(renderer, 0x140c1e, mid, top + 2, 15, 11, top + 26);
    fill_row(renderer, mid - 18, top + 27, 36, 0x6a5874);
    fill_row(renderer, mid - 18, top + 28, 36, 0x3c2e48);
    skull_in_niche(renderer, mid - 11, top + 19, 0);
    if (h % 2u == 0u) {
        skull_in_niche(renderer, mid + 2, top + 19, 1);
    } else {
        fill_row(renderer, mid + 1, top + 23, 11, 0x6c5c68);
        fill_row(renderer, mid + 2, top + 24, 9, 0x54465a);
        fill_row(renderer, mid + 1, top + 25, 11, 0x6c5c68);
    }
}

static void pillar(SDL_Renderer *renderer, int x)
{
    block(renderer, 0x443650, x, 0, 18, FLOOR_LINE);
    block(renderer, 0x5c4c68, x, 0, 3, FLOOR_LINE);
    block(renderer, 0x2c2238, x + 13, 0, 5, FLOOR_LINE);
    for (int y = 11; y < FLOOR_LINE; y += 23) {
        fill_row(renderer, x, y, 18, 0x1c1426);
        fill_row(renderer, x, y + 1, 16, 0x6a5874);
    }
    for (int i = 0; i < 4; i++) {                       /* the capitals of the vault springing from it */
        block(renderer, 0x54445e, x - 3 - (3 - i) * 2, 30 + i * 3, 24 + (3 - i) * 4, 3);
        fill_row(renderer, x - 3 - (3 - i) * 2, 30 + i * 3, 24 + (3 - i) * 4, 0x6a5874);
    }
}

static void cobweb(SDL_Renderer *renderer, int x, int y, int dir)
{
    for (int i = 0; i < 4; i++) {                       /* the spokes */
        const float a = 0.12f + 0.42f * (float)i;
        for (int k = 0; k < 22; k++) {
            fill_square(renderer, 0x8a84a4, x + dir * (int)lroundf(cosf(a) * (float)k), y + (int)lroundf(sinf(a) * (float)k), 1);
        }
    }
    for (int ring = 6; ring <= 20; ring += 7) {         /* the rings, sagging between the spokes */
        for (int k = 0; k <= 24; k++) {
            const float t = (float)k / 24.0f, a = 0.12f + 1.26f * t;
            const float sag = (float)ring - 1.6f * fabsf(sinf(t * 3.0f * 3.14159f));
            fill_square(renderer, 0x6e688c, x + dir * (int)lroundf(cosf(a) * sag), y + (int)lroundf(sinf(a) * sag), 1);
        }
    }
}

static void chain(SDL_Renderer *renderer, int x, int length, float swing)
{
    for (int y = 0; y < length; y++) {
        const int sx = x + (int)lroundf(swing * (float)y / (float)length);
        if (y % 5 < 3) {
            fill_square(renderer, 0x585070, sx - 1, y, 1);
            fill_square(renderer, 0x8a82a4, sx + 1, y, 1);
        } else {
            fill_square(renderer, 0x6c6488, sx, y, 1);
        }
    }
}

#define ARCH_CLEAR_PX 240           /* this near the great arch the wall has no niches or small arches of its own */

void draw_catacomb_backdrop(SDL_Renderer *renderer, int camera, int view_w, float time, int arch_x)
{
    const bool there = arch_x != CATACOMB_NO_ARCH;
    bricks(renderer, camera, view_w);

    /* The far vault seen through the arches of the wall: smaller arches, deeper and darker. */
    const int near_off = camera / 2;
    for (int k = near_off / BAY - 1; k * BAY - near_off < view_w + BAY; k++) {
        const int left = k * BAY - near_off;
        const uint32_t h = hash2(k, 7, 0x91u);
        const bool chamber = there && abs(left + 81 - arch_x) < ARCH_CLEAR_PX;
        if (!chamber && h % 3u != 0u) {
            const int mid = left + 81;
            arch(renderer, 0x54445e, mid, 56, 38, 30, FLOOR_LINE);
            arch(renderer, 0x120c1c, mid, 60, 34, 27, FLOOR_LINE);
            const int far = mid + far_vault_shift(mid, view_w);
            arch(renderer, 0x221a30, far, 82, 20, 17, FLOOR_LINE);
            arch(renderer, 0x0a0712, far, 85, 17, 15, FLOOR_LINE);
            arch(renderer, 0x161020, far, 104, 8, 7, FLOOR_LINE - 8);
            fill_row(renderer, mid - 34, FLOOR_LINE - 9, 68, 0x1c1428);
        } else if (!chamber) {
            niche(renderer, left + 58, 70, h);
            niche(renderer, left + 108, 96, h / 7u);
            niche(renderer, left + 58, 122, h / 5u);
        }
        pillar(renderer, left);
        if (h % 2u == 0u) {
            cobweb(renderer, left + 18, 42, 1);
        } else if (h % 5u == 1u) {
            cobweb(renderer, left - 1, 42, -1);
        }
        if (h % 4u == 1u) {
            chain(renderer, left + 46, 58 + (int)(h % 30u), 2.0f * sinf(time * 0.9f + (float)k));
        }
        /* A drip from the roof. */
        const float fall = fmodf(time * 0.6f + (float)(h % 100u) / 100.0f, 1.0f);
        fill_square(renderer, 0x8ab0e0, left + 30 + (int)(h % 80u), (int)(fall * fall * (float)(FLOOR_LINE - 2)), 1);
    }
    if (there) {
        /* The great arch behind the cage, with the Witch's mark over it. */
        const int mid = arch_x;
        arch(renderer, 0x6a5874, mid, 26, 74, 60, FLOOR_LINE);
        arch(renderer, 0x3c2e48, mid, 30, 70, 57, FLOOR_LINE);
        arch(renderer, 0x17101f, mid, 36, 62, 52, FLOOR_LINE);
        for (int i = -3; i <= 3; i++) {
            const int x = mid + i * 21, y = 34 + abs(i) * abs(i) * 4;
            skull_in_niche(renderer, x - 4, y - 8, i > 0);
        }
        for (int dy = -15; dy <= 15; dy++) {            /* her crescent moon, faintly green: a disc with another bitten out of it */
            for (int dx = -15; dx <= 15; dx++) {
                const int bx = dx - 7, by = dy + 4;
                if (dx * dx + dy * dy <= 15 * 15 && bx * bx + by * by > 13 * 13) {
                    fill_square(renderer, dx + dy < -8 ? 0x8cd85c : 0x4c8a3c, mid + dx, 66 + dy, 1);
                }
            }
        }
        chain(renderer, mid - 92, 80, 1.5f * sinf(time * 0.8f));
        chain(renderer, mid + 92, 66, 1.5f * sinf(time * 0.7f + 2.0f));
    }
    /* The vault's edge overhead. */
    block(renderer, 0x140e1e, 0, 0, view_w, 12);
    for (int k = camera / 26 - 1; k * 13 - camera / 2 < view_w + 13; k++) {
        const int x = k * 13 - camera / 2;
        const int drop = 3 + (int)(hash2(k, 2, 0x5bu) % 9u);
        for (int i = 0; i < drop; i++) {
            const int w = 9 - i * 9 / (drop + 1);
            fill_row(renderer, x + (9 - w) / 2, 12 + i, w, i == 0 ? 0x140e1e : 0x221a2e);
        }
    }
}

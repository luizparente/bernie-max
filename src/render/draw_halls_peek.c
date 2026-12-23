/*
 * draw_halls_peek.[ch] - The way into the Snow Queen's Halls (see draw_halls_peek.h).
 */
#include "render/draw_halls_peek.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/lighting.h"

#define INK        0x1c1640
#define GOLD_HI    0xfff0a0
#define GOLD       0xe6ae32
#define GOLD_DEEP  0x94601a
#define PEARL_HI   0xfbfbff
#define PEARL      0xd4d8f4
#define PEARL_SH   0x9c9cd0
#define PEARL_DEEP 0x6c6cac

static void rect(SDL_Renderer *renderer, uint32_t rgb, int x, int y, int w, int h)
{
    for (int dy = 0; dy < h; dy++) {
        fill_row(renderer, x, y + dy, w, rgb);
    }
}

/* A round tower of pearl ice, `half` wide either side of `cx` and `tall` to its eaves, under a slender crystal spire. */
static void tower(SDL_Renderer *renderer, int cx, int half, int tall, int spire, int floor_y)
{
    for (int dy = 0; dy < tall; dy++) {
        const int y = floor_y - 1 - dy;
        for (int dx = -half; dx <= half; dx++) {
            uint32_t colour = dx > half / 2 ? PEARL_HI : (dx > -half / 3 ? PEARL : (dx > -half + 1 ? PEARL_SH : PEARL_DEEP));
            if (dy % 11 == 10) {
                colour = dx > half / 2 ? PEARL : PEARL_DEEP;
            }
            if (abs(dx) == half) {
                colour = INK;
            }
            fill_square(renderer, colour, cx + dx, y, 1);
        }
    }
    for (int w = 0; w < 2; w++) {                                       /* two lit slit windows */
        const int y = floor_y - 1 - tall + 8 + w * 16;
        rect(renderer, INK, cx - 2, y - 1, 5, 9);
        rect(renderer, 0xfff0b0, cx - 1, y, 3, 8);
        rect(renderer, 0xf0a860, cx - 1, y + 5, 3, 3);
        fill_square(renderer, INK, cx - 1, y, 1);
        fill_square(renderer, INK, cx + 1, y, 1);
    }
    const int eaves = floor_y - 1 - tall;
    rect(renderer, INK, cx - half - 2, eaves - 2, 2 * half + 5, 4);
    rect(renderer, GOLD, cx - half - 1, eaves - 1, 2 * half + 3, 2);
    rect(renderer, GOLD_HI, cx, eaves - 1, half + 2, 1);
    for (int dy = 0; dy < spire; dy++) {
        const int w = (half + 1) * (spire - dy) / spire;
        const int y = eaves - 3 - dy;
        for (int dx = -w - 1; dx <= w + 1; dx++) {
            uint32_t colour = dx > 1 ? 0xe4faff : (dx >= 0 ? 0xa4e0fa : (dx > -w ? 0x64aee8 : 0x4476c0));
            if (abs(dx) == w + 1) {
                colour = INK;
            }
            fill_square(renderer, colour, cx + dx, y, 1);
        }
    }
    const int tip = eaves - 3 - spire;
    rect(renderer, INK, cx - 1, tip - 2, 3, 3);
    fill_square(renderer, GOLD_HI, cx, tip - 1, 1);
}

/* The gatehouse between the towers: a pointed gable with a snowflake, an arch of gold over two silver doors left ajar. */
static void front(SDL_Renderer *renderer, int cx, int floor_y)
{
    for (int dy = 0; dy < 80; dy++) {
        const int half = dy < 58 ? 24 : 24 - (dy - 58) * 24 / 22;
        const int y = floor_y - 1 - dy;
        for (int dx = -half; dx <= half; dx++) {
            uint32_t colour = dx > 8 ? PEARL : (dx > -10 ? PEARL_SH : PEARL_DEEP);
            if (dy % 9 == 8 || (dx + (dy / 9) * 6 + 240) % 13 == 0) {
                colour = dx > -10 ? PEARL_DEEP : 0x54549c;
            }
            if (abs(dx) >= half - 1) {
                colour = dy >= 58 ? (abs(dx) == half ? INK : (dx > 0 ? PEARL_HI : PEARL)) : colour;
            }
            fill_square(renderer, colour, cx + dx, y, 1);
        }
    }
    static const char *const k_flake[11] = {
        ".....W.....", "..W..W..W..", "...W.W.W...", "....WWW....", ".W.WWWWW.W.", "WWWWWGWWWWW", ".W.WWWWW.W.", "....WWW....", "...W.W.W...", "..W..W..W..", ".....W....."
    };
    for (int row = 0; row < 11; row++) {
        for (int col = 0; col < 11; col++) {
            if (k_flake[row][col] != '.') {
                fill_square(renderer, k_flake[row][col] == 'G' ? GOLD_HI : 0xffffff, cx - 5 + col, floor_y - 71 + row, 1);
            }
        }
    }
    for (int dy = 0; dy < 56; dy++) {                                    /* the arch and the doors, which the signpost stands beside */
        const int y = floor_y - 1 - dy;
        const int half = dy < 38 ? 18 : (int)lroundf(18.0f * sqrtf(1.0f - ((float)(dy - 38) / 18.0f) * ((float)(dy - 38) / 18.0f)));
        for (int dx = -half; dx <= half; dx++) {
            uint32_t colour;
            const bool rim = abs(dx) >= half - 2 || dy >= 54;
            if (rim) {
                colour = abs(dx) == half || dy == 55 ? INK : (dx > 0 ? ((dy / 4) % 2 ? GOLD_HI : GOLD) : GOLD_DEEP);
            } else if (abs(dx) <= 4) {                                  /* the gap: warm light and the hall's floor */
                colour = dy < 6 ? (dy % 2 ? 0xd8c8f4 : 0xfff6d0) : (abs(dx) <= 2 ? 0xfffbe0 : 0xffe4a0);
                if (dy > 36 && abs(dx) < 3 && (dy + dx) % 4 == 0) {
                    colour = 0xffffff;                                  /* a chandelier glimpsed */
                }
            } else {                                                    /* a leaf */
                colour = dx < 0 ? 0x7c90cc : 0xa4b8e8;
                if ((dx + dy / 2 + 100) % 13 < 2) {
                    colour = dx < 0 ? 0xa4b8e8 : 0xe4f0ff;
                }
                if (abs(dx) == 5) {
                    colour = INK;
                } else if (abs(dx) == 6) {
                    colour = dx < 0 ? PEARL_SH : PEARL_HI;
                } else if (dy == 3 || dy == 28 || dy == 40) {
                    colour = dx < 0 ? GOLD_DEEP : GOLD;
                }
            }
            fill_square(renderer, colour, cx + dx, y, 1);
        }
    }
    rect(renderer, GOLD_HI, cx - 8, floor_y - 34, 2, 4);                 /* the handles */
    rect(renderer, GOLD_HI, cx + 7, floor_y - 34, 2, 4);
}

/* The sign's own small capitals, 5 rows tall, so that the board is small enough to stand beside the doors and not before them: S N O W Q U E H A L and the apostrophe. The N and the W are wider than the
 * rest: three pixels made them an n and an H. */
static const char k_letters[] = "SNOWQUEHAL'";
static const char *const k_small[11][5] = {
    { "XXX", "X..", "XXX", "..X", "XXX" },
    { "X..X", "XX.X", "X.XX", "X..X", "X..X" },
    { "XXX", "X.X", "X.X", "X.X", "XXX" },
    { "X...X", "X...X", "X.X.X", "XX.XX", "X...X" },
    { ".X.", "X.X", "X.X", "XX.", ".XX" },
    { "X.X", "X.X", "X.X", "X.X", "XXX" },
    { "XXX", "X..", "XX.", "X..", "XXX" },
    { "X.X", "X.X", "XXX", "X.X", "X.X" },
    { ".X.", "X.X", "XXX", "X.X", "X.X" },
    { "X..", "X..", "X..", "X..", "XXX" },
    { "X", "X", ".", ".", "." },
};

static void small_word(SDL_Renderer *renderer, const char *word, int mid, int y)
{
    int width = -1;
    for (const char *c = word; *c != '\0'; c++) {
        width += (int)strlen(k_small[strchr(k_letters, *c) - k_letters][0]) + 1;
    }
    int x = mid - width / 2;
    for (const char *c = word; *c != '\0'; c++) {
        const char *const *glyph = k_small[strchr(k_letters, *c) - k_letters];
        for (int row = 0; row < 5; row++) {
            for (int col = 0; glyph[row][col] != '\0'; col++) {
                if (glyph[row][col] == 'X') {
                    fill_square(renderer, 0xffffff, x + col, y + row, 1);
                }
            }
        }
        x += (int)strlen(glyph[0]) + 1;
    }
}

/* The signpost: a small board on two silver posts, planted to the left of the doors, the stage's name in three lines. `mid` is the board's middle. */
static void sign(SDL_Renderer *renderer, int mid, int floor_y)
{
    const int w = 28;                                  /* a pixel of panel either side of the longest line */
    const int x0 = mid - w / 2;
    const int y = floor_y - 26;
    for (int side = 0; side < 2; side++) {
        const int px = side == 0 ? x0 + 4 : x0 + w - 8;
        rect(renderer, INK, px, y + 19, 4, floor_y - (y + 19));
        rect(renderer, 0x8c94c0, px + 1, y + 19, 2, floor_y - (y + 19));
        rect(renderer, PEARL_HI, px + 2, y + 19, 1, floor_y - (y + 19));
    }
    rect(renderer, INK, x0 - 2, y - 2, w + 4, 23);
    rect(renderer, GOLD, x0 - 1, y - 1, w + 2, 21);
    rect(renderer, GOLD_HI, x0 - 1, y - 1, w + 2, 1);
    rect(renderer, GOLD_DEEP, x0 - 1, y + 19, w + 2, 1);
    rect(renderer, 0x34347c, x0, y, w, 19);
    small_word(renderer, "SNOW", mid, y + 1);
    small_word(renderer, "QUEEN'S", mid, y + 7);
    small_word(renderer, "HALLS", mid, y + 13);
}

void draw_halls_peek(SDL_Renderer *renderer, const SpriteSheet *sheet, int left_x, int floor_y, float time)
{
    const int mid = left_x + HALLS_PEEK_WIDTH / 2;
    tower(renderer, mid - 30, 8, 48, 22, floor_y);
    tower(renderer, mid + 30, 8, 56, 24, floor_y);
    front(renderer, mid, floor_y);
    lighting_glow(renderer, &sheet->lighting, GLOW_WARM, mid, floor_y - 36, (int)(120.0f + 18.0f * sinf(time * 2.0f)));
    sign(renderer, left_x + 16, floor_y);
    static const struct { int dx, up; } k_glints[4] = { { -30, 76 }, { 31, 84 }, { 0, 76 }, { 18, 46 } };
    for (int i = 0; i < 4; i++) {
        if (fmodf(time * 0.7f + (float)i * 0.27f, 1.0f) < 0.25f) {
            const int x = mid + k_glints[i].dx, y = floor_y - k_glints[i].up;
            for (int k = -2; k <= 2; k++) {
                fill_square(renderer, 0xffffff, x + k, y, 1);
                fill_square(renderer, 0xffffff, x, y + k, 1);
            }
        }
    }
}

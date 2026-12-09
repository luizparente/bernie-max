/*
 * draw_cave_mouth.[ch] - The entrance of the Ember Caverns, past the finish pole of a forest level.
 */
#include "render/draw_cave_mouth.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"

#define MOUTH_COLS_AFTER_POLE 2     /* it begins this many tiles past the pole... */
#define MOUTH_WIDTH 64              /* ...and is this wide (px) */
#define MOUTH_HEIGHT 76
#define MOUTH_OUTLINE 0x1c120c
#define MOUTH_DARK    0x3c281c
#define MOUTH_BODY    0x5e4230
#define MOUTH_LIT     0x82604a
#define MOUTH_VOID    0x0a0504

/* A hash of two small numbers: the rock's grain, the same every frame. */
static unsigned grain(int x, int y)
{
    unsigned h = (unsigned)x * 73856093u ^ (unsigned)y * 19349663u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    return h ^ (h >> 15);
}

void draw_cave_mouth(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w,
                     float time)
{
    const int left = origin_x + (game->goal_col + MOUTH_COLS_AFTER_POLE) * TILE_SIZE;
    if (left > view_w + 8 || left + MOUTH_WIDTH < -8) {
        return;
    }
    const int floor_y = game->goal_row * TILE_SIZE;
    const float half = (float)MOUTH_WIDTH / 2.0f;
    const int mid = left + MOUTH_WIDTH / 2;

    /* A dull red breath over the snow in front of it, slow and uneven. */
    lighting_glow(renderer, &sheet->lighting, GLOW_LAVA, mid, floor_y - 14,
                  (int)(130.0f + 40.0f * sinf(time * 1.3f) + 15.0f * sinf(time * 3.7f)));

    /* The dome of rock: rows from the ground up, narrowing like a rounded hump. */
    for (int dy = 0; dy < MOUTH_HEIGHT; dy++) {
        const float v = (float)dy / (float)MOUTH_HEIGHT;                 /* 0 at the ground, 1 at the top */
        const float width = half * sqrtf(fmaxf(1.0f - v * v * 0.95f, 0.0f));
        const int x0 = mid - (int)width;
        const int x1 = mid + (int)width;
        for (int x = x0; x <= x1; x++) {
            const unsigned g = grain(x - left, dy);
            uint32_t colour = MOUTH_BODY;
            if (x - x0 < 3 || (g & 7) == 0) {
                colour = x < mid ? MOUTH_LIT : MOUTH_DARK;               /* lit from the upper left, shaded to the right */
            } else if (x1 - x < 3) {
                colour = MOUTH_DARK;
            } else if ((g & 15) == 5) {
                colour = MOUTH_LIT;
            }
            if (x == x0 || x == x1 || dy == (int)(MOUTH_HEIGHT * 0.97f)) {
                colour = MOUTH_OUTLINE;
            }
            fill_square(renderer, colour, x, floor_y - 1 - dy, 1);
        }
    }

    /* The mouth: a black arch, taller than wide, with a glow low down in it. */
    const int mouth_w = 15;
    const int mouth_h = 44;
    for (int dy = 0; dy < mouth_h; dy++) {
        const float v = (float)dy / (float)mouth_h;
        const int width = (int)((float)mouth_w * sqrtf(fmaxf(1.0f - v * v, 0.0f)));
        for (int x = mid - width; x <= mid + width; x++) {
            const bool ember = dy < 6 && (grain(x, dy) & 3) != 0;        /* the floor of it, faintly lit */
            fill_square(renderer, ember ? 0x3a1208 : MOUTH_VOID, x, floor_y - 1 - dy, 1);
        }
    }
    /* Fangs hanging from the top of the mouth, and stumps rising from its floor. */
    for (int i = -3; i <= 3; i++) {
        const int fang_len = 3 + (i & 1) * 3 + (3 - (i < 0 ? -i : i));
        const int top = floor_y - 1 - (int)((float)mouth_h * sqrtf(fmaxf(1.0f - ((float)(i * 4) / (float)mouth_w) *
                                                                        ((float)(i * 4) / (float)mouth_w), 0.0f)));
        for (int k = 0; k < fang_len; k++) {
            const int w = fang_len - k > 3 ? 2 : 1;
            fill_square(renderer, k < fang_len - 1 ? MOUTH_LIT : MOUTH_BODY, mid + i * 4 - w / 2, top + k + 1, w);
        }
    }
    for (int i = -2; i <= 2; i += 2) {
        const int h = 4 + (i == 0 ? 3 : 0);
        fill_square(renderer, MOUTH_DARK, mid + i * 4 - 1, floor_y - h, 3);
        fill_square(renderer, MOUTH_BODY, mid + i * 4, floor_y - h - 1, 1);
    }

    /* Two ember eyes deep in the dark, blinking now and then. */
    const float cycle = fmodf(time * 0.35f + (float)game->goal_col * 0.37f, 1.0f);
    if (cycle < 0.9f) {
        const int ey = floor_y - 24;
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
        fill_square(renderer, 0xff4a1e, mid - 6, ey, 2);
        fill_square(renderer, 0xff4a1e, mid + 4, ey, 2);
        fill_square(renderer, 0xffa050, mid - 6, ey, 1);
        fill_square(renderer, 0xffa050, mid + 4, ey, 1);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        lighting_glow(renderer, &sheet->lighting, GLOW_EMBER, mid - 5, ey, 70);
        lighting_glow(renderer, &sheet->lighting, GLOW_EMBER, mid + 5, ey, 70);
    }
}

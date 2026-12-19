/*
 * draw_mine_mouth.c - The way into Abandoned Mine (see draw_mine_mouth.h).
 */
#include "render/draw_mine_mouth.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/lighting.h"
#include "render/text.h"

#define OUTLINE   0x0a0d16
#define ROCK_DARK 0x222b3c
#define ROCK      0x3a465c
#define ROCK_LIT  0x67789a
#define SNOW      0xeef4fc
#define SNOW_SHADE 0xaabbd6
#define WOOD_DARK 0x3a2815
#define WOOD      0x6a4a2a
#define WOOD_LIT  0x946a3a
#define IRON      0x8a94a8
#define IRON_DARK 0x4a5368
#define VOID      0x04060a
#define AMBER     0xffb83a
#define AMBER_HOT 0xfff0a8
#define GOLD      0xe8c050
#define EYE       0xffb020

#define DOOR_HALF   14          /* the opening: this many px each side of the middle... */
#define DOOR_HEIGHT 52          /* ...and this tall */
#define POST_WIDTH  5

/* A hash of two small numbers: the rock's grain, the same every frame. */
static unsigned grain(int x, int y)
{
    unsigned h = (unsigned)x * 73856093u ^ (unsigned)y * 19349663u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    return h ^ (h >> 15);
}

/* The mountain the mouth is cut into: a hump of cold rock, lit on its right side, a cap of snow on top and drifts at its foot. */
static void mountain(SDL_Renderer *renderer, int mid, int floor_y)
{
    const float half = (float)MINE_MOUTH_WIDTH / 2.0f;
    for (int dy = 0; dy < MINE_MOUTH_HEIGHT; dy++) {
        const float v = (float)dy / (float)MINE_MOUTH_HEIGHT;                  /* 0 at the ground, 1 at the top */
        const float width = half * sqrtf(fmaxf(1.0f - v * v * 0.9f, 0.0f));
        const int x0 = mid - (int)width;
        const int x1 = mid + (int)width;
        for (int x = x0; x <= x1; x++) {
            const unsigned g = grain(x - mid, dy);
            uint32_t colour = ROCK;
            if (x1 - x < 3 || (g & 7) == 0) {
                colour = x > mid ? ROCK_LIT : ROCK_DARK;                        /* lit from the upper right, shaded on the left */
            } else if (x - x0 < 3) {
                colour = ROCK_DARK;
            } else if ((g & 15) == 5) {
                colour = ROCK_LIT;
            }
            if (dy > (int)((float)MINE_MOUTH_HEIGHT * 0.86f) - (int)(g & 3u) || (dy > 84 && (g & 31u) == 3u && x > mid - 10)) {
                colour = (g & 1u) != 0u ? SNOW : SNOW_SHADE;                    /* snow on the crown, and a patch or two lower down */
            }
            if (x == x0 || x == x1 || dy == (int)((float)MINE_MOUTH_HEIGHT * 0.97f)) {
                colour = OUTLINE;
            }
            fill_square(renderer, colour, x, floor_y - 1 - dy, 1);
        }
    }
    for (int x = mid - MINE_MOUTH_WIDTH / 2 + 2; x <= mid + MINE_MOUTH_WIDTH / 2 - 2; x++) {          /* the drifts along its foot */
        const int h = 2 + (int)(grain(x, 7) % 3u);
        fill_square(renderer, SNOW, x, floor_y - h, 1);
        fill_square(renderer, SNOW_SHADE, x, floor_y - h + 1, 1);
    }
}

/* A w x h box of one colour with its top left at (x, y). */
static void rect(SDL_Renderer *renderer, uint32_t rgb, int x, int y, int w, int h)
{
    for (int dy = 0; dy < h; dy++) {
        fill_row(renderer, x, y + dy, w, rgb);
    }
}

/* The timber frame: two posts and a lintel with braces at the corners, each lit on its right edge; the snow on the lintel; icicles under it. */
static void frame(SDL_Renderer *renderer, int mid, int floor_y)
{
    const int top = floor_y - DOOR_HEIGHT;
    for (int y = top; y < floor_y; y++) {                                       /* the opening itself: black, a little paler near the floor where the lamp reaches */
        for (int x = mid - DOOR_HALF; x <= mid + DOOR_HALF; x++) {
            const bool lit_floor = y > floor_y - 7 && (grain(x, y) & 3u) != 0u;
            fill_square(renderer, lit_floor ? 0x1c140c : VOID, x, y, 1);
        }
    }
    for (int side = -1; side <= 1; side += 2) {                                 /* the posts */
        const int px = side < 0 ? mid - DOOR_HALF - POST_WIDTH : mid + DOOR_HALF + 1;
        rect(renderer, OUTLINE, px - 1, top - 6, POST_WIDTH + 2, floor_y - top + 6);
        for (int y = top - 5; y < floor_y; y++) {
            for (int dx = 0; dx < POST_WIDTH; dx++) {
                fill_square(renderer, y % 11 == 0 ? WOOD_DARK : (dx == POST_WIDTH - 1 ? WOOD_LIT : (dx == 0 ? WOOD_DARK : WOOD)), px + dx, y, 1);     /* (a grain line now and then) */
            }
        }
    }
    const int lintel_x = mid - DOOR_HALF - POST_WIDTH - 2;
    const int lintel_w = (DOOR_HALF + POST_WIDTH + 2) * 2 + 1;
    rect(renderer, OUTLINE, lintel_x - 1, top - 7, lintel_w + 2, 7);            /* the lintel across the top, inked */
    rect(renderer, WOOD_LIT, lintel_x, top - 6, lintel_w, 1);
    rect(renderer, WOOD, lintel_x, top - 5, lintel_w, 3);
    rect(renderer, WOOD_DARK, lintel_x, top - 2, lintel_w, 1);
    for (int x = lintel_x; x < lintel_x + lintel_w; x++) {                      /* snow along the top of it */
        fill_square(renderer, SNOW, x, top - 8, 1);
        fill_square(renderer, (grain(x, 1) & 1u) != 0u ? SNOW : SNOW_SHADE, x, top - 7, 1);
    }
    for (int k = 0; k < 6; k++) {                                               /* the braces: a slope of timber in each top corner */
        rect(renderer, WOOD, mid - DOOR_HALF + k, top + 1 + k, 2, 1);
        rect(renderer, WOOD, mid + DOOR_HALF - k - 1, top + 1 + k, 2, 1);
    }
    for (int k = -2; k <= 2; k += 2) {                                          /* icicles under the lintel */
        const int len = 3 + (k == 0 ? 3 : 0) + (int)(grain(k, 3) % 2u);
        for (int y = 0; y < len; y++) {
            rect(renderer, y < len - 1 ? SNOW : SNOW_SHADE, mid + k * 4 - (len - y > 3 ? 1 : 0), top - 1 + y, len - y > 3 ? 2 : 1, 1);
        }
    }
}

/* The sign over the door: a board hung by two chains from the snow on the lintel, MINE in pale capitals, a pick and a shovel crossed under it. */
static void sign(SDL_Renderer *renderer, int mid, int floor_y)
{
    const int top = floor_y - DOOR_HEIGHT - 8;                                  /* the snow on the lintel */
    const int w = 34;
    const int y = top - 15;
    rect(renderer, IRON_DARK, mid - w / 2 + 4, y + 10, 1, top - y - 10);        /* the chains */
    rect(renderer, IRON_DARK, mid + w / 2 - 5, y + 10, 1, top - y - 10);
    rect(renderer, OUTLINE, mid - w / 2 - 1, y - 1, w + 2, 12);                 /* the board */
    rect(renderer, WOOD, mid - w / 2, y, w, 10);
    rect(renderer, WOOD_LIT, mid - w / 2, y, w, 1);
    rect(renderer, WOOD_DARK, mid - w / 2, y + 9, w, 1);
    const TextStyle style = text_style_plain(WOOD_DARK, 0xf3e2b0, 0xffffff);
    text_draw(renderer, "MINE", mid - text_width("MINE", 1) / 2, y + 2, 1, &style);
    for (int k = 0; k < 5; k++) {                                               /* a pick and a shovel crossed on the rock under it */
        fill_square(renderer, IRON, mid - 4 + k, top - 4 - k + 3, 1);
        fill_square(renderer, WOOD_LIT, mid + 4 - k, top - 4 - k + 3, 1);
    }
}

/* The rails coming out of the dark: two lines of iron on sleepers, running into the opening. */
static void rails(SDL_Renderer *renderer, int mid, int floor_y)
{
    const int x0 = mid - DOOR_HALF - 3;
    const int w = DOOR_HALF * 2 + 7;
    for (int x = x0; x < x0 + w; x++) {
        if ((x + 400) % 5 == 0) {
            rect(renderer, WOOD_DARK, x, floor_y - 3, 2, 3);                    /* a sleeper */
        }
    }
    rect(renderer, IRON, x0, floor_y - 3, w, 1);                                /* the near rail, lit on top... */
    rect(renderer, IRON_DARK, x0, floor_y - 2, w, 1);                           /* ...and its shade */
    rect(renderer, IRON, x0 + 2, floor_y - 6, w - 4, 1);                        /* the far rail, a little shorter (it is further in) */
}

void draw_mine_mouth(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    const int left = origin_x + (game->goal_col + MINE_MOUTH_COLS_AFTER_POLE) * TILE_SIZE;
    if (left > view_w + 8 || left + MINE_MOUTH_WIDTH < -8) {
        return;
    }
    const int floor_y = game->goal_row * TILE_SIZE;
    const int mid = left + MINE_MOUTH_WIDTH / 2;
    mountain(renderer, mid, floor_y);
    frame(renderer, mid, floor_y);
    sign(renderer, mid, floor_y);
    rails(renderer, mid, floor_y);

    /* A little gold in the rock: three flecks in a crack beside the door (the mine's only accent). */
    fill_square(renderer, GOLD, mid + 26, floor_y - 34, 1);
    fill_square(renderer, GOLD, mid + 27, floor_y - 33, 1);
    fill_square(renderer, GOLD, mid - 28, floor_y - 46, 1);

    /* The lamp on its hook under the lintel, and the warm pool it throws on the snow in front. */
    const float flicker = 0.9f + 0.08f * sinf(time * 9.0f) + 0.05f * sinf(time * 23.0f + 1.3f);
    const int lamp_x = mid + DOOR_HALF - 3;
    const int lamp_y = floor_y - DOOR_HEIGHT + 10;
    rect(renderer, IRON_DARK, lamp_x, lamp_y - 9, 1, 4);                        /* its chain from the lintel */
    rect(renderer, OUTLINE, lamp_x - 2, lamp_y - 5, 5, 7);
    rect(renderer, IRON, lamp_x - 1, lamp_y - 5, 3, 1);
    rect(renderer, AMBER, lamp_x - 1, lamp_y - 4, 3, 4);
    rect(renderer, AMBER_HOT, lamp_x, lamp_y - 3, 1, 2);
    rect(renderer, IRON, lamp_x - 1, lamp_y, 3, 1);
    lighting_glow(renderer, &sheet->lighting, GLOW_WARM, lamp_x, lamp_y - 2, (int)(130.0f * flicker));

    /* Two amber eyes deep in the dark (a coal gremlin's), blinking now and then. */
    const float cycle = fmodf(time * 0.33f + (float)game->goal_col * 0.37f, 1.0f);
    if (cycle < 0.9f) {
        const int ey = floor_y - 26;
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
        fill_square(renderer, EYE, mid - 8, ey, 2);
        fill_square(renderer, EYE, mid - 2, ey, 2);
        fill_square(renderer, AMBER_HOT, mid - 8, ey, 1);
        fill_square(renderer, AMBER_HOT, mid - 2, ey, 1);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        lighting_glow(renderer, &sheet->lighting, GLOW_WARM, mid - 5, ey, 56);
    }
}

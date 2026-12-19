/*
 * draw_wreck_slide_way.c - The start of Glacier Slide past the Icebound Wreck's pole (see draw_wreck_slide_way.h).
 */
#include "render/draw_wreck_slide_way.h"

#include <math.h>

#include "core/config.h"
#include "core/tuning.h"
#include "render/draw_sledge.h"
#include "render/draw_util.h"
#include "render/text.h"
#include "world/game_sledge_off.h"

#define OUTLINE    0x1a2440
#define SNOW       0xf4faff
#define SNOW_LIT   0xffffff
#define SNOW_SHADE 0xa8bede
#define SNOW_DEEP  0x7c94c0
#define WOOD       0x7a5230
#define WOOD_LIT   0xb08650
#define WOOD_DARK  0x3e2814
#define IRON       0x8a94a8
#define RED        0xc8323a

#define POST_DX    20           /* the trail-post stands this far past the pole's middle */
#define DRIFT_HALF 11
#define DRIFT_HIGH 6

static unsigned grain(int x, int y)
{
    unsigned h = (unsigned)x * 73856093u ^ (unsigned)y * 19349663u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    return h ^ (h >> 15);
}

static void rect(SDL_Renderer *renderer, uint32_t rgb, int x, int y, int w, int h)
{
    for (int dy = 0; dy < h; dy++) {
        fill_row(renderer, x, y + dy, w, rgb);
    }
}

/* The drift at the post's foot: a low heap, lit on its upper right, shaded on its left, inked. */
static void drift(SDL_Renderer *renderer, int mid, int floor_y)
{
    for (int dx = -DRIFT_HALF; dx <= DRIFT_HALF; dx++) {
        const float u = (float)dx / (float)DRIFT_HALF;
        const int h = (int)((float)DRIFT_HIGH * sqrtf(fmaxf(1.0f - u * u, 0.0f))) + 1;
        for (int dy = 0; dy < h; dy++) {
            const unsigned g = grain(dx, dy);
            uint32_t colour = dx > 0 ? SNOW : SNOW_SHADE;
            if (dy == h - 1) {
                colour = dx > -3 ? SNOW_LIT : SNOW;
            } else if ((g & 7u) == 1u) {
                colour = SNOW_DEEP;
            }
            if (dx == -DRIFT_HALF || dx == DRIFT_HALF) {
                colour = OUTLINE;
            }
            fill_square(renderer, colour, mid + dx, floor_y - 1 - dy, 1);
        }
    }
}

/* The trail-post: a timber with a board nailed across it that says SLIDE and a red rag tied to its tip that stirs in the wind. */
static void post(SDL_Renderer *renderer, int mid, int floor_y, float time)
{
    const int x = mid - 1;
    const int base = floor_y - 2;
    rect(renderer, OUTLINE, x - 1, base - 41, 5, 42);
    rect(renderer, WOOD, x, base - 40, 3, 41);
    rect(renderer, WOOD_LIT, x + 2, base - 40, 1, 41);
    rect(renderer, WOOD_DARK, x, base - 40, 1, 41);
    const int bw = 31;
    const int bx = x + 1 - bw / 2;
    const int by = base - 36;
    rect(renderer, OUTLINE, bx - 1, by - 1, bw + 2, 12);                       /* the board, inked */
    rect(renderer, WOOD, bx, by, bw, 10);
    rect(renderer, WOOD_LIT, bx, by, bw, 1);
    rect(renderer, WOOD_DARK, bx, by + 9, bw, 1);
    fill_square(renderer, IRON, bx + 2, by + 4, 1);                             /* the nails */
    fill_square(renderer, IRON, bx + bw - 3, by + 4, 1);
    const TextStyle style = text_style_plain(WOOD_DARK, 0xfff0c8, 0xffffff);
    text_draw(renderer, "SLIDE", bx + (bw - text_width("SLIDE", 1)) / 2, by + 2, 1, &style);
    rect(renderer, SNOW, x - 1, base - 43, 5, 2);                              /* snow on its tip */
    for (int k = 0; k < 5; k++) {                                               /* the rag, waving down the wind */
        const int sway = (int)lroundf(sinf(time * 6.0f - (float)k * 0.9f) * (float)(k + 1) * 0.5f);
        rect(renderer, RED, x + 3 + k, base - 43 + sway, 1, 3 - (k > 2 ? 1 : 0));
    }
}

/* Two grooves in the snow running off to the right from the sledge's nose: where it will go. */
static void grooves(SDL_Renderer *renderer, int from_x, int to_x, int floor_y)
{
    for (int x = from_x; x < to_x; x++) {
        if (((x + 400) & 3) != 3) {
            fill_square(renderer, SNOW_DEEP, x, floor_y - 1, 1);
            fill_square(renderer, SNOW_SHADE, x, floor_y - 2, 1);
        }
    }
}

void draw_wreck_slide_way(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const Fx *fx, int origin_x, int view_w, float time)
{
    const int pole_x = origin_x + (int)game_goal_x(game);
    const int floor_y = game->goal_row * TILE_SIZE;
    const int left = pole_x + SLIDE_WAY_LEFT_DX;
    if (left <= view_w + 8 && left + SLIDE_WAY_WIDTH >= -8) {
        const int parked_x = pole_x + (int)SLEDGE_OFF_PARKED_PX;
        grooves(renderer, parked_x + 20, left + SLIDE_WAY_WIDTH, floor_y);
        drift(renderer, pole_x + POST_DX, floor_y);
        post(renderer, pole_x + POST_DX, floor_y, time);
    }
    const Vec2 sledge = game_sledge_off_pos(game);
    const int cx = origin_x + (int)lroundf(sledge.x);
    if (cx < -SLEDGE_PICTURE_RADIUS || cx > view_w + SLEDGE_PICTURE_RADIUS) {
        return;
    }
    draw_sledge_at(renderer, sheet, fx, cx, (int)lroundf(sledge.y), game_sledge_off_aboard(game), game->claire.present, game_sledge_off_speed(game));
}

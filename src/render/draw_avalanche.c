/*
 * draw_avalanche.[ch] - Blizzard Pass's giant snowballs (see draw_avalanche.h).
 */
#include "render/draw_avalanche.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/shape_canvas.h"

#define BALL_R 15
#define BALL_BOX (BALL_R + 3)
#define OUTLINE 0x0b1130

static const uint32_t k_snow[4] = { 0xffffff, 0xdce9ff, 0xa5bde8, 0x6c84c0 };

/* The bone a ball carries at `index`: where it sits round the middle (radius px, angle) and what it is. */
static bool feature_at(float u, float v, int variant, uint32_t *rgb)
{
    /* (u, v) is the point turned back by the roll, px from the middle. A skull, a femur across, three ribs: placed by the ball's variant. */
    static const float k_at[4][3][3] = {
        { { 7.0f, 2.0f, 1.0f }, { -6.0f, -6.0f, 2.0f }, { 1.0f, 9.0f, 3.0f } },
        { { -7.0f, 3.0f, 1.0f }, { 5.0f, -7.0f, 3.0f }, { 4.0f, 8.0f, 2.0f } },
        { { 3.0f, -8.0f, 1.0f }, { -8.0f, -1.0f, 2.0f }, { 6.0f, 6.0f, 3.0f } },
        { { -3.0f, 8.0f, 1.0f }, { 8.0f, -2.0f, 2.0f }, { -5.0f, -7.0f, 3.0f } } };
    for (int i = 0; i < 3; i++) {
        const float dx = u - k_at[variant & 3][i][0];
        const float dy = v - k_at[variant & 3][i][1];
        const int kind = (int)k_at[variant & 3][i][2];
        if (kind == 1 && dx * dx + dy * dy <= 5.2f) {                                 /* a skull */
            *rgb = (dx > 0.0f && dy < 0.5f) ? 0xfaf5e4 : 0xe6e0cc;
            if ((dx < -0.2f && dx > -1.6f && dy > -1.2f && dy < 0.6f) || (dx > 0.2f && dx < 1.6f && dy > -1.2f && dy < 0.6f)) {
                *rgb = 0x14142a;                                                    /* sockets */
            }
            return true;
        }
        if (kind == 2 && fabsf(dy - dx * 0.25f) < 0.9f && fabsf(dx) < 5.0f) {         /* a femur */
            *rgb = dy < dx * 0.25f ? 0xfaf5e4 : 0xaeb2c4;
            return true;
        }
        if (kind == 3 && dx > -4.0f && dx < 4.0f && fabsf(dy) < 3.2f && ((int)floorf(dy + 8.0f) & 1) == 0 && fabsf(dy) < 3.0f) {    /* ribs */
            *rgb = dx > 0.0f ? 0xe6e0cc : 0xaeb2c4;
            return true;
        }
    }
    return false;
}

void draw_snowball_at(SDL_Renderer *renderer, int sx, int sy, float roll, bool bones, int variant, float burst)
{
    shape_begin(BALL_BOX);
    const float c = cosf(roll);
    const float s = sinf(roll);
    for (int iy = -BALL_R; iy <= BALL_R; iy++) {
        for (int ix = -BALL_R; ix <= BALL_R; ix++) {
            const float dx = (float)ix + 0.5f;
            const float dy = (float)iy + 0.5f;
            const float d2 = dx * dx + dy * dy;
            if (d2 > (float)(BALL_R * BALL_R)) {
                continue;
            }
            if (burst > 0.0f && hash2((ix + BALL_R) / 4, (iy + BALL_R) / 4, 0xb0a5u) % 100u < (uint32_t)(burst * 115.0f)) {
                continue;                                                           /* the ball is falling to pieces: whole 4 px chunks drop away */
            }
            const float z = sqrtf((float)(BALL_R * BALL_R) - d2);
            const float light = (dx * 0.5f - dy * 0.55f + z * 0.67f) / (float)BALL_R;           /* the light from the upper right */
            const float u = dx * c + dy * s;
            const float v = -dx * s + dy * c;
            uint32_t rgb;
            if (bones && feature_at(u, v, variant, &rgb)) {
                shape_set(ix, iy, (int)rgb, 0, 1);
                continue;
            }
            int level = clampi((int)((1.0f - light) * 3.6f), 0, 3);
            const uint32_t h = hash2((int)floorf(u / 2.0f), (int)floorf(v / 2.0f), 0x5a0cu + (uint32_t)variant);
            if (h % 8u == 0) {
                level = mini(level + 1, 3);                                         /* packed lumps: darker patches that turn with it */
            } else if (h % 13u == 0) {
                level = clampi(level - 1, 0, 3);
            }
            shape_set(ix, iy, (int)k_snow[level], 1, 0);
        }
    }
    shape_end(renderer, sx, sy, OUTLINE, 90);
}

void draw_avalanche(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_SNOWBALLS; i++) {
        const Snowball *ball = &game->pass.avalanche.items[i];
        if (!ball->active || ball->state == SNOWBALL_WARNING) {
            continue;
        }
        const int sx = origin_x + to_pixel(ball->pos.x);
        if (sx < -BALL_BOX - 2 || sx > view_w + BALL_BOX + 2) {
            continue;
        }
        const float burst = ball->state == SNOWBALL_BURSTING ? clampf(ball->timer / AVALANCHE_BURST_TIME, 0.0f, 1.0f) : 0.0f;
        draw_snowball_at(renderer, sx, to_pixel(ball->pos.y), ball->roll, ball->bones, ball->variant, burst);
    }
}

void draw_avalanche_warning(SDL_Renderer *renderer, const Game *game, int view_w)
{
    const float warning = avalanche_warning(&game->pass.avalanche);
    if (warning <= 0.0f) {
        return;
    }
    const int reach = 6 + (int)(warning * 30.0f);                                   /* the shadow grows in from the edge, in dithered steps */
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int step = 0; step < reach; step += 2) {
        const float depth = 1.0f - (float)step / (float)reach;
        const int alpha = (int)(depth * depth * warning * 150.0f);
        if (alpha <= 0) {
            continue;
        }
        SDL_SetRenderDrawColor(renderer, 4, 8, 24, (Uint8)alpha);
        const SDL_Rect strip = { view_w - step - 2, 0, 2, SCREEN_H };
        SDL_RenderFillRect(renderer, &strip);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

/*
 * draw_kettle_wisps.[ch] - The Hot Springs' Kettle Wisps (see draw_kettle_wisps.h).
 */
#include "render/draw_kettle_wisps.h"

#include <math.h>

#include "core/mathutil.h"
#include "npc/freeze.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/hot_puff.h"
#include "render/kettle_wisp_art.h"
#include "render/shape_canvas.h"
#include "render/tumble.h"

#define OUTLINE     0x0e1622
#define RIM         40
#define MID_UP      16          /* the box's middle is this far above the underside of its body */
#define DROP        5           /* the art hangs this much lower than it is drawn, so the belly is the body's box */
#define LIP_AHEAD   19          /* the spout's lip from its middle... */
#define LIP_UP      19          /* ...and from the underside */

static int frame_of(const KettleWisp *wisp)
{
    switch (wisp->state) {
    case WISP_WHISTLING:
        return WISP_WHISTLE0 + (int)clampf(wisp->timer / WISP_WHISTLE_TIME * 3.0f, 0.0f, 2.0f);
    case WISP_BURSTING:
        return WISP_BURST0 + (int)clampf(wisp->timer / WISP_BURST_TIME * 5.0f, 0.0f, 4.0f);
    case WISP_FLUNG:
        return wisp->timer < 0.12f ? WISP_HURT0 : WISP_HURT1;
    case WISP_DRIFTING:
    default:
        return WISP_DRIFT0 + (int)(wisp->timer * 7.0f) % 6;
    }
}

void draw_kettle_wisp_at(SDL_Renderer *renderer, const KettleWisp *wisp, int sx, int sy)
{
    const float frozen = freeze_amount(wisp->frozen);
    const SDL_Rect box = { sx - WISP_RADIUS, sy - MID_UP - WISP_RADIUS, 2 * WISP_RADIUS + 1, 2 * WISP_RADIUS + 1 };
    if (frozen > 0.0f) {
        frost_begin(box.x, box.y, frozen, wisp->walk_distance);
    }
    const int shake = wisp->state == WISP_WHISTLING && ((int)floorf(wisp->timer * 30.0f) & 1) ? 1 : 0;   /* it rattles as it comes to the boil */
    shape_begin(WISP_RADIUS);
    hot_frame_stamp(&k_kettle_wisp_frames[wisp->facing < 0 ? 1 : 0][frame_of(wisp)], k_kettle_wisp_keys, MID_UP, shake, DROP);
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, RIM);
    if (frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, frozen, (uint32_t)wisp->variant, wisp->walk_distance);
    }
}

void draw_kettle_wisps(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_WISPS; i++) {
        const KettleWisp *wisp = &game->hotsprings.wisps.items[i];
        if (!wisp->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(wisp->body.pos.x + wisp->body.size.x / 2.0f);
        if (sx < -WISP_RADIUS - 2 || sx > view_w + WISP_RADIUS + 2) {
            continue;
        }
        if (wisp->state == WISP_FLUNG) {
            tumble_begin(sx, to_pixel(wisp->body.pos.y + wisp->body.size.y / 2.0f), tumble_quarters(wisp->timer, wisp->body.vel.x));
        }
        draw_kettle_wisp_at(renderer, wisp, sx, to_pixel(wisp->body.pos.y + wisp->body.size.y));
        tumble_end();
    }
}

/* The cone: puffs marching out from the lip, growing and spreading as they go, over a bright hot jet at the root. `progress` 0..1 through the burst. */
static void cone(SDL_Renderer *renderer, int x, int y, int dir, float progress, float time)
{
    static const HotPuffTones k_under = { 0xd8c0dc, 0xa890c0, 0x74649c, 228 };
    const float reach = WISP_CONE_PX * clampf(progress * 2.2f, 0.25f, 1.0f);
    const float thin = progress < 0.7f ? 1.0f : 1.0f - (progress - 0.7f) * 2.4f;
    for (int pass = 0; pass < 2; pass++) {                               /* the shadowed billows first, the lit ones inside them */
        for (int i = 21; i >= 0; i--) {                                  /* far first, so the near ones lie over them */
            const float t = fmodf((float)i / 22.0f + time * 0.9f, 1.0f);
            const float d = 3.0f + t * reach;
            const float side = sinf((float)i * 2.4f) * d * 0.24f;        /* the cone's half angle */
            const int px = x + dir * (int)lroundf(d);
            const int py = y + (int)lroundf(side - d * 0.06f);
            const float r = 2.6f + d * 0.17f;
            if (pass == 0) {
                hot_puff(renderer, px - dir, py + 2, r + 1.0f, 0.9f, (1.0f - 0.35f * t) * thin, &k_under, (uint32_t)(i * 13 + 3));
            } else {
                hot_puff(renderer, px, py - 1, r - 0.6f, 0.9f, (1.0f - 0.4f * t) * thin, &k_hot_steam, (uint32_t)(i * 13 + 3));
            }
        }
    }
    for (int i = 2; i < (int)(reach * 0.45f); i++) {                     /* the jet at the root: hot streaks, not a flat bar */
        const int wob = (int)lroundf(sinf((float)i * 0.7f - time * 30.0f) * (float)i * 0.05f);
        const int px = x + dir * i;
        if (((i + (int)(time * 30.0f)) % 4) != 0) {
            fill_square(renderer, 0xffffff, px, y + wob, 1);
        }
        if (((i + (int)(time * 30.0f)) % 3) == 0) {
            fill_square(renderer, 0xffd9a0, px, y + 1 + wob + i / 9, 1);
            fill_square(renderer, 0xfff0d8, px, y - 1 + wob - i / 9, 1);
        }
    }
}

void draw_kettle_wisp_steam(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_WISPS; i++) {
        const KettleWisp *wisp = &game->hotsprings.wisps.items[i];
        if (!wisp->active || wisp->state == WISP_FLUNG || wisp->frozen > 0.0f) {
            continue;
        }
        const int sx = origin_x + to_pixel(wisp->body.pos.x + wisp->body.size.x / 2.0f);
        if (sx < -(int)WISP_CONE_PX - 40 || sx > view_w + (int)WISP_CONE_PX + 40) {
            continue;
        }
        const int sy = to_pixel(wisp->body.pos.y + wisp->body.size.y);
        for (int k = 0; k < 6; k++) {                                    /* the wisp it floats on: a tail curling down and back */
            const float t = fmodf((float)k / 6.0f + time * 0.7f, 1.0f);
            const int x = sx - wisp->facing * (int)lroundf(3.0f + t * 12.0f) + (int)lroundf(sinf(t * 7.0f + time * 3.0f) * 3.0f);
            hot_puff(renderer, x, sy + 4 + (int)(t * 13.0f), 4.5f - 2.5f * t, 0.75f, 0.85f * (1.0f - t * 0.8f), &k_hot_steam, (uint32_t)(k + 31));
        }
        if (wisp->state == WISP_BURSTING) {
            cone(renderer, sx + wisp->facing * (LIP_AHEAD + 2), sy - LIP_UP + 1, wisp->facing, clampf(wisp->timer / WISP_BURST_TIME, 0.0f, 1.0f), time);
        } else if (wisp->state == WISP_WHISTLING) {                      /* the whistle: little sharp puffs popping from the lip */
            for (int k = 0; k < 3; k++) {
                const float t = fmodf(time * 3.0f + (float)k * 0.33f, 1.0f);
                hot_puff(renderer, sx + wisp->facing * (LIP_AHEAD + 2 + (int)(t * 5.0f)), sy - LIP_UP - 1 - (int)(t * 11.0f), 1.5f + 2.0f * t, 1.0f, 1.0f - t * 0.7f, &k_hot_steam,
                         (uint32_t)(k + 5));
            }
        }
    }
}

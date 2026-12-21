/*
 * draw_troopers.[ch] - Arctic Falls' Frost Penguin Troopers (see draw_troopers.h).
 */
#include "render/draw_troopers.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/shape_art.h"
#include "render/trooper_art.h"
#include "render/shape_canvas.h"
#include "render/tumble.h"

#define OUTLINE   0x0a1020
#define MID_UP    10            /* the box's middle is this far above the feet */
#define STAR      0xffe36a
#define X0        (-TROOPER_ART_MID)
#define UP_TOP    TROOPER_ART_H

/* Three stars circling its helmet while it is dizzy. */
static void stars(float spin, int sway)
{
    for (int k = 0; k < 3; k++) {
        const float a = spin + (float)k * 2.0943951f;
        const int x = sway + (int)lroundf(cosf(a) * 7.0f);
        const int up = TROOPER_ART_H - 1 + (int)lroundf(sinf(a) * 2.0f);
        shape_art_dot(MID_UP, 1, x, up, STAR, 0, 9);
        shape_art_dot(MID_UP, 1, x + 1, up, STAR, 0, 9);
    }
}

void draw_trooper_at(SDL_Renderer *renderer, const Trooper *trooper, int sx, int sy)
{
    const TrooperPose pose = trooper_pose(trooper);
    const int dir = trooper->facing;
    const SDL_Rect box = { sx - TROOPER_RADIUS, sy - MID_UP - TROOPER_RADIUS, 2 * TROOPER_RADIUS + 1, 2 * TROOPER_RADIUS + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, trooper->walk_distance);
    }
    shape_begin(TROOPER_RADIUS);
    const ShapeArt *frame = &art_trooper_stand_a;
    int shake = 0;                                                                  /* whole pixels only: nothing is ever stretched */
    if (pose.sliding) {
        frame = &art_trooper_slide;
    } else if (trooper->state == TROOPER_LEANING) {
        frame = &art_trooper_brace;
        shake = ((int)floorf(trooper->timer * 30.0f) & 1) ? 1 : 0;                  /* it shudders, winding up */
    } else if (trooper->state == TROOPER_DIZZY) {
        frame = &art_trooper_dizzy;
        shake = (int)lroundf(sinf(trooper->timer * 9.0f));
    } else if (pose.legs < 0.0f) {
        frame = &art_trooper_stand_b;
    }
    shape_art_stamp(frame, k_trooper_keys, MID_UP, dir, X0 + shake, UP_TOP, 0.0f, 0, 0);
    if (trooper->state == TROOPER_DIZZY) {
        stars(trooper->timer * 6.0f, shake);
    }
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, 46);
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, (uint32_t)trooper->variant, trooper->walk_distance);
    }
}

void draw_troopers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_TROOPERS; i++) {
        const Trooper *trooper = &game->falls.troopers.items[i];
        if (!trooper->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(trooper->body.pos.x + trooper->body.size.x / 2.0f);
        if (sx < -TROOPER_RADIUS - 2 || sx > view_w + TROOPER_RADIUS + 2) {
            continue;
        }
        if (trooper->state == TROOPER_FLUNG) {
            tumble_begin(sx, to_pixel(trooper->body.pos.y + trooper->body.size.y / 2.0f), tumble_quarters(trooper->timer, trooper->body.vel.x));
        }
        draw_trooper_at(renderer, trooper, sx, to_pixel(trooper->body.pos.y + trooper->body.size.y));
        tumble_end();
    }
}

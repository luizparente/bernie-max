/*
 * draw_walruses.[ch] - Arctic Falls' Walrus Bruisers (see draw_walruses.h).
 */
#include "render/draw_walruses.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/shape_art.h"
#include "render/walrus_art.h"
#include "render/shape_canvas.h"
#include "render/tumble.h"

#define OUTLINE  0x160c0c
#define MID_UP   14             /* the box's middle is this far above the feet */
#define STAR     0xffe36a
#define X0       (-WALRUS_ART_MID)
#define UP_TOP   WALRUS_ART_H
#define SLAM_FRAME_SECONDS 0.35f    /* after the slam it lies pressed to the ice this long before it gets up */

/* Three stars circling its head while it reels. */
static void stars(float spin)
{
    for (int k = 0; k < 3; k++) {
        const float a = spin + (float)k * 2.0943951f;
        const int x = 14 + (int)lroundf(cosf(a) * 9.0f);
        const int up = 21 + (int)lroundf(sinf(a) * 2.0f);
        shape_art_dot(MID_UP, 1, x, up, STAR, 0, 9);
        shape_art_dot(MID_UP, 1, x + 1, up, STAR, 0, 9);
    }
}

void draw_walrus_at(SDL_Renderer *renderer, const Walrus *walrus, int sx, int sy)
{
    const WalrusPose pose = walrus_pose(walrus);
    const int dir = walrus->facing;
    const SDL_Rect box = { sx - WALRUS_RADIUS, sy - MID_UP - WALRUS_RADIUS, 2 * WALRUS_RADIUS + 1, 2 * WALRUS_RADIUS + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, walrus->walk_distance);
    }
    shape_begin(WALRUS_RADIUS);
    const ShapeArt *frame = pose.legs >= 0.0f ? &art_walrus_plod_a : &art_walrus_plod_b;
    if (walrus->state == WALRUS_REARING) {
        frame = &art_walrus_rear;
    } else if (walrus->state == WALRUS_SLAMMING || (walrus->state == WALRUS_RECOVERING && walrus->timer < SLAM_FRAME_SECONDS)) {
        frame = &art_walrus_slam;
    } else if (walrus->state == WALRUS_STUNNED) {
        frame = &art_walrus_stun;
    }
    shape_art_stamp(frame, walrus->variant == 0 ? k_walrus_keys_0 : k_walrus_keys_1, MID_UP, dir, X0, UP_TOP, 0.0f, 0, 0);
    if (walrus->state == WALRUS_STUNNED) {
        stars(walrus->timer * 6.0f);
    }
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, 46);
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, (uint32_t)walrus->variant, walrus->walk_distance);
    }
}

void draw_walruses(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_WALRUSES; i++) {
        const Walrus *walrus = &game->falls.walruses.items[i];
        if (!walrus->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(walrus->body.pos.x + walrus->body.size.x / 2.0f);
        if (sx < -WALRUS_RADIUS - 2 || sx > view_w + WALRUS_RADIUS + 2) {
            continue;
        }
        if (walrus->state == WALRUS_FLUNG) {
            tumble_begin(sx, to_pixel(walrus->body.pos.y + walrus->body.size.y / 2.0f), tumble_quarters(walrus->timer, walrus->body.vel.x));
        }
        draw_walrus_at(renderer, walrus, sx, to_pixel(walrus->body.pos.y + walrus->body.size.y));
        tumble_end();
    }
}

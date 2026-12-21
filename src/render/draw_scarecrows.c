/*
 * draw_scarecrows.[ch] - Reindeer Stables' Straw Scarecrows (see draw_scarecrows.h).
 */
#include "render/draw_scarecrows.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/scarecrow_art.h"
#include "render/shape_art.h"
#include "render/shape_canvas.h"
#include "render/tumble.h"

#define OUTLINE    0x1c0e0a
#define MID_UP     17           /* the box's middle is this far above the feet */
#define X0         (-22)        /* the art's first column is this far behind the middle (its body is centred on column 22) */
#define STRAW      0xe8c050
#define STRAW_LIT  0xfff0a0

typedef enum Frame { FRAME_FRONT_A, FRAME_FRONT_B, FRAME_FRONT_P, FRAME_LIFT, FRAME_COCK, FRAME_HALF, FRAME_THRUST, FRAME_COUNT } Frame;

static const ShapeArt *const k_frames[FRAME_COUNT] = {
    &art_scarecrow_front_a, &art_scarecrow_front_b, &art_scarecrow_front_p, &art_scarecrow_lift, &art_scarecrow_cock, &art_scarecrow_half, &art_scarecrow_thrust
};

static const WreckKey *keys_of(int variant)
{
    switch (variant % SCARECROW_VARIANTS) {
    case 1:
        return k_scarecrow_keys_1;
    case 2:
        return k_scarecrow_keys_2;
    default:
        return k_scarecrow_keys_0;
    }
}

/* Which picture the pose is: the fork's five holds, the shuffle's two steps and the planted stance between them. */
static Frame frame_of(const ScarecrowPose *pose)
{
    if (pose->raise >= 0.75f) {
        return FRAME_COCK;
    }
    if (pose->raise >= 0.25f) {
        return FRAME_LIFT;
    }
    if (pose->raise <= -0.75f) {
        return FRAME_THRUST;
    }
    if (pose->raise <= -0.25f) {
        return FRAME_HALF;
    }
    return pose->stride > 0.33f ? FRAME_FRONT_A : (pose->stride < -0.33f ? FRAME_FRONT_B : FRAME_FRONT_P);
}

void draw_scarecrow_at(SDL_Renderer *renderer, const Scarecrow *scarecrow, int sx, int sy)
{
    const ScarecrowPose pose = scarecrow_pose(scarecrow);
    const int dir = scarecrow->facing;
    const SDL_Rect box = { sx - SCARECROW_RADIUS, sy - MID_UP - SCARECROW_RADIUS, 2 * SCARECROW_RADIUS + 1, 2 * SCARECROW_RADIUS + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, scarecrow->walk_distance);
    }
    const Frame frame = frame_of(&pose);
    const ShapeArt *art = k_frames[frame];
    shape_begin(SCARECROW_RADIUS);
    shape_art_stamp(art, keys_of(scarecrow->variant), MID_UP, dir, X0, art->height, 0.0f, 0, 0);
    if (pose.glint > 0.0f) {                                                              /* the tines flash: a four-point star on the tips while the fork is raised */
        const int tx = X0 + k_scarecrow_tip_x[frame];
        const int tu = art->height - k_scarecrow_tip_y[frame];
        const int reach = pose.glint > 0.6f ? 3 : 2;
        for (int k = -reach; k <= reach; k++) {
            shape_art_dot(MID_UP, dir, tx + k, tu, k == 0 ? 0xffffff : 0xdce6f6, 0, 0);
            shape_art_dot(MID_UP, dir, tx, tu + k, k == 0 ? 0xffffff : 0xdce6f6, 0, 0);
        }
    }
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, 50);
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, 17u, scarecrow->walk_distance);
    } else if (scarecrow->state == SCARECROW_SHUFFLING) {                                 /* loose straw streams off it behind: a few strands drifting back and down */
        for (int k = 0; k < 4; k++) {
            const float phase = fmodf(scarecrow->walk_distance * 0.7f + (float)k * 5.3f, 16.0f);
            const int px = sx - dir * (5 + (int)phase);
            const int py = sy - 18 + (int)(phase * 0.55f) + (k % 2) * 3;
            fill_square(renderer, k % 2 ? STRAW_LIT : STRAW, px, py, 1);
        }
    }
}

void draw_scarecrows(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_SCARECROWS; i++) {
        const Scarecrow *scarecrow = &game->stables.scarecrows.items[i];
        if (!scarecrow->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(scarecrow->body.pos.x + scarecrow->body.size.x / 2.0f);
        if (sx < -SCARECROW_RADIUS - 2 || sx > view_w + SCARECROW_RADIUS + 2) {
            continue;
        }
        const int sy = to_pixel(scarecrow->body.pos.y + scarecrow->body.size.y);
        if (scarecrow->state == SCARECROW_FLUNG) {
            tumble_begin(sx, to_pixel(scarecrow->body.pos.y + scarecrow->body.size.y / 2.0f), tumble_quarters(scarecrow->timer, scarecrow->body.vel.x));
        }
        draw_scarecrow_at(renderer, scarecrow, sx, sy);
        tumble_end();
    }
}

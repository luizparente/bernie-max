/*
 * draw_brutes.[ch] - Reindeer Stables' Stable Hand Brutes (see draw_brutes.h).
 */
#include "render/draw_brutes.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/brute_art.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/shape_art.h"
#include "render/shape_canvas.h"
#include "render/tumble.h"

#define OUTLINE    0x1c0e0a
#define MID_UP     20           /* the box's middle is this far above the feet */
#define X0         (-22)        /* the art's first column is this far behind the middle (its body is centred on column 22) */
#define DEG_TO_RAD 0.0174533f
#define CHAIN_LEN  15.0f
#define IRON_LIT   0xdce6f6
#define IRON_MID   0xa0acc4
#define IRON_DARK  0x6e7a94

static int s_dir = 1;            /* the facing of the brute being painted (the chain is drawn dot by dot in its frame) */

typedef enum Frame { FRAME_PLOD_A, FRAME_PLOD_B, FRAME_WINDUP, FRAME_SWING, FRAME_RECOVER } Frame;

static const ShapeArt *frame_art(Frame frame)
{
    switch (frame) {
    case FRAME_PLOD_B:
        return &art_brute_plod_b;
    case FRAME_WINDUP:
        return &art_brute_windup;
    case FRAME_SWING:
        return &art_brute_swing;
    case FRAME_RECOVER:
        return &art_brute_recover;
    case FRAME_PLOD_A:
    default:
        return &art_brute_plod_a;
    }
}

/* One iron link: a 2 x 2 dot, lit on its upper right. */
static void link_at(int x, int up, int index)
{
    shape_art_dot(MID_UP, s_dir, x, up, index % 2 ? IRON_DARK : IRON_MID, 0, 0);
    shape_art_dot(MID_UP, s_dir, x + 1, up, IRON_LIT, 0, 0);
    shape_art_dot(MID_UP, s_dir, x, up - 1, IRON_DARK, 0, 0);
    shape_art_dot(MID_UP, s_dir, x + 1, up - 1, IRON_MID, 0, 0);
}

/* The chain from the fist (x, up) out at `angle` degrees (0 ahead, 90 up, -90 down) and the hay hook at its end: a shank and a curl, as heavy iron as the dot sizes allow. Nothing goes under the floor line. */
static void chain_and_hook(int hand_x, int hand_up, float angle, float length, float ghost)
{
    const float c = cosf(angle * DEG_TO_RAD);
    const float s = sinf(angle * DEG_TO_RAD);
    const int links = (int)(length / 2.6f);
    for (int k = 1; k <= links; k++) {
        const float d = 2.6f * (float)k;
        const int up = hand_up + (int)lroundf(s * d);
        if (up >= 1) {
            link_at(hand_x + (int)lroundf(c * d), up, k);
        }
    }
    const float px = (float)hand_x + c * length;
    const float py = (float)hand_up + s * length;
    for (int k = 0; k <= 5; k++) {                                                    /* the shank */
        const int up = (int)lroundf(py + s * (float)k);
        if (up >= 1) {
            shape_art_dot(MID_UP, s_dir, (int)lroundf(px + c * (float)k), up, k == 5 ? IRON_LIT : IRON_MID, 0, 0);
            shape_art_dot(MID_UP, s_dir, (int)lroundf(px + c * (float)k) + 1, up, IRON_DARK, 0, 0);
        }
    }
    const float ex = px + c * 5.0f;
    const float ey = py + s * 5.0f;
    const float nx = s;                                                               /* the curl turns forward (ahead of the chain's direction) */
    const float ny = -c;
    for (int k = 1; k <= 4; k++) {
        const int up = (int)lroundf(ey + ny * (float)k - s * (float)(k > 2 ? k - 2 : 0));
        if (up >= 1) {
            shape_art_dot(MID_UP, s_dir, (int)lroundf(ex + nx * (float)k - c * (float)(k > 2 ? k - 2 : 0)), up, k == 4 ? IRON_LIT : IRON_MID, 0, 0);
        }
    }
    (void)ghost;
}

void draw_brute_at(SDL_Renderer *renderer, const Brute *brute, int sx, int sy)
{
    const BrutePose pose = brute_pose(brute);
    const int dir = brute->facing;
    const SDL_Rect box = { sx - BRUTE_RADIUS, sy - MID_UP - BRUTE_RADIUS, 2 * BRUTE_RADIUS + 1, 2 * BRUTE_RADIUS + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, brute->walk_distance);
    }
    Frame frame = pose.stride >= 0.0f ? FRAME_PLOD_A : FRAME_PLOD_B;
    if (pose.swing >= 0.0f) {
        frame = FRAME_SWING;
    } else if (pose.whirl > 0.05f) {
        frame = FRAME_WINDUP;
    } else if (brute->state == BRUTE_RECOVERING) {
        frame = FRAME_RECOVER;
    }
    const ShapeArt *art = frame_art(frame);
    const int lean = pose.flinch > 0.0f ? -(int)lroundf(pose.flinch * 2.0f) : 0;                 /* rocked back by a blow */
    s_dir = dir;
    shape_begin(BRUTE_RADIUS);
    shape_art_stamp(art, k_brute_keys, MID_UP, dir, X0, art->height, (float)lean, 0, 0);
    const int hand_x = X0 + k_brute_hand_x[frame];
    const int hand_up = k_brute_hand_up[frame];
    switch (frame) {
    case FRAME_WINDUP:                                                                            /* the hook swings side to side above its head, faster and faster: a blur of ghosts */
        for (int ghost = 1; ghost >= 0; ghost--) {
            const float t = brute->timer * 22.0f - (float)ghost * 0.9f;
            chain_and_hook(hand_x, hand_up, 90.0f + 62.0f * sinf(t) * pose.whirl, CHAIN_LEN + 2.0f, (float)ghost);
        }
        break;
    case FRAME_SWING:                                                                             /* over the top to the floor in front */
        chain_and_hook(hand_x, hand_up, 118.0f - 200.0f * pose.swing, CHAIN_LEN + 2.0f, 0.0f);
        break;
    case FRAME_RECOVER:
        chain_and_hook(hand_x, hand_up, -78.0f, (float)hand_up - 1.0f, 0.0f);                    /* dragging on the floor */
        break;
    default:
        chain_and_hook(hand_x, hand_up, -86.0f + 10.0f * sinf(brute->walk_distance * 0.35f), (float)hand_up - 1.0f, 0.0f);     /* hanging, swaying, dragging its hook */
        break;
    }
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, 50);
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, 29u, brute->walk_distance);
    }
}

void draw_brutes(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_BRUTES; i++) {
        const Brute *brute = &game->stables.brutes.items[i];
        if (!brute->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(brute->body.pos.x + brute->body.size.x / 2.0f);
        if (sx < -BRUTE_RADIUS - 2 || sx > view_w + BRUTE_RADIUS + 2) {
            continue;
        }
        const int sy = to_pixel(brute->body.pos.y + brute->body.size.y);
        if (brute->state == BRUTE_FLUNG) {
            tumble_begin(sx, to_pixel(brute->body.pos.y + brute->body.size.y / 2.0f), tumble_quarters(brute->timer, brute->body.vel.x));
        }
        draw_brute_at(renderer, brute, sx, sy);
        tumble_end();
    }
}

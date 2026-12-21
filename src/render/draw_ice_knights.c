/*
 * draw_ice_knights.[ch] - The Snow Fort's Ice Knights (see draw_ice_knights.h).
 */
#include "render/draw_ice_knights.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/knight_art.h"
#include "render/shape_art.h"
#include "render/shape_canvas.h"
#include "render/tumble.h"

#define OUTLINE       0x141830
#define MID_UP        17        /* the box's middle is this far above the feet */
#define X0            (-26)     /* where the art's first column is, px ahead of the middle */
#define UP_TOP        44
#define STAGGER_LEAN  3.0f      /* a reel: the head goes back this much (the top moves 2 px a unit) */
#define MIST_DOTS     6

/* Frost leaking from the visor and the knees: pale flecks that rise and thin out, more of them the harder it is breathing. */
static void draw_mist(float amount, float phase)
{
    const int count = (int)lroundf(amount * (float)MIST_DOTS);
    for (int i = 0; i < count; i++) {
        const float u = fmodf(phase + (float)i * 0.37f, 1.0f);
        const bool visor = i % 2 == 0;
        const int x = visor ? 4 + (int)(u * 5.0f) + i : -3 + i;
        const int up = (visor ? 24 : 6) + (int)(u * 6.0f);
        shape_art_dot(MID_UP, 1, x, up, u < 0.6f ? 0xf0faff : 0xc8e4f4, 0, 0);
    }
}

void draw_ice_knight_at(SDL_Renderer *renderer, const IceKnight *knight, int sx, int sy)
{
    const KnightPose pose = knight_pose(knight);
    const SDL_Rect box = { sx - KNIGHT_RADIUS, sy - MID_UP - KNIGHT_RADIUS, 2 * KNIGHT_RADIUS + 1, 2 * KNIGHT_RADIUS + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, knight->walk_distance);
    }
    shape_begin(KNIGHT_RADIUS);
    int frame = pose.legs >= 0.0f ? KNIGHT_FRAME_GUARD_A : KNIGHT_FRAME_GUARD_B;
    if (knight->state == KNIGHT_WINDUP) {
        frame = KNIGHT_FRAME_WINDUP;
    } else if (knight->state == KNIGHT_CHARGE) {
        frame = pose.legs >= 0.0f ? KNIGHT_FRAME_CHARGE_A : KNIGHT_FRAME_CHARGE_B;
    }
    shape_art_stamp(art_knight_frames[pose.cracked ? 1 : 0][frame], k_knight_keys, MID_UP, knight->facing, X0, UP_TOP, -pose.stagger * STAGGER_LEAN, 0, 0);
    draw_mist(pose.mist, knight->walk_distance * 0.05f + knight->timer * 0.9f);
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, 40);
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, 7u, knight->walk_distance);
    }
}

void draw_ice_knights(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_ICE_KNIGHTS; i++) {
        const IceKnight *knight = &game->fort.knights.items[i];
        if (!knight->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(knight->body.pos.x + knight->body.size.x / 2.0f);
        if (sx < -KNIGHT_RADIUS - 2 || sx > view_w + KNIGHT_RADIUS + 2) {
            continue;
        }
        if (knight->state == KNIGHT_FLUNG) {
            tumble_begin(sx, to_pixel(knight->body.pos.y + knight->body.size.y / 2.0f), tumble_quarters(knight->timer, knight->body.vel.x));
        }
        draw_ice_knight_at(renderer, knight, sx, to_pixel(knight->body.pos.y + knight->body.size.y));
        tumble_end();
    }
}

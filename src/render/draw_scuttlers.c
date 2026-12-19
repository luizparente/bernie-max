/*
 * draw_scuttlers.[ch] - The Icebound Wreck's Barnacle Scuttlers (see draw_scuttlers.h).
 */
#include "render/draw_scuttlers.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/scuttler_art.h"
#include "render/shape_art.h"
#include "render/shape_canvas.h"
#include "render/tumble.h"

#define OUTLINE 0x0e1418
#define MID_UP  10              /* the box's middle is this far above the feet */
#define X0      (-12)           /* where the art's first column is, px ahead of the middle: the shell's back is at about -9, the claw's tip at +21 */
#define UP_TOP  23

/* The snow over a buried crab heaves: a low mound of snow that swells and shivers (the shell's top shows through at the end). */
static void heaving_mound(float heave, float phase)
{
    const int half = 7;
    for (int x = -half; x <= half; x++) {
        const float shape = 1.0f - (float)(x * x) / (float)((half + 1) * (half + 1));
        const int height = 1 + (int)(shape * (1.0f + 3.0f * heave) + 0.5f * sinf(phase * 0.9f + (float)x));
        for (int up = 1; up <= height; up++) {                          /* (from the floor line up: the ink is drawn round it) */
            shape_art_dot(MID_UP, 1, x, up, up == height ? 0xf4faff : (up == 1 ? 0xa8c0d8 : 0xd4e4f2), 0, 0);
        }
    }
}

void draw_scuttler_at(SDL_Renderer *renderer, const Scuttler *scuttler, int sx, int sy)
{
    const ScuttlerPose pose = scuttler_pose(scuttler);
    const int variant = scuttler->variant % SCUTTLER_VARIANTS;
    const int dir = scuttler->facing;
    const SDL_Rect box = { sx - SCUTTLER_RADIUS, sy - MID_UP - SCUTTLER_RADIUS, 2 * SCUTTLER_RADIUS + 1, 2 * SCUTTLER_RADIUS + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, scuttler->walk_distance);
    }
    if (scuttler->state == SCUTTLER_BURIED) {
        return;                                                                     /* under the floor: nothing to see (its snow flies from fx_scuttlers.c) */
    }
    shape_begin(SCUTTLER_RADIUS);
    const ShapeArt *frame = pose.tuck > 0.5f ? &art_scuttler_tucked : (pose.legs >= 0.0f ? &art_scuttler_walk_a : &art_scuttler_walk_b);
    const int shiver = (int)lroundf(pose.rattle);                                   /* the rattle shakes it where it stands */
    const WreckKey *keys = variant == 0 ? k_scuttler_keys_0 : k_scuttler_keys_1;
    if (scuttler->state == SCUTTLER_TREMBLING) {
        heaving_mound(pose.heave, scuttler->walk_distance + scuttler->timer * 30.0f);
    } else {
        const int sink = (int)lroundf((1.0f - pose.rise) * (float)(UP_TOP + 1));      /* climbing out: it rises through the floor line */
        shape_art_stamp_above(frame, keys, MID_UP, dir, X0 + shiver, UP_TOP - sink, 0.0f, 0, 0, pose.rise < 1.0f ? 1 : -SHAPE_ART_NO_CLIP);      /* (the floor line is at up 1: nothing under it) */
    }
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, 40);
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, (uint32_t)variant, scuttler->walk_distance);
    }
}

void draw_scuttlers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_SCUTTLERS; i++) {
        const Scuttler *scuttler = &game->wreck.scuttlers.items[i];
        if (!scuttler->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(scuttler->body.pos.x + scuttler->body.size.x / 2.0f);
        if (sx < -SCUTTLER_RADIUS - 2 || sx > view_w + SCUTTLER_RADIUS + 2) {
            continue;
        }
        if (scuttler->state == SCUTTLER_FLUNG) {
            tumble_begin(sx, to_pixel(scuttler->body.pos.y + scuttler->body.size.y / 2.0f), tumble_quarters(scuttler->timer, scuttler->body.vel.x));
        }
        draw_scuttler_at(renderer, scuttler, sx, to_pixel(scuttler->body.pos.y + scuttler->body.size.y));
        tumble_end();
    }
}

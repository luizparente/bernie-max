/*
 * draw_snowlings.[ch] - The Snow Fort's Bucket-Helm Snowlings (see draw_snowlings.h).
 */
#include "render/draw_snowlings.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/shape_art.h"
#include "render/shape_canvas.h"
#include "render/snowling_art.h"
#include "render/tumble.h"

#define OUTLINE 0x141830
#define MID_UP  8               /* the box's middle is this far above the feet */
#define X0      (-13)           /* where the art's first column is, px ahead of the middle */
#define UP_TOP  21

void draw_snowling_at(SDL_Renderer *renderer, const Snowling *snowling, int sx, int sy)
{
    const SnowlingPose pose = snowling_pose(snowling);
    const int variant = snowling->variant % SNOWLING_VARIANTS;
    const SDL_Rect box = { sx - SNOWLING_RADIUS, sy - MID_UP - SNOWLING_RADIUS, 2 * SNOWLING_RADIUS + 1, 2 * SNOWLING_RADIUS + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, snowling->walk_distance);
    }
    shape_begin(SNOWLING_RADIUS);
    const ShapeArt *frame = &art_snowling_walk_a;
    if (pose.thrust > 0.0f) {
        frame = &art_snowling_thrust;
    } else if (pose.jab > 0.0f) {
        frame = &art_snowling_windup;
    } else if (pose.legs < 0.0f) {
        frame = &art_snowling_walk_b;
    }
    const WreckKey *keys = variant == 0 ? k_snowling_keys_0 : (variant == 1 ? k_snowling_keys_1 : k_snowling_keys_2);
    const int shiver = (int)lroundf(pose.rattle);                                   /* the bucket's jolt shakes it where it stands */
    shape_art_stamp(frame, keys, MID_UP, snowling->facing, X0 + shiver, UP_TOP, 0.0f, 0, 0);
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, 40);
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, (uint32_t)variant, snowling->walk_distance);
    }
}

void draw_snowlings(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_SNOWLINGS; i++) {
        const Snowling *snowling = &game->fort.snowlings.items[i];
        if (!snowling->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(snowling->body.pos.x + snowling->body.size.x / 2.0f);
        if (sx < -SNOWLING_RADIUS - 2 || sx > view_w + SNOWLING_RADIUS + 2) {
            continue;
        }
        if (snowling->state == SNOWLING_FLUNG) {
            tumble_begin(sx, to_pixel(snowling->body.pos.y + snowling->body.size.y / 2.0f), tumble_quarters(snowling->timer, snowling->body.vel.x));
        }
        draw_snowling_at(renderer, snowling, sx, to_pixel(snowling->body.pos.y + snowling->body.size.y));
        tumble_end();
    }
}

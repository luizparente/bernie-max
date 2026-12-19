/*
 * draw_parrots.[ch] - The Icebound Wreck's Spectral Parrots (see draw_parrots.h).
 */
#include "render/draw_parrots.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/parrot_art.h"
#include "render/shape_art.h"
#include "render/shape_canvas.h"
#include "render/tumble.h"

#define OUTLINE 0x0c2024
#define DIVE_LEAN 28.0f         /* degrees of nose-down from which the dive frame is used */
#define FEET_LIFT 2             /* the art is lifted this much so a perched one's feet are on the rail, not in it */

static ParrotFrame frame_of(const ParrotPose *pose)
{
    if (pose->perched) {
        return pose->bob > 0.0f ? PARROT_FRAME_PERCH_B : PARROT_FRAME_PERCH_A;
    }
    if (pose->lean >= DIVE_LEAN) {
        return PARROT_FRAME_DIVE;
    }
    return pose->wing > 0.55f ? PARROT_FRAME_FLY_DOWN : (pose->wing < 0.15f ? PARROT_FRAME_FLY_UP : PARROT_FRAME_FLY_MID);
}

void draw_parrot_at(SDL_Renderer *renderer, const Parrot *parrot, int sx, int sy)
{
    const ParrotPose pose = parrot_pose(parrot);
    const int dir = parrot->facing;
    const SDL_Rect box = { sx - PARROT_RADIUS, sy - PARROT_RADIUS, 2 * PARROT_RADIUS + 1, 2 * PARROT_RADIUS + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, parrot->clock);
    }
    shape_begin(PARROT_RADIUS);
    const ShapeArt *art = &art_parrot[frame_of(&pose)][pose.squawk > 0.3f ? 1 : 0];
    shape_art_stamp(art, k_parrot_keys, 0, dir, -art->width / 2, art->height / 2 + FEET_LIFT, 0.0f, 0, 0);
    shape_end(renderer, sx, sy, OUTLINE, 50);
    if (pose.squawk > 0.0f && pose.frozen <= 0.0f) {                        /* the ghost-green halo that pulses with the squawk */
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
        SDL_SetRenderDrawColor(renderer, 20, (Uint8)(40 + 50 * pose.squawk), 30, 255);
        SDL_RenderDrawPoint(renderer, sx - 12 * dir, sy - 10);
        SDL_RenderDrawPoint(renderer, sx + 13 * dir, sy + 7);
        SDL_RenderDrawPoint(renderer, sx + 4 * dir, sy - 13);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, (uint32_t)parrot->beats, parrot->clock);
    }
}

void draw_parrots(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_PARROTS; i++) {
        const Parrot *parrot = &game->wreck.parrots.items[i];
        if (!parrot->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(parrot->body.pos.x + parrot->body.size.x / 2.0f);
        if (sx < -PARROT_RADIUS - 2 || sx > view_w + PARROT_RADIUS + 2) {
            continue;
        }
        const int sy = to_pixel(parrot->body.pos.y + parrot->body.size.y / 2.0f);
        if (parrot->state == PARROT_FLUNG) {
            tumble_begin(sx, sy, tumble_quarters(parrot->timer, parrot->body.vel.x));
        }
        draw_parrot_at(renderer, parrot, sx, sy);
        tumble_end();
    }
}

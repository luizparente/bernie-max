/*
 * draw_cannoneers.[ch] - The Icebound Wreck's Frozen Cannoneers (see draw_cannoneers.h).
 */
#include "render/draw_cannoneers.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/shape_canvas.h"
#include "render/cannoneer_art.h"
#include "render/shape_art.h"
#include "render/tumble.h"

#define OUTLINE  0x0c1218
#define MID_UP   18             /* the box's middle is this far above the feet */
#define GUNNER_X0 (-26)         /* where the art's columns start, px ahead of the middle: he stands BESIDE the cannon, clear of it (2026-12-18: behind it he was a head over a barrel, "a big blob") */
#define CANNON_X0 (-3)          /* the cannon's first column (its muzzle ends at +24) */
#define FUSE_X    4             /* the touch-hole, px ahead of the middle (cannon column 7) */
#define MUZZLE_X  25            /* just past the mouth */
#define FUSE_UP   22            /* ...and its height above the feet */
#define GUNNER_UP 36
#define CANNON_UP 22

/* Light and smoke over the figure: the fuse's spark (it burns shorter and flickers), the white wash of the warning, and a curl of powder smoke at the muzzle after the shot. */
static void effects(const CannoneerPose *pose, int dir, int cannon_x, float clock)
{
    if (pose->fuse > 0.0f) {
        const int flick = ((int)floorf(clock * 24.0f)) & 1;
        const int up = FUSE_UP + 2 - (int)floorf(pose->fuse * 2.0f);
        shape_art_dot(MID_UP, dir, cannon_x + FUSE_X, up, 0xfff2a0, 0, 7);
        shape_art_dot(MID_UP, dir, cannon_x + FUSE_X, up + 1, 0xff8a2c, 0, 7);
        shape_art_dot(MID_UP, dir, cannon_x + FUSE_X - 1 + flick * 2, up + 1, 0xff8a2c, 0, 7);
        shape_art_dot(MID_UP, dir, cannon_x + FUSE_X + flick - 1, up + 2, 0xffd060, 0, 7);
        if (pose->flash > 0.0f) {
            for (int k = 0; k < 5; k++) {                                       /* sparks flying off the fuse */
                shape_art_dot(MID_UP, dir, cannon_x + FUSE_X + ((k * 5 + (int)floorf(clock * 30.0f)) % 7) - 3, up + 2 + (k * 3 + (int)floorf(clock * 20.0f)) % 5, k & 1 ? 0xffe08a : 0xff9a3a, 0, 7);
            }
        }
    }
    if (pose->recoil_px > 0.5f && pose->recoil_px < CANNONEER_RECOIL_PX) {      /* the smoke: three puffs rising from the mouth */
        const float r = pose->recoil_px;
        for (int puff = 0; puff < 3; puff++) {
            const float px = (float)MUZZLE_X + (float)puff * 2.6f + r * 0.2f;
            const float py = 13.0f + (float)puff * 2.2f + r * 0.4f;
            const float pr = 2.6f + (float)puff * 0.7f;
            for (int dy = -4; dy <= 4; dy++) {
                for (int dx = -4; dx <= 4; dx++) {
                    if ((float)(dx * dx + dy * dy) <= pr * pr) {
                        shape_art_dot(MID_UP, dir, (int)px + dx, (int)py + dy, dy > 0 ? 0xa8aeb8 : 0xe0e4e8, 0, 8);
                    }
                }
            }
        }
    }
}

void draw_cannoneer_at(SDL_Renderer *renderer, const Cannoneer *cannoneer, int sx, int sy)
{
    const CannoneerPose pose = cannoneer_pose(cannoneer);
    const int dir = cannoneer->facing;
    const SDL_Rect box = { sx - CANNONEER_RADIUS, sy - MID_UP - CANNONEER_RADIUS, 2 * CANNONEER_RADIUS + 1, 2 * CANNONEER_RADIUS + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, cannoneer->clock);
    }
    shape_begin(CANNONEER_RADIUS);
    const int cannon_x = CANNON_X0 - (int)lroundf(pose.recoil_px);                  /* the cannon slid back */
    const float lean = pose.stagger * 3.0f + pose.fidget * 0.6f;                    /* reeling from a blow, or a fidget */
    shape_art_stamp(&art_cannon, k_cannoneer_keys, MID_UP, dir, cannon_x, CANNON_UP, 0.0f, 3, 3);
    shape_art_stamp(pose.fuse > 0.0f ? &art_gunner_fuse : &art_gunner_idle, k_cannoneer_keys, MID_UP, dir, GUNNER_X0, GUNNER_UP, lean, 2, 2);
    if (pose.fuse > 0.0f) {                                                         /* the linstock reaches over to the touch-hole */
        for (int x = GUNNER_X0 + 27; x < cannon_x + FUSE_X; x++) {
            shape_art_dot(MID_UP, dir, x, FUSE_UP - (x > cannon_x + FUSE_X - 2 ? 1 : 0), x & 1 ? 0xc08a54 : 0x8a5e38, 2, 2);
        }
    }
    effects(&pose, dir, cannon_x, cannoneer->clock);
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, 40);
    if (pose.flash > 0.0f) {                                                        /* the flash of the warning: a wash over the lit fuse */
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
        SDL_SetRenderDrawColor(renderer, (Uint8)(70 * pose.flash), (Uint8)(60 * pose.flash), (Uint8)(30 * pose.flash), 255);
        for (int i = 0; i < 8; i++) {
            SDL_RenderDrawPoint(renderer, sx + dir * (cannon_x + FUSE_X + i * 2 - 6), sy - FUSE_UP - i % 3);
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, (uint32_t)cannoneer->hits_left, cannoneer->clock);
    }
}

void draw_cannonball_at(SDL_Renderer *renderer, const Cannonball *ball, int sx, int sy)
{
    if (ball->splash > 0.0f) {                                                 /* bursting: splinters of iron and wood fly out and fall */
        const float t = ball->splash / CANNONBALL_SPLASH_TIME;
        for (int i = 0; i < 8; i++) {
            const float ang = (float)i * 0.785f + 0.3f;
            const int x = sx + (int)(cosf(ang) * (3.0f + t * 9.0f));
            const int y = sy + (int)(sinf(ang) * (3.0f + t * 9.0f) * 0.8f + t * t * 8.0f);
            SDL_SetRenderDrawColor(renderer, i % 2 ? 0x8a : 0xe8, i % 2 ? 0x8e : 0xd0, i % 2 ? 0x98 : 0x90, 255);
            SDL_Rect r = { x, y, t < 0.5f ? 2 : 1, t < 0.5f ? 2 : 1 };
            SDL_RenderFillRect(renderer, &r);
        }
        return;
    }
    static const char *const k_ball[8] = { "..####..", ".#hhHH#.", "#hHHmmm#", "#HmmmDD#", "#mmmDDD#", "#mmDDDD#", ".#DDDD#.", "..####.." };
    for (int py = 0; py < 8; py++) {
        for (int px = 0; px < 8; px++) {
            uint32_t rgb = 0;
            switch (k_ball[py][px]) {
            case '#': rgb = OUTLINE; break;
            case 'h': rgb = 0xe8f4fa; break;                                   /* a spark of rime where the light catches */
            case 'H': rgb = 0x8a93a6; break;
            case 'm': rgb = 0x555b6a; break;
            case 'D': rgb = 0x2c303c; break;
            default: break;
            }
            if (rgb != 0) {
                SDL_SetRenderDrawColor(renderer, (Uint8)(rgb >> 16), (Uint8)(rgb >> 8), (Uint8)rgb, 255);
                SDL_RenderDrawPoint(renderer, sx - 4 + px, sy - 4 + py);
            }
        }
    }
}

void draw_cannoneers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_CANNONEERS; i++) {
        const Cannoneer *cannoneer = &game->wreck.cannoneers.items[i];
        if (!cannoneer->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(cannoneer->body.pos.x + cannoneer->body.size.x / 2.0f);
        if (sx < -CANNONEER_RADIUS - 2 || sx > view_w + CANNONEER_RADIUS + 2) {
            continue;
        }
        if (cannoneer->state == CANNONEER_FLUNG) {
            tumble_begin(sx, to_pixel(cannoneer->body.pos.y + cannoneer->body.size.y / 2.0f), tumble_quarters(cannoneer->timer, cannoneer->body.vel.x));
        }
        draw_cannoneer_at(renderer, cannoneer, sx, to_pixel(cannoneer->body.pos.y + cannoneer->body.size.y));
        tumble_end();
    }
    for (int i = 0; i < MAX_CANNONBALLS; i++) {
        const Cannonball *ball = &game->wreck.cannoneers.balls[i];
        if (!ball->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(ball->pos.x);
        if (sx < -12 || sx > view_w + 12) {
            continue;
        }
        draw_cannonball_at(renderer, ball, sx, to_pixel(ball->pos.y));
    }
}

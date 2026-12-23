/*
 * draw_sleigh_scene.c - See draw_sleigh_scene.h.
 */
#include "render/draw_sleigh_scene.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "player/player_frames.h"
#include "render/backdrop_flight.h"
#include "render/draw_dedication.h"
#include "render/draw_reindeer.h"
#include "render/draw_santa.h"
#include "render/draw_sleigh.h"
#include "render/draw_the_end.h"
#include "render/draw_util.h"
#include "render/render_menu.h"
#include "render/sprite_claire.h"

static const ToonStance k_ahead = { 1, 1.0f, 1.0f, 0.0f };

#define GALLOP_STRIDES 1.7f     /* a second */

/* Four of them in a line, the back pair up and in shadow, the reins running from the sleigh through their harness. `standing` sets their hooves on the ground `y`; `run` is the gallop's clock. */
void draw_sleigh_team(SDL_Renderer *renderer, int x, int y, bool standing, float time)
{
    for (int i = 1; i >= 0; i--) {                                   /* the far pair */
        const ReindeerRig rig = { standing, time * GALLOP_STRIDES + 0.3f + (float)i * 0.22f, time + 1.7f + (float)i * 2.9f, true };
        draw_reindeer(renderer, &rig, x + 128 + i * 48, standing ? y - 3 : y - 19);
    }
    const int rein = standing ? y - 21 : y - 30;
    for (int k = 0; k <= 108; k++) {                                 /* sagging from the sleigh to the leaders */
        const float u = (float)k / 108.0f;
        const int ry = y - 30 + (int)lroundf((float)(rein - (y - 30)) * u + sinf(u * 3.14159f) * 8.0f);
        fill_square(renderer, 0x7a1c24, x + 46 + k, ry + 1, 1);
        fill_square(renderer, k % 6 < 2 ? 0xfff0a0 : 0xd8a838, x + 46 + k, ry, 1);
    }
    for (int i = 0; i < 2; i++) {                                    /* the near pair */
        const ReindeerRig rig = { standing, time * GALLOP_STRIDES + (float)(1 - i) * 0.2f, time + (float)i * 2.1f, false };
        draw_reindeer(renderer, &rig, x + 106 + i * 48, standing ? y : y - 5);
    }
}

static void driver(SDL_Renderer *renderer, int x, int y, float time)
{
    const SantaRig santa = { SANTA_ACT_REINS, 1.0f, time };
    draw_santa(renderer, &santa, x + 32, y - SLEIGH_FLOOR - 2, k_ahead);
}

void draw_sleigh_landing_back(SDL_Renderer *renderer, const Game *game, int camera_px, float time)
{
    const Finale *f = &game->finale;
    const int x = to_pixel(f->sleigh.x) - camera_px, y = to_pixel(f->sleigh.y);
    const bool flying = (f->phase == FIN_SLEIGH_IN && f->t < SLEIGH_IN_TIME) || f->phase == FIN_AWAY;
    draw_sleigh_team(renderer, x, y, !flying, time);
    draw_sleigh_back(renderer, x, y, time);
    driver(renderer, x, y, time);
}

void draw_sleigh_landing_front(SDL_Renderer *renderer, const Game *game, int camera_px, float time)
{
    const Finale *f = &game->finale;
    draw_sleigh_front(renderer, to_pixel(f->sleigh.x) - camera_px, to_pixel(f->sleigh.y), time);
}

static void rider(SDL_Renderer *renderer, const SpriteSheet *sheet, bool claire, PlayerFrame frame, int x, int floor, bool left)
{
    const SpriteId id = claire ? claire_sprite_for(frame) : (SpriteId)((int)SPRITE_PLAYER_0 + (int)frame);
    const SDL_Rect src = sheet->rects[id];
    draw_sprite(renderer, sheet, id, x - src.w / 2, floor - src.h, left);
}

/* The frames of a throw: down into the sack, up with the present, back, through, gone. */
static PlayerFrame throw_frame(float at)
{
    if (at < 0.0f) {
        return PF_IDLE_0;
    }
    if (at < 0.12f) {
        return PF_SNOW_BEND;
    }
    if (at < 0.22f) {
        return PF_SNOW_SCOOP;
    }
    if (at < SLEIGH_THROW_RELEASE - 0.04f) {
        return PF_SNOW_WIND;
    }
    return at < SLEIGH_THROW_RELEASE ? PF_SNOW_SWING : PF_SNOW_THROW;
}

/* The present in the hand, before it goes. */
static void in_hand(SDL_Renderer *renderer, float at, int x, int floor, int look)
{
    if (at >= 0.12f && at < 0.22f) {
        draw_gift(renderer, x - 7, floor - 8, look, 0.0f);
    } else if (at >= 0.22f && at < SLEIGH_THROW_RELEASE - 0.04f) {
        draw_gift(renderer, x + 6, floor - 22, look, 0.4f);
    } else if (at >= SLEIGH_THROW_RELEASE - 0.04f && at < SLEIGH_THROW_RELEASE) {
        draw_gift(renderer, x - 6, floor - 22, look, -0.3f);
    }
}

static void ride(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, float time)
{
    const Finale *f = &game->finale;
    draw_flight_backdrop(renderer, to_pixel(f->scroll), game->view_w, time);
    const int x = to_pixel(f->sleigh.x), y = to_pixel(f->sleigh.y);
    draw_sleigh_team(renderer, x, y, false, time);
    draw_sleigh_back(renderer, x, y, time);
    const int floor = y - SLEIGH_FLOOR - 10;
    const bool claire_throws = f->throw_claire >= 0.0f, he_throws = f->throw_bernie >= 0.0f;
    rider(renderer, sheet, true, throw_frame(f->throw_claire), x + 3, floor, claire_throws);
    rider(renderer, sheet, false, throw_frame(f->throw_bernie), x - 17, floor, he_throws);
    driver(renderer, x, y, time);
    draw_sleigh_front(renderer, x, y, time);
    if (claire_throws) {
        in_hand(renderer, f->throw_claire, x + 3, floor, (f->thrown + 1) % 4);
    }
    if (he_throws) {
        in_hand(renderer, f->throw_bernie, x - 17, floor, (f->thrown + 2) % 4);
    }
    for (int i = 0; i < MAX_GIFTS; i++) {
        const Gift *gift = &f->gifts[i];
        if (!gift->active) {
            continue;
        }
        const int gx = to_pixel(gift->pos.x), gy = to_pixel(gift->pos.y);
        const float far_off = maxf(hypotf(gift->vel.x, gift->vel.y), 1.0f);
        for (int k = 1; k < 5; k++) {                                /* each leaves a thread of stardust */
            fill_square(renderer, k < 3 ? 0xfff4b0 : 0x8cc8ff, gx - to_pixel(gift->vel.x / far_off * (float)(k * 6)), gy - to_pixel(gift->vel.y / far_off * (float)(k * 6)), k < 2 ? 2 : 1);
        }
        draw_gift(renderer, gx, gy, gift->look, gift->spin);
    }
}

bool draw_finale_screen(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, float time)
{
    const Finale *f = &game->finale;
    switch (finale_scene(f)) {
    case SCENE_SLEIGH:
        ride(renderer, sheet, game, time);
        return true;
    case SCENE_END:
        break;
    default:
        return false;
    }
    if (f->phase == FIN_THE_END || f->phase == FIN_FADE) {
        draw_flight_backdrop(renderer, to_pixel(f->scroll), game->view_w, time);
        draw_the_end(renderer, game->view_w, f->phase == FIN_THE_END ? f->t : THE_END_SECONDS + f->t);
        if (f->phase == FIN_FADE) {
            render_fade(renderer, game->view_w, clampf(f->t / THE_END_FADE_SECONDS, 0.0f, 1.0f));
        }
        return true;
    }
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    draw_dedication(renderer, game->view_w, f->phase == FIN_DEDICATION ? clampf(f->t / DEDICATION_FADE_SECONDS, 0.0f, 1.0f) : 1.0f);
    return true;
}

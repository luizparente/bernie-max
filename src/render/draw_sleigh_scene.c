/*
 * draw_sleigh_scene.c - See draw_sleigh_scene.h.
 */
#include "render/draw_sleigh_scene.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"
#include "player/player_frames.h"
#include "presentation/barney_anim.h"
#include "render/backdrop_flight.h"
#include "render/draw_barney.h"
#include "render/draw_hat.h"
#include "render/draw_dedication.h"
#include "render/draw_reindeer.h"
#include "render/draw_santa.h"
#include "render/draw_sleigh.h"
#include "render/draw_the_end.h"
#include "render/draw_util.h"
#include "render/render_menu.h"
#include "render/sprite_claire.h"
#include "world/sleigh_team.h"

static const ToonStance k_ahead = { 1, 1.0f, 1.0f, 0.0f };

#define GALLOP_STRIDES 1.7f     /* a second */

#define REIN_X 39               /* where the reins leave the sleigh */
#define DRIVER_UP 14            /* Santa's origin over the runners' foot */
#define PAIR_RISE 3             /* in the air each pair flies this much higher than the one behind it */

/* The reins from one holding point to the next, sagging between them. */
static void rein(SDL_Renderer *renderer, int x0, int y0, int x1, int y1, float sag)
{
    for (int k = 0; k <= x1 - x0; k++) {
        const float u = (float)k / (float)(x1 - x0);
        const int ry = y0 + (int)lroundf((float)(y1 - y0) * u + sinf(u * 3.14159f) * sag);
        fill_square(renderer, 0x7a1c24, x0 + k, ry + 1, 1);
        fill_square(renderer, k % 6 < 2 ? 0xfff0a0 : 0xd8a838, x0 + k, ry, 1);
    }
}

/* Eight in four pairs, the far row up and in shadow, and Rudolph ahead of them all, the reins running from the sleigh through their harness. Each row is drawn from the front to the
 * back, so that every head lies over the rump ahead of it. `standing` sets their hooves on the ground `y`; `time` is the gallop's clock. */
void draw_sleigh_team(SDL_Renderer *renderer, int x, int y, bool standing, float time, int view_w)
{
    const int step = sleigh_team_step(view_w), rise = standing ? 0 : PAIR_RISE;
    for (int i = SLEIGH_TEAM_PAIRS - 1; i >= 0; i--) {                   /* the far row, half a step ahead of its partners */
        const ReindeerRig rig = { standing, time * GALLOP_STRIDES + 0.3f + (float)i * 0.22f, time + 1.7f + (float)i * 2.9f, true, false };
        draw_reindeer(renderer, &rig, x + SLEIGH_TEAM_FIRST + i * step + step / 2, (standing ? y - 6 : y - 16) - i * rise);
    }
    const int near_y = standing ? y : y - 4, harness = standing ? 16 : 19;
    const int lead_x = x + sleigh_team_lead(view_w), lead_y = near_y - SLEIGH_TEAM_PAIRS * rise;
    int from_x = x + REIN_X, from_y = y - 26;
    for (int i = 0; i < SLEIGH_TEAM_PAIRS; i++) {
        const int to_x = x + SLEIGH_TEAM_FIRST + i * step, to_y = near_y - i * rise - harness;
        rein(renderer, from_x, from_y, to_x, to_y, i == 0 ? 6.0f : 3.0f);
        from_x = to_x;
        from_y = to_y;
    }
    rein(renderer, from_x, from_y, lead_x, lead_y - harness, 3.0f);
    const ReindeerRig rudolph = { standing, time * GALLOP_STRIDES + 0.6f, time + 3.1f, false, true };
    draw_reindeer(renderer, &rudolph, lead_x, lead_y);
    for (int i = SLEIGH_TEAM_PAIRS - 1; i >= 0; i--) {                   /* the near row */
        const ReindeerRig rig = { standing, time * GALLOP_STRIDES + (float)(SLEIGH_TEAM_PAIRS - 1 - i) * 0.2f, time + (float)i * 2.1f, false, false };
        draw_reindeer(renderer, &rig, x + SLEIGH_TEAM_FIRST + i * step, near_y - i * rise);
    }
}

static void driver(SDL_Renderer *renderer, int x, int y, float time)
{
    const SantaRig santa = { SANTA_ACT_REINS, 1.0f, time };
    draw_santa(renderer, &santa, x + 27, y - DRIVER_UP, k_ahead);
}

void draw_sleigh_landing_back(SDL_Renderer *renderer, const Game *game, int camera_px, float time)
{
    const Finale *f = &game->finale;
    const int x = to_pixel(f->sleigh.x) - camera_px, y = to_pixel(f->sleigh.y);
    const bool flying = (f->phase == FIN_SLEIGH_IN && f->t < SLEIGH_IN_TIME) || f->phase == FIN_AWAY;
    draw_sleigh_team(renderer, x, y, !flying, time, game->view_w);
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
    if (!claire && outfit_hat(&sheet->outfit) != HAT_NONE) {
        draw_hat(renderer, sheet, outfit_hat(&sheet->outfit), frame, left, x - src.w / 2, floor - src.h);
    }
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
    draw_sleigh_team(renderer, x, y, false, time, game->view_w);
    draw_sleigh_back(renderer, x, y, time);
    const int floor = y - SLEIGH_FLOOR;
    const int hers = floor - (int)SLEIGH_CLAIRE_UP;                /* she is smaller: a present under her feet */
    const bool claire_throws = f->throw_claire >= 0.0f, he_throws = f->throw_bernie >= 0.0f;
    rider(renderer, sheet, true, throw_frame(f->throw_claire), x + 3, hers, claire_throws);
    rider(renderer, sheet, false, throw_frame(f->throw_bernie), x - 14, floor, he_throws);
    if (game->barney.present) {
        draw_barney_frame(renderer, sheet, barney_frame_of(game, time), x + (int)SLEIGH_BARNEY_X, floor - (int)SLEIGH_BARNEY_UP, false);
    }
    driver(renderer, x, y, time);
    if (claire_throws) {
        in_hand(renderer, f->throw_claire, x + 3, hers, (f->thrown + 1) % 4);
    }
    if (he_throws) {
        in_hand(renderer, f->throw_bernie, x - 14, floor, (f->thrown + 2) % 4);
    }
    draw_sleigh_front(renderer, x, y, time);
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

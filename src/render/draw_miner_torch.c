/*
 * draw_miner_torch.c - The Miner's Torch (see draw_miner_torch.h).
 */
#include "render/draw_miner_torch.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "player/player_boomerang.h"
#include "render/draw_flame_light.h"
#include "render/draw_util.h"
#include "render/lighting.h"

#define FLAME_RIM   0xd8501a
#define FLAME_BODY  0xff9a2e
#define FLAME_LIGHT 0xffc850
#define FLAME_CORE  0xfff2b0
#define SPARK       0xffd870
#define HAFT_LIT    0x9a7448
#define HAFT        0x6e5030
#define HAFT_DARK   0x3a2a18
#define PITCH       0x1c1612
#define PITCH_LIT   0x3a2f26
#define COLLAR      0x56606e
#define COLLAR_LIT  0x8a94a4

void paint_torch_flame(SDL_Renderer *renderer, int x, int base_y, int w, int h, float time, float seed)
{
    const float wave = sinf(time * 17.0f + seed * 2.3f) + 0.6f * sinf(time * 41.0f + seed);
    const int lean = (int)floorf(wave * 0.8f + 0.5f);
    const int hh = h + ((int)floorf(wave + 1.5f) - 1);
    for (int row = 0; row < hh; row++) {
        const float t = (float)row / (float)(hh > 1 ? hh - 1 : 1);                       /* 0 at the base .. 1 at the tip */
        const int width = (int)floorf((float)w * (1.0f - t * t) + 0.5f);
        const int shift = (int)floorf((float)lean * t + 0.5f);
        const int y = base_y - 1 - row;
        if (width <= 0) {
            continue;
        }
        fill_row(renderer, x - width / 2 + shift, y, width, FLAME_RIM);
        if (width > 2) {
            fill_row(renderer, x - (width - 2) / 2 + shift, y, width - 2, row < hh / 2 ? FLAME_BODY : FLAME_LIGHT);
        }
        if (width > 3 && t < 0.55f) {
            fill_row(renderer, x - (width - 4) / 2 + shift, y, width - 4, FLAME_CORE);
        }
    }
}

/* The torch itself, upright with its foot at (cx, foot_y): haft, collar, a ball of pitch-soaked rag and a flame. */
static void paint_torch(SDL_Renderer *renderer, int cx, int foot_y, float time, float seed, float flare)
{
    for (int row = 0; row < 11; row++) {                                              /* the haft, two wide, lit on the right */
        fill_square(renderer, HAFT_DARK, cx - 1, foot_y - 1 - row, 1);
        fill_square(renderer, row % 4 == 3 ? HAFT : HAFT_LIT, cx, foot_y - 1 - row, 1);
    }
    fill_row(renderer, cx - 2, foot_y - 12, 5, COLLAR);                               /* the iron collar */
    fill_square(renderer, COLLAR_LIT, cx + 1, foot_y - 12, 2);
    fill_row(renderer, cx - 3, foot_y - 14, 7, PITCH);                                /* the pitch-soaked head */
    fill_row(renderer, cx - 3, foot_y - 15, 7, PITCH);
    fill_row(renderer, cx - 2, foot_y - 16, 5, PITCH);
    fill_square(renderer, PITCH_LIT, cx + 1, foot_y - 15, 2);
    fill_square(renderer, FLAME_RIM, cx - 3, foot_y - 14, 1);                         /* a glowing seam in the rag */
    paint_torch_flame(renderer, cx, foot_y - 16, 6 + (int)(2.0f * flare), 9 + (int)(4.0f * flare), time, seed);
    const int spark = (int)(time * 7.0f + seed * 5.0f) % 5;                           /* a spark leaves it now and then */
    if (spark < 2) {
        fill_square(renderer, SPARK, cx + 2 - spark * 3, foot_y - 22 - (int)(fmodf(time * 9.0f, 5.0f)), 1);
    }
}

void draw_torch_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time)
{
    if (!item->active || !item->torch) {
        return;
    }
    const int x = origin_x + to_pixel(item->base.x);
    if (x > view_w + 16 || x < -16) {
        return;
    }
    const int floor_y = to_pixel(item->base.y);
    const int hover = (int)floorf(1.5f + 1.5f * sinf(time * 2.4f + item->base.x));
    const FlameLight light = { x, floor_y - 3 - hover - 20, FLAME_TORCH, 1.0f, time, item->base.x, floor_y, 1.0f, MAX_FLAME_EMBERS };
    flame_light_under(renderer, &sheet->lighting, &light);
    fill_row(renderer, x - 4, floor_y - 2, 8, 0x4a3a30);                              /* the bracket it hangs from: an iron cradle */
    fill_row(renderer, x - 3, floor_y - 3, 6, COLLAR);
    fill_row(renderer, x - 2, floor_y - 3, 2, COLLAR_LIT);
    paint_torch(renderer, x, floor_y - 3 - hover, time, item->base.x, 0.0f);
    flame_light_over(renderer, &sheet->lighting, &light);
}

void draw_held_torch(SDL_Renderer *renderer, const SpriteSheet *sheet, const Player *player, int origin_x, float time)
{
    if (!player->has_lantern || !player->lantern_is_torch) {
        return;
    }
    const Vec2 hand = player_boomerang_hand(player);
    const int dir = (int)player->facing;
    float flare = 0.0f;
    float thrust = 0.0f;
    if (player->lantern_cast) {
        const float elapsed = PLAYER_PUNCH_DURATION - player->punch_timer;
        thrust = sinf(3.14159f * fminf(elapsed / 0.2f, 1.0f)) * 4.0f;
        flare = 1.0f;
    } else if (player->cannon_charging) {
        flare = clampf(player->cannon_charge / TORCH_CHARGE_TIME, 0.0f, 1.0f);             /* the flame swells as it charges */
    }
    const int hx = origin_x + to_pixel(hand.x) + dir * 3 + (int)floorf(thrust) * dir;
    const int hy = to_pixel(hand.y) + 7;
    const FlameLight light = { hx, hy - 20, FLAME_TORCH, 0.8f + 0.5f * flare, time, 3.0f, -1, 1.0f, MAX_FLAME_EMBERS };
    flame_light_under(renderer, &sheet->lighting, &light);
    paint_torch(renderer, hx, hy, time, 3.0f, flare);
    flame_light_over(renderer, &sheet->lighting, &light);
}

/* ---- What it throws ------------------------------------------------------------------------ */

/* The lobbed ball: a sheath of fire, a hot core, and a tail of embers behind its flight. */
static void paint_ball(SDL_Renderer *renderer, const Fireball *ball, int origin_x, float time)
{
    const int cx = origin_x + to_pixel(ball->pos.x + FIREBALL_SIZE / 2.0f);
    const int cy = to_pixel(ball->pos.y + FIREBALL_SIZE / 2.0f);
    const float speed = sqrtf(TORCH_BALL_SPEED * TORCH_BALL_SPEED + ball->vy * ball->vy);
    const float tx = -(float)ball->dir * TORCH_BALL_SPEED / speed;                    /* the way the tail trails: against its motion */
    const float ty = -ball->vy / speed;
    for (int k = 7; k >= 1; k--) {
        const int size = k < 3 ? 5 : (k < 5 ? 4 : 3);
        const float wob = sinf(time * 30.0f + (float)k * 1.7f);
        fill_square(renderer, k < 3 ? FLAME_LIGHT : (k < 5 ? FLAME_BODY : FLAME_RIM), cx + (int)(tx * (float)k * 2.4f) - size / 2, cy + (int)(ty * (float)k * 2.4f + wob) - size / 2, size);
    }
    fill_square(renderer, FLAME_BODY, cx - 4, cy - 3, 8);
    fill_square(renderer, FLAME_BODY, cx - 3, cy - 4, 6);
    fill_square(renderer, FLAME_LIGHT, cx - 3, cy - 2, 6);
    fill_square(renderer, FLAME_CORE, cx - 2, cy - 1, 4);
    fill_square(renderer, 0xffffff, cx - 1, cy, 2);
}

/* The patch of fire where it landed: tongues of different heights across its width, fewer and lower as it dies. */
static void paint_patch(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fireball *ball, int origin_x, float time)
{
    const Rect box = fireball_rect(ball);
    const float life = 1.0f - clampf(ball->age / TORCH_BURN_TIME, 0.0f, 1.0f);
    const int base_y = to_pixel(box.y + box.h);
    const int left = origin_x + to_pixel(box.x);
    const int tongues = 5;
    for (int i = 0; i < tongues; i++) {
        const float mid = 1.0f - fabsf((float)i - 2.0f) / 3.0f;                       /* the middle ones are tallest */
        const int h = (int)((4.0f + 8.0f * mid) * (0.35f + 0.65f * life));
        if (h > 1) {
            paint_torch_flame(renderer, left + 3 + i * (int)(TORCH_BURN_W - 6.0f) / (tongues - 1), base_y, 6, h, time, (float)i);
        }
    }
    lighting_glow(renderer, &sheet->lighting, GLOW_FIRE, left + (int)(TORCH_BURN_W / 2.0f), base_y - 6, (int)(230.0f * (0.4f + 0.6f * life)));
}

/* A vertical run of `h` pixels in one colour. */
static void vspan(SDL_Renderer *renderer, int x, int y, int h, uint32_t rgb)
{
    SDL_SetRenderDrawColor(renderer, (Uint8)(rgb >> 16), (Uint8)(rgb >> 8), (Uint8)rgb, 255);
    const SDL_Rect r = { x, y, 1, h };
    SDL_RenderFillRect(renderer, &r);
}

/* The jet: a cone of fire from his fist, white-hot at its root and orange at its tip, licking as it goes; it swells for a tenth of a second and thins away in the last quarter. */
static void paint_stream(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fireball *ball, int origin_x, float time)
{
    const Rect box = fireball_rect(ball);
    const int mid_y = to_pixel(box.y + box.h / 2.0f);
    const float swell = clampf(ball->age / 0.10f, 0.0f, 1.0f);
    const float fade = clampf((TORCH_STREAM_TIME - ball->age) / (TORCH_STREAM_TIME * 0.28f), 0.0f, 1.0f);
    const int length = (int)(TORCH_STREAM_LEN_PX * swell);
    const int root_x = ball->dir > 0 ? origin_x + to_pixel(box.x) : origin_x + to_pixel(box.x + box.w);
    for (int d = 0; d < length; d++) {
        const float u = (float)d / TORCH_STREAM_LEN_PX;
        const float lick = sinf(time * 34.0f - (float)d * 0.35f) * (0.8f + 2.2f * u);   /* the whole jet licks as one: its layers are nested */
        const float flutter = sinf(time * 53.0f + (float)d * 1.1f) * 0.9f;              /* and its edge frays */
        const int half = (int)(((2.6f + 5.6f * u) * (1.0f - 0.35f * u * u) + flutter * u) * fade + 0.5f);
        const int x = root_x + ball->dir * d;
        const int y = mid_y + (int)floorf(lick + 0.5f);
        if (half <= 0) {
            continue;
        }
        vspan(renderer, x, y - half, 2 * half, FLAME_RIM);                              /* nested layers: rim, body, light, core */
        if (half > 1) {
            vspan(renderer, x, y - half + 1, 2 * half - 2, u < 0.75f ? FLAME_BODY : FLAME_RIM);
        }
        if (half > 2 && u < 0.7f) {
            vspan(renderer, x, y - half + 2, 2 * half - 4, FLAME_LIGHT);
        }
        if (half > 3 && u < 0.5f) {
            vspan(renderer, x, y - half / 2, half, u < 0.2f ? 0xffffff : FLAME_CORE);
        }
    }
    lighting_glow(renderer, &sheet->lighting, GLOW_FIRE, root_x + ball->dir * (int)(TORCH_STREAM_LEN_PX * 0.45f), mid_y, (int)(210.0f * fade));
}

bool draw_torch_fire(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fireball *ball, int origin_x, float time)
{
    if (ball->kind != FIREBALL_TORCH && ball->kind != FIREBALL_STREAM) {
        return false;
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    if (ball->kind == FIREBALL_STREAM) {
        paint_stream(renderer, sheet, ball, origin_x, time);
    } else if (ball->state == FIREBALL_BURN) {
        paint_patch(renderer, sheet, ball, origin_x, time);
    } else {
        paint_ball(renderer, ball, origin_x, time);
        lighting_glow(renderer, &sheet->lighting, GLOW_FIRE, origin_x + to_pixel(ball->pos.x + FIREBALL_SIZE / 2.0f), to_pixel(ball->pos.y + FIREBALL_SIZE / 2.0f), 230);
    }
    return true;
}

/*
 * draw_bow.[ch] - The Ghost Bow (see draw_bow.h).
 */
#include "render/draw_bow.h"

#include <math.h>
#include <stdlib.h>

#include "core/config.h"
#include "player/player_lantern.h"
#include "presentation/fx_fireball.h"
#include "render/bow_art.h"
#include "render/draw_util.h"
#include "render/lighting.h"
#include "render/paint.h"
#include "render/wreck_art.h"

#define ITEM_BEAM_HEIGHT 64       /* the pillar of light over the pickup, px */
#define PRESENT_GLOW_STRENGTH 135.0f   /* a floating present's glow (draw_present_glows.c), and its breathing: +-14 */
#define INK        0x0c1218
#define GHOST_CORE 0xd8ffe8
#define GHOST_GLOW 0x6dffa0

/* A glow just as a present has it: the same strength, breathing on a beat of its own. */
static void breathe(SDL_Renderer *renderer, const SpriteSheet *sheet, int x, int y, float time, float phase)
{
    lighting_glow(renderer, &sheet->lighting, GLOW_GHOST, x, y, (int)(PRESENT_GLOW_STRENGTH + 14.0f * sinf(time * 1.7f + phase)));
}

/* The pillar of light over the pickup: dithered ghost-green, widest at the foot, fading and flickering as it climbs. */
static void beacon(SDL_Renderer *renderer, int cx, int base_y, float time)
{
    for (int dy = 0; dy < ITEM_BEAM_HEIGHT; dy++) {
        const float t = (float)dy / (float)ITEM_BEAM_HEIGHT;
        const int half = 6 - (int)(t * 3.0f);
        const float strength = (1.0f - t) * (0.62f + 0.18f * sinf(time * 3.4f + t * 7.0f));
        for (int dx = -half; dx <= half; dx++) {
            const float edge = 1.0f - (float)abs(dx) / (float)(half + 1);
            if ((float)bayer4(cx + dx, base_y - dy) < strength * edge * 16.0f * 1.6f) {
                fill_square(renderer, ((dx + dy) & 3) == 0 ? GHOST_CORE : GHOST_GLOW, cx + dx, base_y - dy, 1);
            }
        }
    }
}

/* A four-point star of light, `size` 1 (a plus of 3) or 2 (a plus of 5). */
static void sparkle(SDL_Renderer *renderer, int x, int y, int size, uint32_t rgb)
{
    fill_square(renderer, 0xffffff, x, y, 1);
    for (int i = 1; i <= size; i++) {
        const uint32_t c = i == size ? rgb : GHOST_CORE;
        fill_square(renderer, c, x + i, y, 1);
        fill_square(renderer, c, x - i, y, 1);
        fill_square(renderer, c, x, y + i, 1);
        fill_square(renderer, c, x, y - i, 1);
    }
}

void draw_bow_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time)
{
    if (!item->active || !item->bow) {
        return;
    }
    const int cx = origin_x + to_pixel(item->base.x);
    if (cx > view_w + 24 || cx < -24) {
        return;
    }
    const int floor_y = to_pixel(item->base.y);
    const int hover = (int)floorf(1.5f + 1.5f * sinf(time * 2.4f + item->base.x));
    const int top = floor_y - 4 - hover - art_bow_pickup.height;                           /* the bow's top edge */
    const int middle = top + art_bow_pickup.height / 2;
    beacon(renderer, cx, top + 4, time);                                                    /* the pillar rises from the bow, not behind it: the bow must read */
    breathe(renderer, sheet, cx, middle, time, item->base.x);
    lighting_glow(renderer, &sheet->lighting, GLOW_GHOST, cx, floor_y - 3, (int)(90.0f + 30.0f * (0.5f + 0.5f * sinf(time * 3.1f))));
    fill_row(renderer, cx - 11, floor_y - 2, 22, 0x3e2a1e);                                 /* the plank it stands on */
    fill_row(renderer, cx - 10, floor_y - 3, 20, 0x6e5238);
    fill_row(renderer, cx - 8, floor_y - 3, 7, 0xa8865a);
    wreck_art_draw_inked(renderer, cx - art_bow_pickup.width / 2, top, art_bow_pickup.rows, art_bow_pickup.height, false, k_bow_keys, INK);
    for (int k = 0; k < 4; k++) {                                                           /* four stars circle it, twinkling */
        const float a = time * 1.7f + (float)k * 1.5708f;
        const int x = cx + (int)lroundf(cosf(a) * (15.0f + 2.0f * sinf(time * 2.0f + (float)k)));
        const int y = middle + (int)lroundf(sinf(a) * 9.0f) - 2;
        if (((int)floorf(time * 5.0f + (float)k * 1.3f) % 3) != 0) {
            sparkle(renderer, x, y, k & 1 ? 2 : 1, k & 1 ? GHOST_GLOW : 0xffffff);
        }
    }
    static const char *const k_marker[6] = { ".NNNNNNN.", "NTTTTTTTN", ".NgggggN.", "..NgggN..", "...NgN...", "....N...." };
    static const WreckKey k_marker_keys[] = { { 'N', 0x0c2a1c }, { 'T', 0xd8ffe8 }, { 'g', 0x6dffa0 }, { 0, 0 } };
    const int bob = (int)floorf(1.5f + 1.5f * sinf(time * 4.2f));
    wreck_art_draw(renderer, cx - 4, top - 11 - bob, k_marker, 6, false, k_marker_keys);     /* a bobbing arrow: take it */
}

/* The bow sits this much nearer his torso than his hand (the user, 2026-12-18: "slightly closer, only a tiny little bit"). */
#define BOW_PULL_IN_PX 1

void draw_held_bow(SDL_Renderer *renderer, const SpriteSheet *sheet, const Player *player, int origin_x, float time)
{
    if (!player->has_lantern || !player->lantern_is_bow) {
        return;
    }
    const Vec2 hand = player_lantern_hand(player);
    const int x = origin_x + to_pixel(hand.x);
    const int y = to_pixel(hand.y);
    const bool left = player->facing < 0;
    breathe(renderer, sheet, x + player->facing * (3 - BOW_PULL_IN_PX), y, time, 0.0f);
    wreck_art_draw_inked(renderer, left ? x - art_bow_held.width + 1 + BOW_PULL_IN_PX : x - 1 - BOW_PULL_IN_PX, y - art_bow_held.height / 2, art_bow_held.rows, art_bow_held.height, left, k_bow_keys, INK);
}

void draw_bow_arrow(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const Fx *fx, int origin_x, float time)
{
    const Fireball *ball = &game->fireball;
    const Rect box = fireball_rect(ball);
    const int cx = origin_x + to_pixel(box.x + box.w / 2.0f);
    const int cy = to_pixel(box.y + box.h / 2.0f);
    const bool left = ball->dir < 0;
    const float fade = ball->state == FIREBALL_FLARE ? 1.0f - ball->age / FIREBALL_BURST_TIME : 1.0f;
    if (ball->state == FIREBALL_FLYING) {                                                   /* a short ghost streak behind it */
        for (int age = 6; age >= 2; age--) {
            Vec2 at;
            if (fx_fireball_trail(fx, age, &at)) {
                fill_square(renderer, age < 4 ? GHOST_GLOW : 0x2fa070, origin_x + to_pixel(at.x), to_pixel(at.y), age < 4 ? 2 : 1);
            }
        }
    }
    wreck_art_draw_inked(renderer, cx - art_bow_arrow.width / 2, cy - art_bow_arrow.height / 2, art_bow_arrow.rows, art_bow_arrow.height, left, k_bow_keys, INK);
    lighting_glow(renderer, &sheet->lighting, GLOW_GHOST, cx, cy, (int)((PRESENT_GLOW_STRENGTH + 14.0f * sinf(time * 1.7f)) * fade));
}

/*
 * draw_fan.[ch] - The Silver Crane Fan (see draw_fan.h).
 */
#include "render/draw_fan.h"

#include <math.h>

#include "core/mathutil.h"
#include "core/tuning.h"
#include "player/player_lantern.h"
#include "render/draw_util.h"
#include "render/fan_art.h"
#include "render/hot_puff.h"
#include "render/lighting.h"
#include "render/paint.h"

#define INK         0x0e1622
#define WIND_HI     0xffffff
#define WIND        0xc8fff0
#define WIND_SH     0x3a8c94
#define GUST_FRAMES 5

void draw_fan_icon(SDL_Renderer *renderer, int x, int y)
{
    hot_art_draw(renderer, &art_fan_icon, k_fan_keys, x, y, false, INK);
}

static void glint(SDL_Renderer *renderer, int x, int y, int size)
{
    fill_square(renderer, WIND_HI, x, y, 1);
    for (int k = 1; k <= size; k++) {
        const uint32_t rgb = k == size ? WIND : WIND_HI;
        fill_square(renderer, rgb, x + k, y, 1);
        fill_square(renderer, rgb, x - k, y, 1);
        fill_square(renderer, rgb, x, y + k, 1);
        fill_square(renderer, rgb, x, y - k, 1);
    }
}

void draw_fan_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time)
{
    if (!item->active || !item->fan) {
        return;
    }
    const int cx = origin_x + to_pixel(item->base.x);
    if (cx > view_w + 40 || cx < -40) {
        return;
    }
    const int floor_y = to_pixel(item->base.y);
    lighting_glow(renderer, &sheet->lighting, GLOW_SPIRIT, cx, floor_y - 18, (int)(96.0f + 22.0f * sinf(time * 1.9f)));
    hot_art_draw(renderer, &art_fan_rock, k_fan_keys, cx, floor_y - 1, false, INK);
    hot_art_draw(renderer, &art_fan_open, k_fan_keys, cx - 1, floor_y - 13, false, INK);
    static const int k_at[4][2] = { { -20, -26 }, { 21, -22 }, { 9, -38 }, { -13, -9 } };
    for (int k = 0; k < 4; k++) {                                       /* sparkles waking one after another round it */
        const float t = fmodf(time * 0.9f + 0.6f + (float)k * 0.09f, 1.0f);       /* (none on the first tick) */
        if (t < 0.55f) {
            glint(renderer, cx + k_at[k][0], floor_y + k_at[k][1], t < 0.18f ? 1 : (t < 0.36f ? 3 : 2));
        }
    }
}

void draw_held_fan(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, float time)
{
    const Player *player = &game->player;
    (void)sheet;
    (void)time;
    if (!player->has_lantern || !player->lantern_is_fan) {
        return;
    }
    const bool left = player->facing < 0;
    const Vec2 hand = player_lantern_hand(player);
    const int x = origin_x + to_pixel(hand.x);
    const int y = to_pixel(hand.y);
    if (player->gliding) {                                               /* gliding: the raised arm holds it over his head */
        const int cx = origin_x + to_pixel(player->body.pos.x + player->body.size.x / 2.0f) + player->facing * 3;
        hot_art_draw(renderer, &art_fan_canopy, k_fan_keys, cx, to_pixel(player->body.pos.y) - 2, left, INK);
    } else if (player->punch_timer > 0.0f) {                            /* a cast: it snaps open */
        const float t = 1.0f - player->punch_timer / PLAYER_PUNCH_DURATION;
        const HotArt *art = t < 0.20f ? &art_fan_sliver : (t < 0.34f ? &art_fan_half : &art_fan_swung);       /* up and opening, then flicked forward */
        hot_art_draw(renderer, art, k_fan_keys, x + player->facing * (art == &art_fan_swung ? 4 : 8), y + (art == &art_fan_swung ? 1 : -1), left, INK);
    } else {
        hot_art_draw(renderer, &art_fan_closed, k_fan_keys, x, y, left, INK);
    }
}

/* One curling wind line: it runs ahead `reach` px on a gentle wave and ends rolled up on itself, a dark edge under it so it reads against pale steam. */
static void wind_line(SDL_Renderer *renderer, int x, int y, int dir, float reach, float lift, float curl, float phase, float from)
{
    const int steps = (int)(reach * 1.0f) + 26;
    int px = 0, py = 0;
    for (int i = 0; i < steps; i++) {
        float ax, ay;
        if ((float)i < reach) {
            const float t = (float)i / reach;
            ax = (float)i;
            ay = -lift * t * t + sinf(t * 8.5f + phase * 1.7f) * 3.6f * sinf(t * 3.14159f);
        } else {
            const float a = (float)(i - (int)reach) / 26.0f * 5.4f;           /* the curl */
            const float r = curl * (1.0f - a / 7.5f);
            const float side = lift >= 0.0f ? 1.0f : -1.0f;
            ax = reach + sinf(a) * r;
            ay = -lift - side * (curl - cosf(a) * r) + sinf(5.0f + phase) * 0.0f;
        }
        if ((float)i < reach * from) {
            continue;
        }
        const int nx = x + dir * (int)lroundf(ax), ny = y + (int)lroundf(ay);
        if (nx == px && ny == py) {
            continue;
        }
        px = nx;
        py = ny;
        const bool tail = (float)i < reach * (from + 0.25f);
        if (tail && (i & 1) != 0) {
            continue;
        }
        const float along = (float)i / reach;
        const bool thick = along > 0.45f && along < 0.95f;
        fill_square(renderer, WIND_SH, nx, ny + (thick ? 2 : 1), 1);
        if (thick) {
            fill_square(renderer, WIND, nx, ny + 1, 1);
        }
        fill_square(renderer, along > 0.55f ? WIND_HI : WIND, nx, ny, 1);
    }
}

void draw_fan_gust(SDL_Renderer *renderer, const Game *game, int origin_x, float time)
{
    const FanGust *gust = &game->hotsprings.gust;
    (void)time;
    if (!gust->active) {
        return;
    }
    const float length = gust->charged ? FAN_CHARGED_TIME : FAN_GUST_TIME;
    const int frame = clampi((int)(gust->age / length * (float)GUST_FRAMES), 0, GUST_FRAMES - 1);
    const float grown = 0.30f + 0.175f * (float)frame;                  /* five frames: reaching out... */
    const float from = frame < 3 ? 0.0f : (float)(frame - 2) * 0.28f;   /* ...then thinning away from the fan's end */
    const int x = origin_x + to_pixel(gust->pos.x);
    const int y = to_pixel(gust->pos.y);
    if (gust->charged) {
        static const struct { int y; float reach, lift, curl; } k_wide[] = {
            { -26, 196.0f, 34.0f, 10.0f }, { -10, 244.0f, 16.0f, 12.0f }, { 0, 150.0f, -3.0f, 6.0f }, { 9, 226.0f, -14.0f, 11.0f }, { 18, 130.0f, -28.0f, 8.0f },
        };
        const float fade = 1.0f - 0.16f * (float)frame;
        for (int k = 0; k < 26; k++) {                                  /* the steam it tears up and flings ahead, a widening wedge */
            const float u = fmodf((float)k * 0.137f + gust->age * 1.4f, 1.0f);
            const float out = 24.0f + u * 230.0f * grown;
            const int side = k % 2 == 0 ? -1 : 1;
            hot_puff(renderer, x + gust->dir * (int)out, y + side * (int)((float)(6 + (k * 7) % 29) * (0.3f + u)), 3.0f + u * 6.0f, 0.55f, 0.55f * fade * (1.0f - u * 0.6f), &k_hot_steam, (uint32_t)k);
        }
        for (int k = 0; k < (int)(sizeof k_wide / sizeof k_wide[0]); k++) {
            wind_line(renderer, x + gust->dir * (k % 3) * 12, y + k_wide[k].y / 2, gust->dir, k_wide[k].reach * grown, k_wide[k].lift * grown, k_wide[k].curl, (float)k * 1.3f, from);
        }
        return;
    }
    static const struct { int y; float reach, lift, curl; } k_lines[] = { { -8, 62.0f, 14.0f, 6.0f }, { -1, 82.0f, 2.0f, 5.0f }, { 6, 58.0f, -10.0f, 6.0f } };
    for (int k = 0; k < 3; k++) {
        wind_line(renderer, x + gust->dir * k * 3, y + k_lines[k].y, gust->dir, k_lines[k].reach * grown, k_lines[k].lift * grown, k_lines[k].curl, (float)k * 2.0f, from);
    }
}

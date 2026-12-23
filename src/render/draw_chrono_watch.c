/*
 * draw_chrono_watch.[ch] - The Chrono Pocket Watch (see draw_chrono_watch.h).
 */
#include "render/draw_chrono_watch.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "player/player_lantern.h"
#include "render/clock_watch_art.h"
#include "render/draw_util.h"
#include "render/lighting.h"
#include "render/shape_canvas.h"

#define GOLD_LIGHT 0xffe9a0
#define HELD_MID   4           /* in the held picture: the column of the fist */
#define HELD_ROW   5           /* ...and its row */
#define HELD_H     18

static void glint(SDL_Renderer *renderer, int x, int y)
{
    fill_square(renderer, 0xffffff, x, y, 1);
    fill_square(renderer, GOLD_LIGHT, x + 1, y, 1);
    fill_square(renderer, GOLD_LIGHT, x - 1, y, 1);
    fill_square(renderer, GOLD_LIGHT, x, y + 1, 1);
    fill_square(renderer, GOLD_LIGHT, x, y - 1, 1);
}

void draw_chrono_watch_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time)
{
    if (!item->active || !item->watch) {
        return;
    }
    const int cx = origin_x + to_pixel(item->base.x);
    if (cx > view_w + 30 || cx < -30) {
        return;
    }
    const int floor_y = to_pixel(item->base.y);
    static const int k_swing[4] = { 0, 1, 0, 2 };
    const int frame = k_swing[(int)(time * 2.2f) % 4];
    lighting_glow(renderer, &sheet->lighting, GLOW_FIRE, cx + 6, floor_y - 15, (int)(96.0f + 20.0f * sinf(time * 2.0f)));
    clock_art_draw(renderer, &art_watch_hang[frame], k_watch_keys, WATCH_HANG_MID, WATCH_HANG_H, cx, floor_y);
    for (int k = 0; k < 3; k++) {                                                           /* glints twinkling round it */
        if ((int)floorf(time * 4.0f + (float)k * 1.3f) % 4 == 1) {
            const float a = (float)k * 2.1f + time * 0.6f;
            glint(renderer, cx + 6 + (int)lroundf(cosf(a) * 13.0f), floor_y - 15 + (int)lroundf(sinf(a) * 11.0f));
        }
    }
}

void draw_held_chrono_watch_at(SDL_Renderer *renderer, int x, int y, int dir, int opening)
{
    const int radius = HELD_H;
    shape_begin(radius);
    clock_art_stamp(&art_watch_held[clampi(opening, 0, 2)], k_watch_keys, HELD_MID, HELD_ROW, 0, dir);
    shape_end(renderer, x, y, CLOCK_INK, CLOCK_RIM);
}

void draw_held_chrono_watch(SDL_Renderer *renderer, const SpriteSheet *sheet, const Player *player, int origin_x)
{
    if (!player->has_lantern || !player->lantern_is_watch) {
        return;
    }
    const Vec2 hand = player_lantern_hand(player);
    const int dir = player->facing == FACING_LEFT ? -1 : 1;
    lighting_glow(renderer, &sheet->lighting, GLOW_FIRE, origin_x + to_pixel(hand.x), to_pixel(hand.y) + 6, 46);
    draw_held_chrono_watch_at(renderer, origin_x + to_pixel(hand.x), to_pixel(hand.y), dir, 2);     /* open-faced in his hand */
}

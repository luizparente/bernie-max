/*
 * draw_clock_mice.[ch] - The clock-mice (see draw_clock_mice.h).
 */
#include "render/draw_clock_mice.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/clock_mouse_art.h"

#define FRET_RATE  1.6f        /* trapped: how often it changes where it looks */

void draw_mouse_at(SDL_Renderer *renderer, const Villager *mouse, int sx, int floor_y, float time)
{
    static const WreckKey *const k_vests[VILLAGER_VARIANTS] = { k_mouse_keys_0, k_mouse_keys_1, k_mouse_keys_2, k_mouse_keys_3 };
    const VillagerPose pose = villager_pose(mouse);
    const WreckKey *keys = k_vests[pose.variant % VILLAGER_VARIANTS];
    const ClockFrame *frame = &art_mouse_case[(int)(time * FRET_RATE + (float)pose.variant) % 3];
    int shake = 0;
    if (pose.state == VILLAGER_CRACKING) {
        frame = &art_mouse_crack;
        shake = ((int)floorf(time * 50.0f) % 3) - 1;
    } else if (pose.state == VILLAGER_FREE) {
        frame = &art_mouse_free[pose.hop > 3.0f ? 1 : (pose.hop > 0.0f ? 2 : 0)];
        floor_y -= to_pixel(pose.hop);
    }
    clock_art_draw(renderer, frame, keys, MOUSE_ART_MID, MOUSE_ART_UP, sx + shake, floor_y);
}

void draw_clock_mice(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *mouse = &game->villagers.items[i];
        const int sx = origin_x + to_pixel(mouse->feet.x);
        if (mouse->active && sx > -MOUSE_ART_MID - 2 && sx < view_w + MOUSE_ART_MID + 2) {
            draw_mouse_at(renderer, mouse, sx, to_pixel(mouse->feet.y), time);
        }
    }
}

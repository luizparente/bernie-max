/*
 * draw_snow_monkeys.[ch] - The Hot Springs' captive baby snow monkeys (see draw_snow_monkeys.h).
 */
#include "render/draw_snow_monkeys.h"

#include <math.h>

#include "render/draw_util.h"
#include "render/snow_monkey_art.h"

#define INK     0x0e1622
#define DROP    0xc8fff0
#define DROP_SH 0x4aa8b4

void draw_snow_monkey_at(SDL_Renderer *renderer, const Villager *monkey, int sx, int floor_y, float time)
{
    const VillagerPose pose = villager_pose(monkey);
    const float beat = time + (float)pose.variant * 0.7f;
    if (pose.state == VILLAGER_ICED) {
        const bool blink = fmodf(beat, 2.6f) > 2.4f;
        const int shiver = fmodf(beat, 1.7f) < 0.3f ? ((int)(beat * 24.0f) & 1) : 0;      /* it trembles now and then */
        hot_art_draw(renderer, blink ? &art_snow_monkey_caged1 : &art_snow_monkey_caged0, k_snow_monkey_keys, sx + shiver, floor_y - 1, false, INK);
        return;
    }
    if (pose.state == VILLAGER_CRACKING) {
        hot_art_draw(renderer, pose.crack < 0.5f ? &art_snow_monkey_crack0 : &art_snow_monkey_crack1, k_snow_monkey_keys, sx, floor_y - 1, false, INK);
        return;
    }
    const int hop = (int)lroundf(pose.hop);
    hot_art_draw(renderer, hop > 1 ? &art_snow_monkey_free0 : &art_snow_monkey_free1, k_snow_monkey_keys, sx, floor_y - 1 - hop, false, INK);
    const float t = fmodf(beat * 1.6f, 1.0f);                          /* it splashes: drops thrown out to both sides */
    for (int k = 0; k < 6; k++) {
        const int side = k % 2 == 0 ? 1 : -1;
        const int x = sx + side * (10 + (int)(t * (float)(4 + k)));
        const int y = floor_y - 2 - (int)(t * (1.0f - t) * (float)(30 + 9 * k));
        fill_square(renderer, DROP, x, y, 1);
        fill_square(renderer, DROP_SH, x, y + 1, 1);
    }
}

void draw_snow_monkeys(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *monkey = &game->villagers.items[i];
        if (!monkey->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(monkey->feet.x);
        if (sx < -24 || sx > view_w + 24) {
            continue;
        }
        draw_snow_monkey_at(renderer, monkey, sx, to_pixel(monkey->feet.y), time);
    }
}

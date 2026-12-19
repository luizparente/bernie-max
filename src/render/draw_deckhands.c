/*
 * draw_deckhands.[ch] - The Icebound Wreck's trapped deckhands (see draw_deckhands.h).
 */
#include "render/draw_deckhands.h"

#include <math.h>

#include "core/config.h"
#include "render/deckhand_art.h"
#include "render/draw_util.h"

#define SAILOR_W 16
#define SAILOR_H 28
#define NET_W    24
#define NET_H    36

void draw_deckhand_at(SDL_Renderer *renderer, const Villager *hand, int sx, int sy, float time)
{
    const VillagerPose pose = villager_pose(hand);
    const WreckKey *keys = k_deckhand_keys[pose.variant % DECKHAND_COLOURINGS];
    if (pose.state == VILLAGER_FREE) {
        const int hop = (int)floorf(pose.hop + 0.5f);
        const bool wave = (((int)floorf(time * 6.0f)) & 1) == 0;
        wreck_art_draw(renderer, sx - art_remnants.width / 2, sy - art_remnants.height, art_remnants.rows, art_remnants.height, false, keys);      /* the cords he left on the deck */
        const ShapeArt *frame = wave ? &art_sailor_free_a : &art_sailor_free_b;
        wreck_art_draw(renderer, sx - SAILOR_W / 2, sy - SAILOR_H - hop, frame->rows, frame->height, false, keys);
        return;
    }
    const bool cracking = pose.state == VILLAGER_CRACKING;
    const int jolt = cracking ? ((int)floorf(time * 50.0f) % 3) - 1 : 0;                          /* the cracking net shakes */
    const int sway = cracking ? 0 : (int)lroundf(sinf(time * 2.2f + (float)pose.variant) * 0.7f);   /* ...the whole one swings a little with the ship */
    wreck_art_draw(renderer, sx - SAILOR_W / 2 + jolt, sy - SAILOR_H, art_sailor_trapped.rows, art_sailor_trapped.height, false, keys);
    const ShapeArt *net = cracking ? &art_net_torn : &art_net_whole;
    wreck_art_draw(renderer, sx - NET_W / 2 + jolt + sway, sy - NET_H, net->rows, net->height, false, keys);
}

void draw_deckhands(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *hand = &game->villagers.items[i];
        const int sx = origin_x + to_pixel(hand->feet.x);
        if (hand->active && sx > -DECKHAND_REACH_X - 2 && sx < view_w + DECKHAND_REACH_X + 2) {
            draw_deckhand_at(renderer, hand, sx, to_pixel(hand->feet.y), time);
        }
    }
}

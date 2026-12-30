/*
 * draw_held_things.[ch] - The item in Bernie's hand (see draw_held_things.h).
 */
#include "render/draw_held_things.h"

#include "render/draw_bell_staff.h"
#include "render/draw_boomerang.h"
#include "render/draw_bow.h"
#include "render/draw_cannon.h"
#include "render/draw_chrono_watch.h"
#include "render/draw_fan.h"
#include "render/draw_fire_lantern.h"
#include "render/draw_harpoon.h"
#include "render/draw_holly_shield.h"
#include "render/draw_miner_torch.h"
#include "render/draw_reins.h"
#include "render/draw_sunlight_mirror.h"
#include "render/draw_yoyo.h"

void draw_held_things(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const BernieAnim *anim, int origin_x, float time)
{
    const Player *player = &game->player;
    const bool rope_out = (game->fireball.kind == FIREBALL_LASSO && fireball_present(&game->fireball)) || player->swinging;
    draw_held_boomerang(renderer, sheet, player, anim, origin_x, time);
    draw_held_fire_lantern(renderer, sheet, player, origin_x, time);
    draw_held_cannon(renderer, sheet, player, origin_x, time);
    draw_yoyo(renderer, sheet, game, origin_x, time);
    draw_held_bell(renderer, sheet, player, origin_x, time);
    draw_held_bow(renderer, sheet, player, origin_x, time);
    draw_held_harpoon(renderer, sheet, game, origin_x, time);
    draw_held_shield(renderer, sheet, player, origin_x, time);
    draw_held_chrono_watch(renderer, sheet, player, origin_x);
    draw_held_reins(renderer, sheet, player, origin_x, time, rope_out);
    draw_held_torch(renderer, sheet, player, origin_x, time);
    draw_held_fan(renderer, sheet, game, origin_x, time);
    draw_held_sunlight_mirror(renderer, sheet, game, origin_x, time);
}

/*
 * game_springs.[ch] - The gumdrop springs and the world (see game_springs.h).
 */
#include "world/game_springs.h"

#include <math.h>

#define FEET_STRIP_PX 12.0f      /* deeper than a fall's longest step, so a fast landing cannot skip the cap */

void game_update_springs(Game *game, float fall_before)
{
    springs_update(&game->springs);
    Player *player = &game->player;
    const Rect body = body_rect(&player->body);
    const Rect feet = { body.x, body.y + body.h - FEET_STRIP_PX, body.w, FEET_STRIP_PX };
    const float boost = springs_bounce(&game->springs, feet, fmaxf(fall_before, player->body.vel.y));
    if (boost > 0.0f) {
        player->body.vel.y = -boost;
        player->on_ground = false;
        player->jumping = false;
        player->somersaulting = false;
        player->somersault_used = false;
        player->coyote_timer = 0.0f;
    }
}

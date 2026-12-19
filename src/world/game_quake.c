/*
 * game_quake.c - The earthquake and the people it shakes (see game_quake.h).
 */
#include "world/game_quake.h"

#include "core/tuning.h"
#include "world/game_stage_clear.h"

static void shake(Player *who, float push, bool heave)
{
    who->wind_push = push;
    if (heave && who->on_ground && !who->climbing) {
        who->body.vel.y = -QUAKE_HOP_SPEED_PX;
        who->on_ground = false;
    }
}

void game_update_quake(Game *game)
{
    Quake *quake = &game->quake;
    quake_update(quake, game_stage_cleared(game));
    if (quake->interval <= 0.0f) {
        return;
    }
    const float push = quake_sway(quake) * QUAKE_PUSH_PX;
    const bool heave = (quake->events & QUAKE_EVENT_HEAVE) != 0;
    shake(&game->player, push, heave);
    if (game->claire.present) {
        shake(&game->claire.player, push, heave);
    }
}

/*
 * sfx_harpoon.[ch] - The Narwhal Harpoon's bite into a wall, the crash of a cracked wall giving way and a step letting go (the throw and the hit are in sfx_fireball.c, the pickup in sfx_pickups.c).
 */
#include "sound/sfx_harpoon.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_harpoon(Sfx *sfx, const Game *game)
{
    if (!game->falls.present) {
        return;
    }
    const Fireball *fireball = &game->fireball;
    const float x = fireball->pos.x;
    if (fireball->events & FIREBALL_EVENT_STUCK) {
        sfx_emit(sfx, game, SOUND_HARPOON_STICK, x, SPREAD);
    }
    if (fireball->events & FIREBALL_EVENT_PIERCED) {
        sfx_emit(sfx, game, SOUND_HARPOON_PIERCE, x, SPREAD);
    }
    if (game->harpoon_steps.events & HARPOON_STEP_EVENT_GONE) {
        sfx_emit(sfx, game, SOUND_HARPOON_STEP_GONE, sfx_player_x(game), SPREAD);
    }
}

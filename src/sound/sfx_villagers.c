/*
 * sfx_villagers.[ch] - The trapped gingerbread folk (see sfx_villagers.h).
 */
#include "sound/sfx_villagers.h"

#include "sound/sfx_emit.h"

#define SFX_VILLAGER_PITCH_SPREAD 0.1f

void sfx_observe_villagers(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *villager = &game->villagers.items[i];
        if (!villager->active) {
            continue;
        }
        if (villager->events & VILLAGER_EVENT_CRACK) {
            sfx_emit(sfx, game, SOUND_VILLAGER_CRACK, villager->feet.x, SFX_VILLAGER_PITCH_SPREAD);
        }
        if (villager->events & VILLAGER_EVENT_FREED) {
            sfx_emit(sfx, game, SOUND_VILLAGER_FREED, villager->feet.x, SFX_VILLAGER_PITCH_SPREAD);
        }
        if (villager->events & VILLAGER_EVENT_CHEER) {
            sfx_emit(sfx, game, SOUND_VILLAGER_CHEER, villager->feet.x, SFX_VILLAGER_PITCH_SPREAD);
        }
    }
    if (game->villagers.reward_event) {
        sfx_emit(sfx, game, SOUND_VILLAGERS_FREED, sfx_player_x(game), 0.0f);
    }
}

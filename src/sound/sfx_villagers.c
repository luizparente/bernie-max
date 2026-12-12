/*
 * sfx_villagers.[ch] - The trapped gingerbread folk (see sfx_villagers.h).
 */
#include "sound/sfx_villagers.h"

#include "sound/sfx_emit.h"

#define SFX_VILLAGER_PITCH_SPREAD 0.1f

/* The village's folk and the workshop's elves have their own sounds. */
static const SoundId k_crack[2] = { SOUND_VILLAGER_CRACK, SOUND_CAGE_CRACK };
static const SoundId k_freed[2] = { SOUND_VILLAGER_FREED, SOUND_ELF_FREED };
static const SoundId k_cheer[2] = { SOUND_VILLAGER_CHEER, SOUND_ELF_CHEER };
static const SoundId k_all[2] = { SOUND_VILLAGERS_FREED, SOUND_ELVES_FREED };

void sfx_observe_villagers(Sfx *sfx, const Game *game)
{
    const int set = game->params.theme == LEVEL_THEME_WORKSHOP ? 1 : 0;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *villager = &game->villagers.items[i];
        if (!villager->active) {
            continue;
        }
        if (villager->events & VILLAGER_EVENT_CRACK) {
            sfx_emit(sfx, game, k_crack[set], villager->feet.x, SFX_VILLAGER_PITCH_SPREAD);
        }
        if (villager->events & VILLAGER_EVENT_FREED) {
            sfx_emit(sfx, game, k_freed[set], villager->feet.x, SFX_VILLAGER_PITCH_SPREAD);
        }
        if (villager->events & VILLAGER_EVENT_CHEER) {
            sfx_emit(sfx, game, k_cheer[set], villager->feet.x, SFX_VILLAGER_PITCH_SPREAD);
        }
    }
    if (game->villagers.reward_event) {
        sfx_emit(sfx, game, k_all[set], sfx_player_x(game), 0.0f);
    }
}

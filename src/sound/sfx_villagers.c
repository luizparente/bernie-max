/*
 * sfx_villagers.[ch] - The trapped gingerbread folk (see sfx_villagers.h).
 */
#include "sound/sfx_villagers.h"

#include "sound/sfx_emit.h"

#define SFX_VILLAGER_PITCH_SPREAD 0.1f

/* The village's folk, the stables' calves (last), the workshop's elves, the pass's travelers, the wreck's deckhands and the mine's miners have their own sounds. */
static const SoundId k_crack[6] = { SOUND_VILLAGER_CRACK, SOUND_CAGE_CRACK, SOUND_TRAVELER_CRACK, SOUND_DECKHAND_CRACK, SOUND_ROCK_LAND, SOUND_CALF_CRACK };
static const SoundId k_freed[6] = { SOUND_VILLAGER_FREED, SOUND_ELF_FREED, SOUND_TRAVELER_FREED, SOUND_DECKHAND_FREED, SOUND_MINER_CHEER, SOUND_CALF_FREED };
static const SoundId k_cheer[6] = { SOUND_VILLAGER_CHEER, SOUND_ELF_CHEER, SOUND_TRAVELER_CHEER, SOUND_DECKHAND_CHEER, SOUND_MINER_HOORAY, SOUND_CALF_BLEAT };
static const SoundId k_all[6] = { SOUND_VILLAGERS_FREED, SOUND_ELVES_FREED, SOUND_TRAVELERS_FREED, SOUND_DECKHANDS_FREED, SOUND_MINERS_FREED, SOUND_CALVES_FREED };

void sfx_observe_villagers(Sfx *sfx, const Game *game)
{
    const int set = game->stables.present ? 5 : game->mine.present ? 4 : (game->wreck.present ? 3 : (game->pass.present ? 2 : (game->params.theme == LEVEL_THEME_WORKSHOP ? 1 : 0)));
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

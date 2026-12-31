/*
 * sfx_villagers.[ch] - The trapped gingerbread folk (see sfx_villagers.h).
 */
#include "sound/sfx_villagers.h"

#include "sound/sfx_emit.h"

#define SFX_VILLAGER_PITCH_SPREAD 0.1f

/* The village's folk, the workshop's elves, the pass's travelers, the wreck's deckhands, the mine's miners, the fort's pups, the stables' calves, the falls' seal pups the tower's clock-mice, the springs' snow monkeys and the halls' snow-fairies (last) have their own sounds. */
static const SoundId k_crack[11] = { SOUND_VILLAGER_CRACK, SOUND_CAGE_CRACK, SOUND_TRAVELER_CRACK, SOUND_DECKHAND_CRACK, SOUND_ROCK_LAND, SOUND_PUP_FREE, SOUND_CALF_CRACK, SOUND_SEAL_CRACK, SOUND_MOUSE_CRACK, SOUND_MONKEY_CRACK, SOUND_FAIRY_CRACK };
static const SoundId k_freed[11] = { SOUND_VILLAGER_FREED, SOUND_ELF_FREED, SOUND_TRAVELER_FREED, SOUND_DECKHAND_FREED, SOUND_MINER_CHEER, SOUND_PUP_BARK, SOUND_CALF_FREED, SOUND_SEAL_FREED, SOUND_MOUSE_FREED, SOUND_MONKEY_FREED, SOUND_FAIRY_FREED };
static const SoundId k_cheer[11] = { SOUND_VILLAGER_CHEER, SOUND_ELF_CHEER, SOUND_TRAVELER_CHEER, SOUND_DECKHAND_CHEER, SOUND_MINER_HOORAY, SOUND_PUP_BARK, SOUND_CALF_BLEAT, SOUND_SEAL_CHEER, SOUND_MOUSE_CHEER, SOUND_MONKEY_CHEER, SOUND_FAIRY_CHEER };
static const SoundId k_all[11] = { SOUND_VILLAGERS_FREED, SOUND_ELVES_FREED, SOUND_TRAVELERS_FREED, SOUND_DECKHANDS_FREED, SOUND_MINERS_FREED, SOUND_PUP_BARK, SOUND_CALVES_FREED, SOUND_SEALS_FREED, SOUND_MICE_FREED, SOUND_MONKEYS_FREED, SOUND_FAIRIES_FREED };

void sfx_observe_villagers(Sfx *sfx, const Game *game)
{
    const int set = game->halls.present ? 10 : game->hotsprings.present ? 9 : game->clocktower.present ? 8 : game->falls.present ? 7 : game->stables.present ? 6 : game->fort.present ? 5 : game->mine.present ? 4 : (game->wreck.present ? 3 : (game->pass.present ? 2 : (game->params.theme == LEVEL_THEME_WORKSHOP ? 1 : 0)));
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *villager = &game->villagers.items[i];
        if (!villager->active) {
            continue;
        }
        if (villager->events & VILLAGER_EVENT_CRACK) {
            sfx_emit(sfx, game, k_crack[set], villager->feet.x, SFX_VILLAGER_PITCH_SPREAD);
        }
        if (villager->events & VILLAGER_EVENT_FREED) {
            sfx_emit(sfx, game, villager->barney ? SOUND_BARNEY_BARK : k_freed[set], villager->feet.x, SFX_VILLAGER_PITCH_SPREAD);
        }
        if (villager->events & VILLAGER_EVENT_CHEER) {
            sfx_emit(sfx, game, k_cheer[set], villager->feet.x, SFX_VILLAGER_PITCH_SPREAD);
        }
    }
    if (game->villagers.reward_event) {
        sfx_emit(sfx, game, k_all[set], sfx_player_x(game), 0.0f);
    }
}

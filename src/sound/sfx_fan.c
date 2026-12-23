/*
 * sfx_fan.[ch] - The Silver Crane Fan (in any stage: it is carried on) and what it sets going: the steam curtain, the bamboo gate, the buns and charms.
 */
#include "sound/sfx_fan.h"

#include <stddef.h>

#include "sound/sfx_emit.h"

#define SPREAD 0.06f

void sfx_observe_fan(Sfx *sfx, const Game *game)
{
    static const struct { uint8_t event; SoundId sound; } k_cues[] = {
        { HOT_EVENT_GUST, SOUND_FAN_GUST }, { HOT_EVENT_GUST_WIDE, SOUND_FAN_GALE }, { HOT_EVENT_GLIDE, SOUND_FAN_GLIDE },
        { HOT_EVENT_CURTAIN, SOUND_CURTAIN_PART }, { HOT_EVENT_GATE, SOUND_BAMBOO_GATE }, { HOT_EVENT_BUN, SOUND_BUN_COIN }, { HOT_EVENT_CHARM, SOUND_SPRING_CHARM },
    };
    for (size_t c = 0; c < sizeof k_cues / sizeof k_cues[0]; c++) {
        if (game->hotsprings.events & k_cues[c].event) {
            sfx_emit(sfx, game, k_cues[c].sound, sfx_player_x(game), SPREAD);
        }
    }
}

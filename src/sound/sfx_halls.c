/*
 * sfx_halls.[ch] - The palace itself (see sfx_halls.h).
 */
#include "sound/sfx_halls.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.08f

void sfx_observe_halls(Sfx *sfx, const Game *game)
{
    static const SoundId k_sounds[HEV_COUNT] = {
        [HEV_PANEL_WARN] = SOUND_HALLS_PANEL_WARN,
        [HEV_PANEL_SLAM] = SOUND_HALLS_PANEL_SLAM,
        [HEV_PANEL_OPEN] = SOUND_HALLS_PANEL_OPEN,
        [HEV_LEVER] = SOUND_HALLS_LEVER,
        [HEV_SOCKET] = SOUND_SOCKET_LIT,
        [HEV_BRIDGE] = SOUND_HALLS_BRIDGE,
        [HEV_SHATTER] = SOUND_HALLS_SHATTER,
        [HEV_COIN] = SOUND_HALLS_COIN,
        [HEV_SWEEP] = SOUND_HALLS_SWEEP,
        [HEV_BEAM_ON] = SOUND_HALLS_BEAM_ON,
        [HEV_ICICLE] = SOUND_HALLS_ICICLE,
        [HEV_SPIKES] = SOUND_HALLS_SPIKES,
        [HEV_WARP] = SOUND_HALLS_WARP,
        [HEV_LOFT] = SOUND_HALLS_WARP,                      /* the hidden mirror appears */
        [HEV_FINALE] = SOUND_COURTIER_BOW,                  /* the court bows */
        [HEV_MIRROR_BREAK] = SOUND_HALLS_MIRRORS_BREAK,
    };
    for (int i = 0; game->halls.present && i < game->halls.event_count; i++) {
        const HallsEvent *event = &game->halls.events[i];
        sfx_emit(sfx, game, k_sounds[event->what], event->at.x, SPREAD);
    }
}

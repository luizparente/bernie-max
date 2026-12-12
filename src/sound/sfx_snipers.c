/*
 * sfx_snipers.[ch] - The Icing Snipers (see sfx_snipers.h).
 */
#include "sound/sfx_snipers.h"

#include "sound/sfx_emit.h"

#define SFX_SNIPER_PITCH_SPREAD 0.1f

void sfx_observe_snipers(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_SNIPERS; i++) {
        const Sniper *sniper = &game->snipers.items[i];
        if (sniper->events & SNIPER_EVENT_FIRE) {
            sfx_emit(sfx, game, SOUND_SNIPER_FIRE, sniper->feet.x, SFX_SNIPER_PITCH_SPREAD);
        }
        if (sniper->events & SNIPER_EVENT_CRUMBLED) {
            sfx_emit(sfx, game, SOUND_SNIPER_CRUMBLE, sniper->feet.x, SFX_SNIPER_PITCH_SPREAD);
        }
    }
    for (int i = 0; i < MAX_ICING_BLOBS; i++) {
        const IcingBlob *blob = &game->snipers.blobs[i];
        if (blob->events & BLOB_EVENT_SPLAT) {
            sfx_emit(sfx, game, SOUND_BLOB_SPLAT, blob->pos.x, SFX_SNIPER_PITCH_SPREAD);
        }
        if (blob->events & BLOB_EVENT_STUCK) {
            sfx_emit(sfx, game, SOUND_BLOB_STICK, blob->pos.x, SFX_SNIPER_PITCH_SPREAD);
        }
    }
}

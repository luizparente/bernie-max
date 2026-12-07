/*
 * sfx_debris.[ch] - Presents and canes breaking.
 */
#include "sound/sfx_debris.h"

#include "core/config.h"
#include "sound/sfx_emit.h"

/* The breaking sounds vary this much in pitch (+/-), so a run of them is not
 * the same sound over and over; the others stay as they were composed. */
#define SFX_BREAK_PITCH_SPREAD 0.06f

/* A shattered block's first piece is seen once, in the tick it appears. */
#define SFX_NEW_DEBRIS_AGE (1.5f * TICK_DT)

void sfx_observe_debris(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_DEBRIS; i++) {
        const Debris *piece = &game->debris.items[i];
        if (!piece->active || piece->age > SFX_NEW_DEBRIS_AGE ||
            piece->piece_col != 0 || piece->piece_row != 0) {
            continue;
        }
        if (piece->source == DEBRIS_FROM_CANE) {
            sfx_emit(sfx, game, SOUND_CANE_BREAK, piece->pos.x,
                 SFX_BREAK_PITCH_SPREAD);
        } else if (piece->tile == TILE_PRESENT) {
            sfx_emit(sfx, game, SOUND_PRESENT_BREAK, piece->pos.x,
                 SFX_BREAK_PITCH_SPREAD);
        }
    }
}

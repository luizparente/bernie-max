/*
 * game_halls_beams.[ch] - The fixed prism beams: the pulsing ones flash on and off, and shove him while they burn.
 */
#ifndef BERNIE_GAME_HALLS_BEAMS_H
#define BERNIE_GAME_HALLS_BEAMS_H

#include "world/game.h"

void game_update_halls_beams(Game *game);
void game_shove_player_from_halls_beams(Game *game);

/* What a beam is doing: dark, flashing its warning, or burning (a steady one always burns). */
typedef enum HallsBeamState {
    HALLS_BEAM_DARK,
    HALLS_BEAM_WARNING,
    HALLS_BEAM_LIT
} HallsBeamState;

HallsBeamState game_halls_beam_state(const HallsBeam *beam, float clock);

#endif /* BERNIE_GAME_HALLS_BEAMS_H */

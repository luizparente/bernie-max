/*
 * game_meeting.[ch] - Bernie meets Claire (the user, 2026-12-14): the first time he comes to the Elf Workshop his sister is there, and the two talk (dialog.h) before the
 * game goes on. Two kids, one message at a time: he is surprised and has been looking for her everywhere; she woke to noises downstairs, saw Santa Claus, was spying on him
 * when a witch came in and put him under a spell and took him away, and has been following their tracks ever since.
 *
 * While they talk the world stands still: game_update gives the buttons to the talk and does nothing else (the first thing it does, game.c). The talk begins
 * DIALOG_START_TIME after the level does, once he has landed. It is armed by carry_apply (a game that has not met her yet, in the Elf Workshop: `Game.meeting`
 * MEETING_PENDING) and not by the level itself, so a level that is only built to be tested never stops to talk. Once it is over (MEETING_NONE) she is his companion for good
 * (`carry_of`: she is in the carry only once they have met, so leaving the level in the middle of the talk does not save a meeting that was cut short).
 */
#ifndef BERNIE_GAME_MEETING_H
#define BERNIE_GAME_MEETING_H

#include <stdbool.h>

#include "core/input.h"
#include "world/dialog.h"
#include "world/game.h"

enum {
    DIALOG_BERNIE = 0,
    DIALOG_CLAIRE = 1
};

/* The talk's script (what the tests and the shots read). */
const DialogLine *game_meeting_script(int *count);

/* Is the talk open (the world stands still)? */
bool game_meeting_talking(const Game *game);

/*
 * One tick, first thing in game_update: opens the talk when its time has come, runs it while it is open. True while it is open (this tick belongs to it: the rest of the
 * game does not run).
 */
bool game_update_meeting(Game *game, const Input *input);

#endif /* BERNIE_GAME_MEETING_H */

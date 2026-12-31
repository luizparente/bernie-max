/*
 * game_barney_talk.[ch] - Bernie finds Barney (the user, 2026-12-31): two lines in the box Claire's meeting uses (game_meeting.h, which runs the talk once it is open and says, when it is
 * over, that they have met). It opens BARNEY_MEET_TIME after the cell has broken, once Bernie stands on something. Leaving in the middle of it is not finding him: he is in his cell next time.
 */
#ifndef BERNIE_GAME_BARNEY_TALK_H
#define BERNIE_GAME_BARNEY_TALK_H

#include <stdbool.h>

#include "world/dialog.h"
#include "world/game.h"

/* Who speaks, after the four of game_meeting.h and finale_script.h. */
enum {
    DIALOG_BARNEY = 4
};

const DialogLine *game_barney_script(int *count);

/* Opens the talk when its time has come; true when it has. */
bool game_open_barney_talk(Game *game);

#endif /* BERNIE_GAME_BARNEY_TALK_H */

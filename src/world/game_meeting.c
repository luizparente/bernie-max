/*
 * game_meeting.c - Bernie meets Claire (see game_meeting.h).
 */
#include "world/game_meeting.h"

#include <stddef.h>

#include "core/config.h"
#include "core/tuning.h"
#include "world/game_barney_talk.h"
#include "world/game_flight.h"
#include "world/game_slide.h"

static const DialogLine k_script[] = {
    { DIALOG_BERNIE, "BERNIE", "Claire?! Is that really you?!" },
    { DIALOG_BERNIE, "BERNIE", "I've been looking all over for you! I looked everywhere!" },
    { DIALOG_CLAIRE, "CLAIRE", "I'm sorry, Bernie! I woke up because of weird noises downstairs." },
    { DIALOG_CLAIRE, "CLAIRE", "So I went to check, and I saw Santa Claus!" },
    { DIALOG_CLAIRE, "CLAIRE", "I was just spying on him, and then all of a sudden a witch came in!" },
    { DIALOG_CLAIRE, "CLAIRE", "She put him under a spell and took him away!" },
    { DIALOG_CLAIRE, "CLAIRE", "I've been following their tracks ever since." },
    { DIALOG_BERNIE, "BERNIE", "Then let's go find Santa together!" }
};

const DialogLine *game_meeting_script(int *count)
{
    if (count != NULL) {
        *count = (int)(sizeof k_script / sizeof k_script[0]);
    }
    return k_script;
}

bool game_meeting_talking(const Game *game)
{
    return game->dialog.active;
}

bool game_update_meeting(Game *game, const Input *input)
{
    if (game->dialog.active) {
        dialog_update(&game->dialog, input);
        if (!game->dialog.active) {
            game->meeting = MEETING_NONE;             /* they have met: she is his for good */
            game->barney.met = game->barney.present;  /* ...and so is he, if it was him (game_barney_talk.h) */
        }
        return true;
    }
    game->dialog.events = 0u;
    if (game->meeting == MEETING_PENDING && game->claire.present && !game_flying(game) && !game_sliding(game) &&
        game->level_ticks >= (int)(DIALOG_START_TIME * (float)TICKS_PER_SECOND) && game->player.on_ground) {
        int count = 0;
        const DialogLine *script = game_meeting_script(&count);
        if (dialog_open(&game->dialog, script, count, dialog_columns(game->view_w))) {
            game->meeting = MEETING_TALKING;
        }
        return true;
    }
    return game_open_barney_talk(game);
}

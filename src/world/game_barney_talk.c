/*
 * game_barney_talk.[ch] - Bernie finds Barney (see game_barney_talk.h).
 */
#include "world/game_barney_talk.h"

#include "core/tuning.h"
#include "world/game_meeting.h"
#include "world/game_stage_clear.h"

static const DialogLine k_script[] = {
    { DIALOG_BERNIE, "BERNIE", "Barney! I can't believe I've found you! Come here, boy!" },
    { DIALOG_BARNEY, "BARNEY", "Woof, woof!" }
};

const DialogLine *game_barney_script(int *count)
{
    *count = (int)(sizeof k_script / sizeof k_script[0]);
    return k_script;
}

bool game_open_barney_talk(Game *game)
{
    const Barney *barney = &game->barney;
    if (!barney->present || barney->met || barney->free_time < BARNEY_MEET_TIME || !game->player.on_ground || game_player_down(game) || game_stage_cleared(game)) {
        return false;
    }
    int count = 0;
    const DialogLine *script = game_barney_script(&count);
    return dialog_open(&game->dialog, script, count, dialog_columns(game->view_w));
}

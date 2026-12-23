/*
 * finale_script.[ch] - The words of the ending, as the user approved them (2026-12-22, docs/stages/finale.md). One message at a time, in the box of world/dialog.h.
 */
#ifndef BERNIE_FINALE_SCRIPT_H
#define BERNIE_FINALE_SCRIPT_H

#include <stdbool.h>

#include "world/dialog.h"

/* Who speaks (after DIALOG_BERNIE and DIALOG_CLAIRE, game_meeting.h). */
enum {
    DIALOG_SANTA = 2,
    DIALOG_WITCH = 3
};

typedef enum FinaleTalk {
    TALK_STORY,         /* the chamber: Bernie, then Santa */
    TALK_THREAT,        /* her arrival */
    TALK_WARNING,       /* the Naughty List */
    TALK_THANKS,        /* Santa, freed */
    TALK_RETURN,        /* she is back, among the graves */
    TALK_CONCEDE,       /* she gives up */
    TALK_PRAISE,        /* Santa and his sleigh */
    TALK_GIFTS,         /* on the ride */
    TALK_COUNT
} FinaleTalk;

const DialogLine *finale_script(FinaleTalk talk, int *count);

#endif /* BERNIE_FINALE_SCRIPT_H */

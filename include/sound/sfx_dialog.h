/*
 * sfx_dialog.[ch] - The sounds of a talk (world/dialog.h): a soft blip for each letter that comes up, higher when Claire speaks than when Bernie does, and a pip
 *   when the next message begins.
 */
#ifndef BERNIE_SFX_DIALOG_H
#define BERNIE_SFX_DIALOG_H

#include "sound/sfx.h"

void sfx_observe_dialog(Sfx *sfx, const Game *game);

#endif /* BERNIE_SFX_DIALOG_H */

/*
 * draw_dialog.[ch] - A talk (world/dialog.h) as the old RPGs show it: white capitals in a black box at the top of the screen, the letters that have come up so far, and a
 *   small arrow for more text above or below (the directionals scroll it) or, blinking, for the next message (any other button).
 */
#ifndef BERNIE_DRAW_DIALOG_H
#define BERNIE_DRAW_DIALOG_H

#include <SDL.h>

#include "world/dialog.h"

void draw_dialog(SDL_Renderer *renderer, const Dialog *dialog, int view_w, float time);

#endif /* BERNIE_DRAW_DIALOG_H */

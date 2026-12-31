/*
 * wardrobe.h - The wardrobe of the options menu: every garment Bernie can wear (player/outfit.h), each in a square
 * (squares.h), under the heading of its piece (HAT, SCARF, SHIRT, PANTS, SHOES, COSTUME).
 *
 *     HAT
 *     [ ] [ ] [ ] [ ] [ ]
 *     [ ] [ ] [ ] [ ] [ ]
 *     SCARF
 *     [ ] ...
 *
 * Choosing puts the garment on at once, and the wardrobe stays open to try another. The costumes are shown from the beginning,
 * but are grey and cannot be chosen until the game is beaten. No SDL.
 */
#ifndef BERNIE_WARDROBE_H
#define BERNIE_WARDROBE_H

#include "core/input.h"
#include "player/outfit.h"
#include "ui/squares.h"

/* Its squares: a section for each OutfitPiece. */
extern const SquareGrid k_wardrobe_grid;

/* Opens it at the top, with the cursor on the hat he wears (or on no hat). */
void wardrobe_open(SquareCursor *cursor, const Outfit *outfit);

/* One tick: moves the cursor, puts on what is chosen (in `outfit`), if it is his to wear yet (`beaten`: the game is), and scrolls. Returns MENU_EVENT_* bits (ui/menu.h). */
unsigned wardrobe_update(SquareCursor *cursor, Outfit *outfit, bool beaten, const Input *input);

#endif /* BERNIE_WARDROBE_H */

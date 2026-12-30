/*
 * items_page.h - The items of the options menu: every item there is to find (items/stage_item.h), each in a square
 * (squares.h), in the order the stages give them, after a first square for his bare hands.
 *
 * All are shown from the beginning; one he has not found yet is grey and cannot be chosen. Choosing another puts it in
 * his hand at once (`bag->held`; main.c, which owns the game and the save file, watches it) and the page stays open. No SDL.
 */
#ifndef BERNIE_ITEMS_PAGE_H
#define BERNIE_ITEMS_PAGE_H

#include "core/input.h"
#include "items/stage_item.h"
#include "ui/squares.h"

/* Its squares: one section, a square's index being its StageItem. */
extern const SquareGrid k_items_grid;

/* Opens it with the cursor on what is in his hand. */
void items_page_open(SquareCursor *cursor, const ItemBag *bag);

/* One tick: moves the cursor, and puts what is chosen in his hand, if he has found it. Returns MENU_EVENT_* bits (ui/menu.h). */
unsigned items_page_update(SquareCursor *cursor, ItemBag *bag, const Input *input);

#endif /* BERNIE_ITEMS_PAGE_H */

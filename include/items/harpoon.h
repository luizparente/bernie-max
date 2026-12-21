/*
 * harpoon.[ch] - The Narwhal Harpoon's flight (Arctic Falls' item, the Fire Lantern's slot).
 *
 * It is a kind of the one Fireball (FIREBALL_HARPOON tapped, FIREBALL_HARPOON_LONG after HARPOON_CHARGE_TIME held), so every striker, Claire's blows,
 * the frozen/fling machinery and the one-at-a-time rule already know it. A tap flies a flat arc that droops a little; the charged throw is long, fast
 * and flat. Each pierces every creature on its line and breaks the presents it crosses. What it does at a wall:
 *   - any solid tile it meets, if the cell in front of that tile is empty: it bites in (FIREBALL_STUCK) and the game turns it into a step (harpoon_steps.h);
 *   - a cracked wall (TILE_FROST_WALL): the wall is gone (FIREBALL_EVENT_PIERCED); a tap stops in the gap, the CHARGED harpoon flies on through it;
 *   - anything else (nowhere for a step): a thud (FIREBALL_FLARE) and it is gone;
 *   - its range spent: it falls (it bites nothing now), and is gone where it lands or when it leaves the screen.
 * There is no tether and no recall: he throws it and it goes (the user, 2026-12-20). No SDL.
 */
#ifndef BERNIE_HARPOON_H
#define BERNIE_HARPOON_H

#include "items/fireball.h"

/* One tick of a harpoon in flight (the fireball is FLYING and of a harpoon kind). */
void harpoon_fly(Fireball *fireball, TileMap *map, DebrisPool *debris, float screen_left, float screen_right);

/* The cell its step stands in: the empty cell in front of the tile it is stuck in (the harpoon's tip is in that tile). */
void harpoon_step_cell(const Fireball *fireball, int *col, int *row);

#endif /* BERNIE_HARPOON_H */

/*
 * draw_fort_gate.[ch] - The way into the Snow Fort, past the finish pole of Reindeer Stables (the user, 2026-12-20: "a little peek of the fort at the very end of the last stage for a nicer
 * transition"). The fort's gatehouse stands at the end of the stables' paddock: two ashlar towers with glowing arrow slits and a red standard each on a pole planted in the roof, a curtain wall
 * between them with a snow-capped crenellated top, and the gate itself, a round-headed opening lit from inside with the portcullis half raised, icicles under the arch. It is painted in the fort's
 * own colours (the same ashlar ramp, ink and twilight rose as render/sprite_fort_tiles.c), lit from the upper right, with drifts at its foot. Scenery only: the pole is still the end of the
 * stables and the fort starts as every next stage does. Drawn behind Bernie with the other scenery, and only in the stables. Nothing hangs: the flags fly from poles standing on the towers.
 */
#ifndef BERNIE_DRAW_FORT_GATE_H
#define BERNIE_DRAW_FORT_GATE_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* The box it is painted in: it begins FORT_GATE_COLS_AFTER_POLE tiles past the pole, is FORT_GATE_WIDTH px wide and FORT_GATE_HEIGHT tall, its last row on the floor (a border test checks
 * nothing is painted past it). */
#define FORT_GATE_COLS_AFTER_POLE 1
#define FORT_GATE_WIDTH           80
#define FORT_GATE_HEIGHT          124

void draw_fort_gate(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_FORT_GATE_H */

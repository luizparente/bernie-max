/*
 * draw_worms.[ch] - The cave's evil worms: the walkers of the cave, drawn as caterpillars.
 */
#ifndef BERNIE_DRAW_WORMS_H
#define BERNIE_DRAW_WORMS_H

#include <stdbool.h>

#include "presentation/fx.h"
#include "npc/worm_colour.h"
#include "render/sprites.h"

/*
 * ---- The evil worm ------------------------------------------------------------------------
 * A fat segmented caterpillar outlined in near-black (green by default, see WormColour): round segments with a pale
 * ring across every other one, a tuft of bristles on the back of the others and a dark spot on their sides, on little
 * legs (a pair under each segment, lifted off the floor by the hump as it passes). The head rears on a curved neck and
 * has two feelers ending in pale bulbs, a scowling red eye with a glint in it and a pair of pale mandibles.
 * It crawls like an inchworm: a hump runs along its body from tail to head as it advances (driven by the distance it has
 * walked, so it never slides), and the head sways. A struck one tumbles stiff and straight; a dazed one lies limp with
 * its eyes crossed out and the stars circling.
 * Painted whole-pixel from the segments' positions each frame, at the walker's own size step, so nothing is scaled.
 * The hit box is the penguin's (what is struck is where it is drawn).
 */
/* One round segment of a worm's body, radius `r`, middle at (x, y); `tone` 1 gets the pale ring across its belly. */
void draw_worm_segment(SDL_Renderer *renderer, int x, int y, int r, int tone, WormColour colour);

/* The head's face on the segment at (x, y) looking `ahead` (-1 or +1): the feelers, the scowling eye and the mandibles, open by `jaw` px. */
void draw_worm_face(SDL_Renderer *renderer, int x, int y, int r, int ahead, int jaw, bool dazed, WormColour colour);

void draw_worms(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const Fx *fx, int origin_x,
                int view_w);

#endif /* BERNIE_DRAW_WORMS_H */

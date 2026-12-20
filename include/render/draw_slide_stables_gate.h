/*
 * draw_slide_stables_gate.[ch] - The way into Reindeer Stables, seen from the end of Glacier Slide: past the finish pole stands the stables' timber gate in the snow (two great barn doors ajar on amber lantern light,
 * a hay-gold loft hatch in the gable, a hanging lantern, a few bales and a sleigh runner's glint), the place Santa's trail leads to. Scenery only: the next stage is built by `stage_next` as after every stage. Painted
 * with the slide's own plain helpers, lit from the upper right. It stands STABLES_GATE_DX px past the pole; the box it fills is STABLES_GATE_W x STABLES_GATE_H (border-tested).
 */
#ifndef BERNIE_DRAW_SLIDE_STABLES_GATE_H
#define BERNIE_DRAW_SLIDE_STABLES_GATE_H

#include <SDL.h>

#include "render/slide_view.h"
#include "world/slide_course.h"

#define STABLES_GATE_DX 70      /* the gate's middle is this far past the finish pole */
#define STABLES_GATE_W  80      /* the picture box: this wide, centred on its middle... */
#define STABLES_GATE_H  64      /* ...and this tall above the ground (the bales at its right stay inside) */

/* The gate with its middle at screen x `sx` and its feet at screen y `by`. */
void draw_stables_gate_at(SDL_Renderer *renderer, int sx, int by, float time);

/* The gate past the course's finish pole, if it is in view. */
void draw_slide_stables_gate(SDL_Renderer *renderer, const SlideCourse *course, const SlideView *view, float time);

#endif /* BERNIE_DRAW_SLIDE_STABLES_GATE_H */

/*
 * backdrop_stables_parts.[ch] - The things that stand in Reindeer Stables' backdrop, each painted into a strip of the surface that wraps (backdrop_put_wrapped): a moonlit fir, a barn lantern with its glow, a Dutch windmill with
 * lattice sails, a grain silo, the foundation every building stands on (stone that goes down and fades into the dark under the floor line, so no building ever hangs over a pit), a snowy paddock fence and a lamp post. They
 * are lit from the upper right like everything else and use the night palette of the stable (barn browns, hay, lantern amber, snow).
 */
#ifndef BERNIE_BACKDROP_STABLES_PARTS_H
#define BERNIE_BACKDROP_STABLES_PARTS_H

#include <SDL.h>

/* A fir with its feet at (x, base), `tall` px high, in tone 0 (near, brightest) .. 2 (far, darkest). */
void stables_paint_fir(SDL_Surface *s, int x, int base, int tall, int tone);

/* A barn lantern (11 px wide, 19 high) with its top at (cx, top). Its painter's caller sheds its light after (soft_glow_lit). */
void stables_paint_lantern(SDL_Surface *s, int cx, int top);

/* A windmill whose tower stands on `ground` with its middle at x, `tall` px high; its four lattice sails turned `turn` radians. */
void stables_paint_windmill(SDL_Surface *s, int x, int ground, int tall, float turn);

/* A silo `w` px wide, `tall` high, left edge x, standing on `ground`. */
void stables_paint_silo(SDL_Surface *s, int x, int w, int ground, int tall);

/* The stone foundation under a building: from `ground` down to the bottom of the strip, x .. x + w, fading to the dark of the pit. */
void stables_paint_foundation(SDL_Surface *s, int x, int w, int ground);

/* A paddock fence along x0 .. x1: posts every 16 px, two rails, snow on top; its feet at `ground`. */
void stables_paint_fence(SDL_Surface *s, int x0, int x1, int ground);

/* A lamp post: an iron post with a scrolled arm and a hanging lantern, `tall` px high, its feet at `ground` and its middle at x. */
void stables_paint_lamp_post(SDL_Surface *s, int x, int ground, int tall);

#endif /* BERNIE_BACKDROP_STABLES_PARTS_H */

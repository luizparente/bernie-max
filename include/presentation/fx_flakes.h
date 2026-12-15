/*
 * fx_flakes.[ch] - The falling snow: three depths, drifting with a lazy sway.
 */
#ifndef BERNIE_FX_FLAKES_H
#define BERNIE_FX_FLAKES_H

#include "presentation/fx.h"

#define FLAKES_PER_256_PX   96      /* density, per 256 px of screen width */
#define FLAKE_STORM_GAIN     6      /* a snowstorm has this many times the flakes of calm weather... */
#define FLAKE_STORM_WIND     7.0f   /* ...blown this many times harder (sideways)... */
#define FLAKE_STORM_FALL     1.5f   /* ...and falling this much faster */
#define FLAKE_BLIZZARD_EXTRA 8      /* Blizzard Pass's blizzard: on top of the storm, this many more times the calm snow (the user, 2026-12-14: "much more snow") */
#define FLAKE_STORM_RATE     0.6f   /* the storm builds and dies at this much of its whole a second */

/* Far flakes are the most numerous, near ones the fewest. */
int fx_flake_layer_for(int index);

void update_flakes(Fx *fx);

/* The weather asked for: `storm` 1 is a snowstorm, 0 calm. It builds up (or dies down) over 1 / FLAKE_STORM_RATE seconds. */
void fx_set_storm(Fx *fx, bool storm);

#define FLAKE_HEADWIND_PX_S  60.0f  /* the snow of the pass flies to the left at this pace (in the farthest layer; nearer ones faster, see update_flakes)... */
#define FLAKE_GUST_PX_S      90.0f  /* ...and this much more at the peak of a gust */
#define FLAKE_HEADWIND_RATE   2.0f  /* the wind turns the snow round in 1 / this seconds */

/* The wind of Blizzard Pass: `blowing` turns the snow to fly leftward into his face, `gust` (0 .. 1) is how hard it blows now. Call every tick after fx_set_storm. */
void fx_set_headwind(Fx *fx, bool blowing, float gust);

_Static_assert(FX_MAX_FLAKES >= FX_MAX_CALM_FLAKES * (FLAKE_STORM_GAIN + FLAKE_BLIZZARD_EXTRA), "the storm needs room for its flakes");

#endif /* BERNIE_FX_FLAKES_H */

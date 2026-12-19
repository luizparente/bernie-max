/*
 * sfx_slide.[ch] - What is heard on Glacier Slide: the runners' hiss and the avalanche's roar as loops (Sfx.engine and Sfx.wind, the sky's slots), and
 *   a sound for every SlideEvent of the tick: the hop, the kicker's launch, the four landings, the stone, the boulder, the ice breaking, the snowman
 *   bursting (and set off from afar by a ball), the throw and its splat, a gift box, a new surface, a ramp's banner, the rumble beginning, the crash
 *   and the finish. (Coins are heard through his money rising, like everywhere else.)
 *
 * The runners are louder and higher the faster he goes and nearly silent in the air; the roar follows how much of the screen the avalanche's haze
 * fills, and goes with the clear. Outside the slide both loops are the sky's again and silent.
 */
#ifndef BERNIE_SFX_SLIDE_H
#define BERNIE_SFX_SLIDE_H

#include "sound/sfx.h"

#define SFX_SLIDE_RUNNER_GAIN 0.55f         /* at his fastest on the ground */
#define SFX_SLIDE_RUNNER_AIR 0.10f          /* the share left in the air */
#define SFX_SLIDE_RUNNER_PITCH 0.7f         /* at a standstill... */
#define SFX_SLIDE_RUNNER_PITCH_RANGE 0.55f  /* ...and this much higher at 25 m/s */
#define SFX_SLIDE_TOP_SPEED 25.0f           /* m/s: what the pitch and the loudness are measured against */
#define SFX_SLIDE_RUMBLE_GAIN 0.85f         /* with the haze all over the screen */
#define SFX_SLIDE_CLEAR_FADE_TICKS 120      /* the roar thins out over this many ticks once the stage is cleared */
#define SFX_SLIDE_SPREAD 0.06f

void sfx_observe_slide(Sfx *sfx, const Game *game);

#endif /* BERNIE_SFX_SLIDE_H */

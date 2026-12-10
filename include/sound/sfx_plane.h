/*
 * sfx_plane.[ch] - What is heard of the red biplane in Aurora Ridge: its engine and the wind as loops that follow how it flies, and the
 *   events of the flight: the engine catching, the nose coming up (a climb begins), the nose going down (a dive begins) and the backfire when
 *   the throttle is let go.
 *
 * The engine rises in pitch and loudness with the throttle and drops back when the throttle is pulled back; the wind grows with speed and with a dive. A
 * flight sound for a direction does not come again for SFX_PLANE_GAP_TICKS, so a pilot tapping the keys is not a machine gun. Outside the
 * sky both loops are silent.
 */
#ifndef BERNIE_SFX_PLANE_H
#define BERNIE_SFX_PLANE_H

#include "sound/sfx.h"

#define SFX_PLANE_GAP_TICKS 24          /* ticks before the same kind of flight sound may come again */
#define SFX_PLANE_ENGINE_IDLE_GAIN 0.40f
#define SFX_PLANE_ENGINE_THRUST_GAIN 0.35f
#define SFX_PLANE_ENGINE_IDLE_PITCH 0.80f      /* at rest... */
#define SFX_PLANE_ENGINE_THRUST_PITCH 0.45f    /* ...and this much higher at full throttle */
#define SFX_PLANE_WIND_GAIN 0.80f              /* at the plane's fastest */
#define SFX_PLANE_BACKFIRE_MIN_THROTTLE 0.5f   /* it only backfires when it was going this fast */

void sfx_observe_plane(Sfx *sfx, const Game *game);

#endif /* BERNIE_SFX_PLANE_H */

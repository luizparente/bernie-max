/*
 * fx_plane.[ch] - The red biplane's effects: the smoke it leaves behind and, above all, the wind in Bernie's scarf.
 *
 * Presentation only. The scarf (bernie_anim.h) is blown BACK by the propeller's wash and the air, always (the user, 2026-12-10: "Bernie's
 * scarf animated going backwards because of the wind"), harder the faster the plane flies forward and gusting; throttled back (LEFT) the air
 * eases but never turns it over his head. The plane's smoke is left where it was made, so on the screen it flows left at the speed of the scene: slowly with LEFT held, faster with no key, fastest at full throttle. A flutter (PLANE_SCARF_RIPPLE) ripples along it all the while; fx_update sets both before the scarf moves.
 */
#ifndef BERNIE_FX_PLANE_H
#define BERNIE_FX_PLANE_H

#include "presentation/fx.h"

/* The push on his scarf this tick, px/tick^2 (negative blows it back); set into `fx->bernie.wind` before the scarf moves. */
float fx_plane_wind(const Fx *fx, const Game *game);

/* The plane's smoke: a faint white puff every few ticks from the tip of its tail, left behind and thinning out. From the plane Bernie flies, and from the one
 * parked at the end of Glimmer Lake (while it is near the screen), where its engine runs as if it were ready to take off. */
void fx_observe_plane(Fx *fx, const Game *game);

#endif /* BERNIE_FX_PLANE_H */

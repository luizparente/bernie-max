/*
 * sunbeam.[ch] - The Sunlight Hand Mirror's beam (the Snow Queen's Halls' item, the Fire Lantern's slot).
 *
 * It is a kind of the one Fireball (FIREBALL_SUNBEAM tapped, FIREBALL_SUNBEAM_WIDE after MIRROR_CHARGE_TIME held), so every striker, Claire's blows, the frozen/fling machinery and the one-at-a-time rule
 * already know it. A bright straight shaft runs out from the glass at SUN_BEAM_SPEED, level (or at 45 degrees: Up held, or Down held in the air), through every creature on its line, opening any present
 * it crosses. It glances off walls, floors and the floating crystals up to SUN_BEAM_BOUNCES times. A tap reaches SUN_BEAM_RANGE_PX and loses SUN_BEAM_BOUNCE_LOSS_PX at each glance; the charged beam is
 * wider, reaches SUN_BEAM_WIDE_RANGE_PX and loses nothing. When its reach is out the whole path stays lit for SUN_BEAM_LINGER_TIME, harmless. No SDL.
 */
#ifndef BERNIE_SUNBEAM_H
#define BERNIE_SUNBEAM_H

#include "items/fireball.h"

/* True for the two kinds of beam. */
bool sunbeam_is(FireballKind kind);

/* Aims the beam just cast (its trail is started here): `up` -1 up, +1 down, 0 level. */
void sunbeam_aim(Fireball *fireball, int up);

/* One tick of a beam that is FLYING. `crystals` are the solid floating platforms it may glance off besides the tiles. */
void sunbeam_fly(Fireball *fireball, TileMap *map, DebrisPool *debris, const Rect *crystals, int crystal_count, float screen_left, float screen_right);

#endif /* BERNIE_SUNBEAM_H */

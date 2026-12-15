/*
 * skeleton_fall.[ch] - The clock of a struck skeleton, the same for the Bone Wanderer, Swordsman and Archer (the user, 2026-12-14: "skeletons dont ever go off screen. a hit makes them
 * break down in pieces in place... they come back after 3 seconds"). The blow starts it: the skeleton BREAKS into its bones where it stands (render/skeleton_break.h paints that, from the
 * same clock), the pieces lie there, and from SKELETON_REVIVE_TIME - SKELETON_REASSEMBLE_TIME they fly back together; at SKELETON_REVIVE_TIME it is up again. The whole time it is
 * harmless and cannot be struck. No SDL.
 */
#ifndef BERNIE_SKELETON_FALL_H
#define BERNIE_SKELETON_FALL_H

#include <stdbool.h>

/* Is this the tick it begins to put itself together (`timer` is now, one tick after the one before)? */
bool skeleton_fall_assembling_begins(float timer);

/* Is it up again? */
bool skeleton_fall_done(float timer);

#endif /* BERNIE_SKELETON_FALL_H */

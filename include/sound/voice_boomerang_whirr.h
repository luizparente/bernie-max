/*
 * voice_boomerang_whirr.[ch] - SOUND_BOOMERANG_WHIRR: the loop of the spin in
 *   the air, a steady chopping hum.
 */
#ifndef BERNIE_VOICE_BOOMERANG_WHIRR_H
#define BERNIE_VOICE_BOOMERANG_WHIRR_H

#include "sound/chip.h"

/*
 * The boomerang in the air, a loop 0.8 s long: its spin, two blades going by
 * 7.5 times a second. A hum of three frequencies (multiples of 1.25 Hz, so each
 * makes a whole number of cycles in the loop) swells with every pass, a rush of
 * band-passed air with it, and a thin gold shimmer rings on top.
 */
float voice_boomerang_whirr(Chip *chip, float t);

#endif /* BERNIE_VOICE_BOOMERANG_WHIRR_H */

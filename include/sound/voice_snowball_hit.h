/*
 * voice_snowball_hit.[ch] - SOUND_SNOWBALL_HIT: a mild soft "fump" as a ball
 *   bursts on anything.
 */
#ifndef BERNIE_VOICE_SNOWBALL_HIT_H
#define BERNIE_VOICE_SNOWBALL_HIT_H

#include "sound/chip.h"

/*
 * Snowball impact, kept mild: a soft, dull puff of low-passed noise, a small
 * low thump under it, and a few fine flakes of noise, over in about a tenth of
 * a second.
 */
float voice_snowball_hit(Chip *chip, float t);

#endif /* BERNIE_VOICE_SNOWBALL_HIT_H */

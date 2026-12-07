/*
 * voice_present_break.[ch] - SOUND_PRESENT_BREAK: paper crunch, a pop, then a
 *   sparkling arpeggio.
 */
#ifndef BERNIE_VOICE_PRESENT_BREAK_H
#define BERNIE_VOICE_PRESENT_BREAK_H

#include "sound/chip.h"

/*
 * Present break: the wrapping crunches (noise, gated into crackles), a round
 * pop under it, and a sparkling run of five rising notes as the gift spills.
 */
float voice_present_break(Chip *chip, float t);

#endif /* BERNIE_VOICE_PRESENT_BREAK_H */

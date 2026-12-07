/*
 * voice_penguin_hit.[ch] - SOUND_PENGUIN_HIT: the first blow, which it
 *   survives: a "bonk" and a squawk.
 */
#ifndef BERNIE_VOICE_PENGUIN_HIT_H
#define BERNIE_VOICE_PENGUIN_HIT_H

#include "sound/chip.h"

/*
 * Penguin hit (the first blow: it tumbles but comes back): a hollow "bonk" with
 * a click on top and a short, indignant squawk, the penguin's "wak!".
 */
float voice_penguin_hit(Chip *chip, float t);

#endif /* BERNIE_VOICE_PENGUIN_HIT_H */

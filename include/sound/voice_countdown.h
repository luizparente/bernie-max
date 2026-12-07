/*
 * voice_countdown.[ch] - SOUND_COUNTDOWN: a short, clean arcade bleep, one for
 *   each number counted down.
 */
#ifndef BERNIE_VOICE_COUNTDOWN_H
#define BERNIE_VOICE_COUNTDOWN_H

#include "sound/chip.h"

/*
 * Countdown: a short clean arcade "bleep": a square wave at C6 with a quiet
 * square an octave below for body, a hard attack, held a moment and cut off
 * quickly, so that five in a row stay distinct.
 */
float voice_countdown(Chip *chip, float t);

#endif /* BERNIE_VOICE_COUNTDOWN_H */

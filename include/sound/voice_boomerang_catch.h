/*
 * voice_boomerang_catch.[ch] - SOUND_BOOMERANG_CATCH: a leathery slap and a
 *   rising two-note chime.
 */
#ifndef BERNIE_VOICE_BOOMERANG_CATCH_H
#define BERNIE_VOICE_BOOMERANG_CATCH_H

#include "sound/chip.h"

/*
 * The boomerang landing in his hand: a leathery slap (a burst of noise through
 * a low band and a dull thump), then a quick bright two-note chime, a fifth
 * apart, each with the bell's inharmonic overtone, and a tiny high glitter.
 */
float voice_boomerang_catch(Chip *chip, float t);

#endif /* BERNIE_VOICE_BOOMERANG_CATCH_H */

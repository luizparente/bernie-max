/*
 * voice_coin.[ch] - SOUND_COIN: a bright rising two-note "bling", after
 *   Sonic's rings.
 */
#ifndef BERNIE_VOICE_COIN_H
#define BERNIE_VOICE_COIN_H

#include "sound/chip.h"

/*
 * Coin: the "bling" of a ring in Sonic the Hedgehog: a bright note, then a
 * fifth higher that rings on. Each note is a pure tone with a little edge to
 * it (a thin pulse and the octave), and the long one has a detuned twin that
 * beats against it, a shimmer, and a tinkle two octaves up that dies fast.
 */
float voice_coin(Chip *chip, float t);

#endif /* BERNIE_VOICE_COIN_H */

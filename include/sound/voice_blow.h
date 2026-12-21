/*
 * voice_blow.[ch] - SOUND_BLOW: the sound of Bernie's blow LANDING on any creature (the user, 2026-12-20: "you're missing sound effects for when Bernie hits enemies"). One short, solid "whack" under every
 * creature's own cry: a crack of dulled noise, a wooden "tok" that drops, and a low thump for the weight. Mild (it is heard on every hit) and nothing like SOUND_PUNCH, which is the swing through the air.
 */
#ifndef BERNIE_VOICE_BLOW_H
#define BERNIE_VOICE_BLOW_H

#include "sound/chip.h"

float voice_blow(Chip *chip, float t);

#endif /* BERNIE_VOICE_BLOW_H */

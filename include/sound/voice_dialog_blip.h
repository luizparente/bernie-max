/*
 * voice_dialog_blip.[ch] - SOUND_DIALOG_BLIP: a letter comes up in a talk: a tiny soft square 'bip', about 30 ms, quiet and round-edged, made to be heard dozens of times and never tire (the speaker's pitch is the observer's).
 */
#ifndef BERNIE_VOICE_DIALOG_BLIP_H
#define BERNIE_VOICE_DIALOG_BLIP_H

#include "sound/chip.h"

float voice_dialog_blip(Chip *chip, float t);

#endif /* BERNIE_VOICE_DIALOG_BLIP_H */

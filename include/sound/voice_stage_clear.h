/*
 * voice_stage_clear.[ch] - SOUND_STAGE_CLEAR: the fanfare when a stage is won.
 */
#ifndef BERNIE_VOICE_STAGE_CLEAR_H
#define BERNIE_VOICE_STAGE_CLEAR_H

#include "sound/chip.h"

/*
 * Stage clear: a quick rising run up the C major chord, a turn back and a
 * high C held over its chord with a slight shake, in the same hollow square
 * wave with an octave over it as the pick-up chime (the "item get" grown up
 * into the end of a level, after the arcade tunes of the 80's).
 */
float voice_stage_clear(Chip *chip, float t);

#endif /* BERNIE_VOICE_STAGE_CLEAR_H */

/*
 * barney_anim.[ch] - Which of Barney's pictures shows (npc/barney_frame.h). It only reads him: his legs go by the ground he has covered, so his paws never slide; in the air he stretches
 * going up and reaches down coming down; standing, his tail wags, and after BARNEY_SIT_TIME he sits. When he has the word in a talk, he barks.
 */
#ifndef BERNIE_BARNEY_ANIM_H
#define BERNIE_BARNEY_ANIM_H

#include "npc/barney_frame.h"
#include "world/game.h"

/* `time`: a clock in seconds that runs while the world stands still too. */
BarneyFrame barney_frame_of(const Game *game, float time);

#endif /* BERNIE_BARNEY_ANIM_H */

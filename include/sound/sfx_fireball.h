/*
 * sfx_fireball.[ch] - The Fire Lantern's fireball: leaving his fist, and meeting something.
 */
#ifndef BERNIE_SFX_FIREBALL_H
#define BERNIE_SFX_FIREBALL_H

#include "sound/sfx.h"

/* The fireball's one-tick events (items/fireball.h) are the cues: a cast is heard at him, a flare or a knocked-out enemy where it is. */
void sfx_observe_fireball(Sfx *sfx, const Game *game);

#endif /* BERNIE_SFX_FIREBALL_H */

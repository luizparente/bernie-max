/*
 * level_cemetery.[ch] - The Cold Cemetery: the generator's open graves, steps and stones, among headstones, mausoleums, dead trees and iron railings; crows perched on the trees and the tombs, ghosts
 * about them, heaps of bones; and at the end the open ground where the Witch is met for the last time. (The Grave Crawlers are not placed here: they come up as he walks, world/game_graveyard.h.)
 */
#ifndef BERNIE_LEVEL_CEMETERY_H
#define BERNIE_LEVEL_CEMETERY_H

#include <stdint.h>

#include "world/levelgen.h"

void carve_cemetery(Level *level, const LevelParams *p, uint32_t seed);

#endif /* BERNIE_LEVEL_CEMETERY_H */

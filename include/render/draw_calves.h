/*
 * draw_calves.[ch] - Reindeer Stables' five trapped reindeer calves, each locked in a stall: a small, long-legged calf (a tan, chestnut or cream-dappled coat, a white chest and belly, big dark eyes, nub antlers, a dark nose,
 * a tuft of a tail) behind a timber stall gate of planks and bars with a brass padlock; once a blow cracks the gate the planks shake and fly loose, and then the gate lies in splinters at its foot while the calf hops for joy.
 * Painted per pixel from parts (render/part_shapes.h), lit from the upper right. It reads the villager's `VillagerPose` (the same machinery as the workshop's elves and the wreck's deckhands).
 */
#ifndef BERNIE_DRAW_CALVES_H
#define BERNIE_DRAW_CALVES_H

#include <SDL.h>

#include "npc/villager.h"
#include "render/sprites.h"
#include "world/game.h"

#define CALF_REACH_X  30   /* the picture box: this far either side of the stall's middle (the stall is 50 wide)... */
#define CALF_REACH_UP 46   /* ...and this far up from the feet (the stall is 42 tall, a hop is VILLAGER_HOP_PX more, antlers and all) */

/* One calf with its feet at screen pixel (sx, sy); border-tested within CALF_REACH_X / CALF_REACH_UP. */
void draw_calf_at(SDL_Renderer *renderer, const Villager *calf, int sx, int sy, float time);

void draw_calves(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_CALVES_H */

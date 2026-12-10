/*
 * draw_gulls.[ch] - Glimmer Lake's evil seagulls.
 *
 * White gulls with a grey back, black wingtips, a yellow beak with a red spot and an angry red eye under a dark brow. Painted pixel by
 * pixel each frame from gull_pose (the wing's angle, the lean, the open beak, the head's jab), the way the bats are, so every stage of a
 * wing beat is clean: wings up, level, down, swept back for the stoop. A frozen one is encased in crystal (draw_frozen.h).
 */
#ifndef BERNIE_DRAW_GULLS_H
#define BERNIE_DRAW_GULLS_H

#include "render/sprites.h"
#include "world/game.h"

void draw_gulls(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_GULLS_H */

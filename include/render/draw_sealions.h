/*
 * draw_sealions.[ch] - Glimmer Lake's evil sealions.
 *
 * Big, heavy, brown and scarred: a long sleek torso, a thick neck with a mane and a bony crest, a blunt whiskered muzzle with fangs, small ears,
 * a red angry eye under a heavy brow, strong front flippers it walks on and a fan of hind flippers dragging behind. Painted pixel by pixel each
 * frame from sealion_pose (how far it has heaved up, the head thrown back, the jaw, the flippers' step, the breathing flank, the shake of
 * a stunned head, the tilt in the air), so every stage of waking, roaring, galumphing and breaching is clean. Under the ice
 * (WARNING) it is not a sealion yet but a swelling in the ice with a dark shape sliding under it. A frozen one is encased in crystal.
 */
#ifndef BERNIE_DRAW_SEALIONS_H
#define BERNIE_DRAW_SEALIONS_H

#include "render/sprites.h"
#include "world/game.h"

void draw_sealions(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_SEALIONS_H */

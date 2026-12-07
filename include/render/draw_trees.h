/*
 * draw_trees.[ch] - Pine trees, behind or in front of Bernie, and the snow
 *   that covers a front tree's foot.
 */
#ifndef BERNIE_DRAW_TREES_H
#define BERNIE_DRAW_TREES_H

#include "render/sprites.h"
#include "world/tree.h"

/*
 * Pines: those whose `in_front` is `front`, culled to the screen. A tree's
 * sprite has the trunk on its middle column and the snow line TREE_PAD_BELOW
 * rows above its bottom; the ones behind Bernie are drawn before the ground,
 * which covers the foot of the trunk, the ones in front after him.
 */
void draw_trees(SDL_Renderer *renderer, const SpriteSheet *sheet,
                const TileMap *map, const TreeField *trees, int origin_x,
                int view_w, bool front);

#endif /* BERNIE_DRAW_TREES_H */

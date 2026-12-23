/*
 * draw_trees.[ch] - Pine trees, behind or in front of Bernie, and the snow
 *   that covers a front tree's foot.
 */
#ifndef BERNIE_DRAW_TREES_H
#define BERNIE_DRAW_TREES_H

#include "render/sprites.h"
#include "world/levelgen.h"
#include "world/tree.h"

/*
 * Pines: those whose `in_front` is `front`, culled to the screen. A tree's
 * sprite has the trunk on its middle column and the snow line TREE_PAD_BELOW
 * rows above its bottom; the ones behind Bernie are drawn before the ground,
 * which covers the foot of the trunk, the ones in front after him.
 */
void draw_trees(SDL_Renderer *renderer, const SpriteSheet *sheet,
                const TileMap *map, const TreeField *trees, int origin_x,
                int view_w, bool front, LevelTheme theme);

/*
 * Plants a foot in the snow, the way a front pine's trunk is: the ground's own
 * top rows of `row` are drawn again over world pixels centre_x - half ..
 * centre_x + half, with the dithered fade past each end, so whatever stands
 * behind (his shadow, his feet, a pickup) is covered as the snow would cover it
 * and the foot sinks into the ground with no seam. Draw it AFTER the thing.
 * The lamp posts use it too. `theme` is the stage's, for its own ground.
 */
void draw_plant_in_snow(SDL_Renderer *renderer, const SpriteSheet *sheet,
                        const TileMap *map, LevelTheme theme, int row, int centre_x, int half,
                        int origin_x);

#endif /* BERNIE_DRAW_TREES_H */

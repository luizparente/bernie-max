/*
 * draw_trees.[ch] - Pine trees, behind or in front of Bernie, and the snow
 *   that covers a front tree's foot.
 */
#include "render/draw_trees.h"

#include "core/config.h"
#include "render/draw_tiles.h"
#include "render/draw_util.h"
#include "render/paint.h"

/*
 * The snow at the foot of a tree in front is the ground's own: its top rows
 * are drawn again over the tree's footprint, tile by tile, so the trunk sinks
 * into the snow with no seam, and the shadow of whoever stands behind the tree
 * (drawn on that snow) is covered as it would be by the tree's own shade.
 */
#define TREE_SNOW_ROWS 4        /* a shadow is three rows tall */

#define TREE_SNOW_INSET 2       /* the footprint is the boughs, less their tips */

#define TREE_SNOW_FADE 7        /* pixels over which the cover thins out at each end */

/* One world column of the ground's top rows again, keeping only the pixels the dither lets through (`keep`, 0..1, falling away from the tree). */
static void redraw_snow_pixel_column(SDL_Renderer *renderer, const SpriteSheet *sheet, const TileMap *map, LevelTheme theme, int row, int x, float keep, int origin_x)
{
    for (int dy = 0; dy < TREE_SNOW_ROWS; dy++) {
        if (bayer4(x, row * TILE_SIZE + dy) < (int)(keep * 16.0f)) {
            draw_ground_rows(renderer, sheet, map, theme, row, x, x + 1, dy, 1, origin_x);
        }
    }
}

void draw_plant_in_snow(SDL_Renderer *renderer, const SpriteSheet *sheet, const TileMap *map, LevelTheme theme, int row, int centre_x, int half, int origin_x)
{
    const int left = centre_x - half;
    const int right = centre_x + half + 1;     /* exclusive */

    /* Solid cover over the boughs. */
    draw_ground_rows(renderer, sheet, map, theme, row, left, right, 0, TREE_SNOW_ROWS, origin_x);
    /*
     * Past each end the cover thins out in a dither (the ground's pixels over
     * the shadow's, fewer and fewer), so a shadow running out from under the
     * tree fades away in the snow instead of being cut off.
     */
    for (int i = 0; i < TREE_SNOW_FADE; i++) {
        const float keep = (float)(TREE_SNOW_FADE - i) / (float)(TREE_SNOW_FADE + 1);
        redraw_snow_pixel_column(renderer, sheet, map, theme, row, left - 1 - i, keep, origin_x);
        redraw_snow_pixel_column(renderer, sheet, map, theme, row, right + i, keep, origin_x);
    }
}

void draw_trees(SDL_Renderer *renderer, const SpriteSheet *sheet,
                const TileMap *map, const TreeField *trees, int origin_x,
                int view_w, bool front, LevelTheme theme)
{
    for (int i = 0; i < MAX_TREES; i++) {
        const Tree *tree = &trees->items[i];
        if (!tree->active || tree->in_front != front) {
            continue;
        }
        const SpriteId id = sprite_tree(tree->size, tree->look);
        const SDL_Rect *src = &sheet->rects[id];
        const int x = origin_x + to_pixel(tree->base.x) - src->w / 2;
        if (x > view_w || x + src->w < 0) {
            continue;
        }
        draw_sprite(renderer, sheet, id, x,
                    to_pixel(tree->base.y) - (src->h - TREE_PAD_BELOW),
                    tree->mirrored);
        if (front) {
            const int row = (int)floorf(tree->base.y / (float)TILE_SIZE);
            draw_plant_in_snow(renderer, sheet, map, theme, row, to_pixel(tree->base.x),
                               (tree_width(tree->size) - 1) / 2 - TREE_SNOW_INSET, origin_x);
        }
    }
}

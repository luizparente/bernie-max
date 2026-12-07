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

/* Draws the ground's top rows again over world pixels [from_x, to_x) of `row`,
 * keeping only the pixels the dither lets through when `thin` (the fraction
 * of pixels kept, 0..1, falling away from the tree). */
static void redraw_snow_pixel_column(SDL_Renderer *renderer,
                                     const SpriteSheet *sheet,
                                     const TileMap *map, int row, int x,
                                     float keep, int origin_x)
{
    const int col = x >= 0 ? x / TILE_SIZE : -1;
    const SpriteId id = tile_sprite(map, col, row);
    if (id == SPRITE_COUNT || tilemap_get(map, col, row) != TILE_GROUND) {
        return;
    }
    const SDL_Rect *tile = &sheet->rects[id];
    for (int dy = 0; dy < TREE_SNOW_ROWS; dy++) {
        if (keep < 1.0f && bayer4(x, row * TILE_SIZE + dy) >= (int)(keep * 16.0f)) {
            continue;
        }
        const SDL_Rect part = { tile->x + (x - col * TILE_SIZE), tile->y + dy, 1, 1 };
        const SDL_Rect dst = { origin_x + x, row * TILE_SIZE + dy, 1, 1 };
        SDL_RenderCopy(renderer, sheet->atlas, &part, &dst);
    }
}

static void plant_tree_in_snow(SDL_Renderer *renderer, const SpriteSheet *sheet,
                               const TileMap *map, const Tree *tree,
                               int origin_x)
{
    const int row = (int)floorf(tree->base.y / (float)TILE_SIZE);
    const int half = (tree_width(tree->size) - 1) / 2 - TREE_SNOW_INSET;
    const int left = to_pixel(tree->base.x) - half;
    const int right = to_pixel(tree->base.x) + half + 1;     /* exclusive */

    /* Solid cover over the boughs, a tile at a time. */
    for (int col = left / TILE_SIZE - (left < 0 ? 1 : 0);
         col * TILE_SIZE < right; col++) {
        const SpriteId id = tile_sprite(map, col, row);
        if (id == SPRITE_COUNT || tilemap_get(map, col, row) != TILE_GROUND) {
            continue;
        }
        const int from_x = left > col * TILE_SIZE ? left : col * TILE_SIZE;
        const int to_x = right < (col + 1) * TILE_SIZE ? right
                                                       : (col + 1) * TILE_SIZE;
        if (to_x <= from_x) {
            continue;
        }
        const SDL_Rect *tile = &sheet->rects[id];
        const SDL_Rect part = { tile->x + (from_x - col * TILE_SIZE), tile->y,
                                to_x - from_x, TREE_SNOW_ROWS };
        const SDL_Rect dst = { origin_x + from_x, row * TILE_SIZE, to_x - from_x,
                               TREE_SNOW_ROWS };
        SDL_RenderCopy(renderer, sheet->atlas, &part, &dst);
    }
    /*
     * Past each end the cover thins out in a dither (the ground's pixels over
     * the shadow's, fewer and fewer), so a shadow running out from under the
     * tree fades away in the snow instead of being cut off.
     */
    for (int i = 0; i < TREE_SNOW_FADE; i++) {
        const float keep = (float)(TREE_SNOW_FADE - i) / (float)(TREE_SNOW_FADE + 1);
        redraw_snow_pixel_column(renderer, sheet, map, row, left - 1 - i, keep,
                                 origin_x);
        redraw_snow_pixel_column(renderer, sheet, map, row, right + i, keep,
                                 origin_x);
    }
}

void draw_trees(SDL_Renderer *renderer, const SpriteSheet *sheet,
                const TileMap *map, const TreeField *trees, int origin_x,
                int view_w, bool front)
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
            plant_tree_in_snow(renderer, sheet, map, tree, origin_x);
        }
    }
}

/*
 * draw_stables_lamps.[ch] - Reindeer Stables' foreground lamp posts (see draw_stables_lamps.h).
 */
#include "render/draw_stables_lamps.h"

#include "core/config.h"
#include "render/paint.h"
#include "render/draw_trees.h"
#include "render/draw_util.h"
#include "render/stables_tiles.h"
#include "render/soft_glow.h"

#define LAMP_FIRST_OFFSET_COLS 8        /* a segment's lamp is looked for from this far in... */
#define LAMP_JITTER_COLS       10       /* ...plus up to this many more (its own hash), then up to LAMP_TRIES columns on to find flat floor */
#define LAMP_TRIES             6

/* The floor row of a column: the first TILE_GROUND from the top, or -1 (a pit). */
static int floor_row_of(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_get(map, col, row) == TILE_GROUND) {
            return row;
        }
    }
    return -1;
}

bool stables_lamp_in_segment(const TileMap *map, int segment, int *col, int *floor_row)
{
    const int start = segment * STABLES_LAMP_SPACING_COLS + LAMP_FIRST_OFFSET_COLS + (int)(hash2(segment, 0, 0x1a3bu) % (unsigned)LAMP_JITTER_COLS);
    for (int c = start; c < start + LAMP_TRIES; c++) {
        if (c < 3 || c >= map->cols - 3 || stables_column_is_indoors(c, map->cols)) {
            continue;
        }
        const int row = floor_row_of(map, c);
        if (row >= 0 && floor_row_of(map, c - 1) == row && floor_row_of(map, c + 1) == row) {      /* flat: the same floor either side */
            *col = c;
            *floor_row = row;
            return true;
        }
    }
    return false;
}

void draw_stables_lamps(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    if (!game->stables.present) {
        return;
    }
    const int first_col = (-origin_x) / TILE_SIZE - STABLES_LAMP_W / TILE_SIZE - 2;
    const int last_col = (view_w - origin_x) / TILE_SIZE + 2;
    for (int segment = first_col / STABLES_LAMP_SPACING_COLS - 1; segment <= last_col / STABLES_LAMP_SPACING_COLS; segment++) {
        int col;
        int row;
        if (segment < 0 || !stables_lamp_in_segment(&game->map, segment, &col, &row)) {
            continue;
        }
        const int x = origin_x + col * TILE_SIZE + TILE_SIZE / 2 - STABLES_LAMP_POST_X;
        if (x > view_w || x + STABLES_LAMP_W < 0) {
            continue;
        }
        const SDL_Rect flame = { x + STABLES_LAMP_POST_X + 21, row * TILE_SIZE - STABLES_LAMP_TALL + 19, 3, 3 };
        soft_glow_draw(renderer, flame, 30, 0xffc45au, 150.0f);                             /* its light (soft_glow.h), behind the iron and the glass */
        draw_sprite(renderer, sheet, SPRITE_STABLES_LAMP, x, row * TILE_SIZE - STABLES_LAMP_GROUND, false);
        draw_plant_in_snow(renderer, sheet, &game->map, game->params.theme, row, col * TILE_SIZE + TILE_SIZE / 2, STABLES_LAMP_FOOT_HALF, origin_x);       /* the foot sinks into the snow like a pine's trunk: his shadow, feet and whatever lies there are covered */
    }
}

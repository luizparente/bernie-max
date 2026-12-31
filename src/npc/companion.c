/*
 * companion.[ch] - What Bernie's companions have in common (see companion.h).
 */
#include "npc/companion.h"

#include "core/config.h"
#include "core/tuning.h"

bool companion_off_screen(Rect body, const TileMap *map, CompanionView view)
{
    if (view.right <= view.left) {
        return false;                   /* no screen is known */
    }
    return body.x + body.w < view.left || body.x > view.right || body.y + body.h > tilemap_pixel_height(map);
}

bool companion_entry_spot(Rect body, const TileMap *map, CompanionView view, float leader_feet_y, Vec2 *feet, int *side)
{
    const float middle = (view.left + view.right) / 2.0f;
    *side = body.x + body.w / 2.0f < middle ? -1 : 1;
    const int feet_row = tile_first_overlapped(leader_feet_y - 1.0f);
    for (int k = 0; k < CLAIRE_ENTRY_COLS; k++) {
        const float x = *side < 0 ? view.left - CLAIRE_ENTRY_PX - (float)(k * TILE_SIZE) : view.right + CLAIRE_ENTRY_PX + (float)(k * TILE_SIZE);
        const int col = tile_first_overlapped(x);
        for (int step = 0; step < 8; step++) {
            const int row = feet_row + (step % 2 == 0 ? step / 2 : -(step + 1) / 2);      /* his own height first, then the nearest above and below */
            if (row < 1 || row >= map->rows || !tilemap_is_support(map, col, row)) {
                continue;
            }
            const Rect box = { x - body.w / 2.0f, (float)(row * TILE_SIZE) - body.h, body.w, body.h };
            if (!tilemap_rect_is_blocked(map, box)) {
                *feet = (Vec2){ x, (float)(row * TILE_SIZE) };
                return true;
            }
        }
    }
    return false;
}

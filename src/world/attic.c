/*
 * attic.c - The Elf Workshop's hidden loft (see attic.h).
 */
#include "world/attic.h"

#include "core/config.h"

int attic_floor_row(void)
{
    return ATTIC_FLOOR_ROWS_UP;
}

Attic attic_build(TileMap *map, int hatch_col)
{
    Attic attic = { .present = true, .left = hatch_col - 1, .right = hatch_col - 1 + ATTIC_COLS - 1, .hatch_col = hatch_col, .hatch_row = attic_floor_row() };
    const int floor = attic_floor_row();
    for (int col = attic.left; col <= attic.right; col++) {
        tilemap_set(map, col, 0, TILE_BRICK);                          /* the roof */
        tilemap_set(map, col, floor, TILE_BRICK);                      /* the floor (the hatch among it) */
    }
    for (int row = 0; row <= floor; row++) {
        tilemap_set(map, attic.left, row, TILE_BRICK);                 /* the walls */
        tilemap_set(map, attic.right, row, TILE_BRICK);
    }
    for (int row = floor - 1; row <= floor + 2; row++) {               /* the ladder stub: from the gallery up to the shut hatch... */
        if (row != floor) {
            tilemap_set(map, hatch_col, row, TILE_LADDER);
        }
    }
    for (int i = 1; i <= ATTIC_PRESENTS; i++) {                        /* ...and the stash of gift boxes on the floor */
        tilemap_set(map, hatch_col + 2 + i * 2, floor - 1, TILE_PRESENT);
    }
    return attic;
}

float attic_chute_x(const Attic *attic)
{
    return ((float)attic->right - 2.0f) * (float)TILE_SIZE;
}

void attic_update(Attic *attic, TileMap *map, bool freed)
{
    attic->events = 0;
    if (!attic->present) {
        return;
    }
    if (attic->state == ATTIC_SHUT && freed) {
        attic->state = ATTIC_OPENING;
        attic->timer = 0.0f;
        attic->events |= ATTIC_EVENT_OPEN;
    } else if (attic->state == ATTIC_OPENING) {
        attic->timer += TICK_DT;
        if (attic->timer >= ATTIC_OPEN_TIME) {
            attic->state = ATTIC_OPEN;
            tilemap_set(map, attic->hatch_col, attic->hatch_row, TILE_LADDER);
            attic->events |= ATTIC_EVENT_OPENED;
        }
    }
}

bool attic_is_open(const Attic *attic)
{
    return attic->state == ATTIC_OPEN;
}

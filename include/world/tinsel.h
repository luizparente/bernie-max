/*
 * tinsel.[ch] - The Elf Workshop's tangled tinsel: a curtain of wire and tinsel hanging from the roof of the hall over the floor, TINSEL_ROWS tiles down. Walking under
 *   it is free; a high jump gets him tangled in it, and a tangled Bernie runs at the icing's slowed pace (Player.sticky_timer) for TINSEL_TANGLE_TIME seconds. It is only
 *   ever hung over level floor with no pit under it (a slowed jump into a pit would be unfair), and never over a ladder, a shelf or a lift's travel. No SDL.
 */
#ifndef BERNIE_TINSEL_H
#define BERNIE_TINSEL_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/tilemap.h"

enum {
    TINSEL_EVENT_TANGLE = 1     /* he has just got tangled in it: the glitter and the jingle */
};

typedef struct Tinsel {
    bool active;
    int first_col;
    int cols;
    bool tangled;       /* he was in it a tick ago (an entry is one event, not one a tick) */
    float sway;         /* seconds since he last disturbed it (the painter swings it, dying away) */
    uint8_t events;
} Tinsel;

typedef struct TinselField {
    Tinsel items[MAX_TINSELS];
} TinselField;

void tinsels_clear(TinselField *tinsels);

/* Hangs one over `cols` columns from `first_col`. False when full. */
bool tinsels_add(TinselField *tinsels, int first_col, int cols);

/* Curtains over the flat floors in columns `first_col`..`last_col`, TINSEL_GAP_MIN_COLS..TINSEL_GAP_MAX_COLS apart (times `gap_percent`/100); from `seed` (a stream of its own). Returns how many. */
int tinsels_place(TinselField *tinsels, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

/* The curtain's box (it hangs from the top of the level). */
Rect tinsel_rect(const Tinsel *tinsel);

/* One tick with his body: events, the sway; true when he is in a curtain this tick. */
bool tinsels_update(TinselField *tinsels, Rect body);

int tinsels_count(const TinselField *tinsels);

#endif /* BERNIE_TINSEL_H */

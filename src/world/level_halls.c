/*
 * level_halls.c - The floor plan of the Snow Queen's Halls (see level_halls.h).
 */
#include "world/level_halls.h"

#include <stddef.h>

#include "core/config.h"
#include "core/mathutil.h"

/* How much of its plain weight each hazard keeps in each part, in percent. */
static const int k_zone_percent[HALLS_ZONE_COUNT][HAZARD_KIND_COUNT] = {
    /*                          pit  step block bar  field thin crevasse */
    [HALLS_ZONE_ENTRANCE] = { 40,  0,   70,   30,  0,    0,   0 },
    [HALLS_ZONE_MIRRORS]  = { 90,  0,   80,   50,  0,    0,   0 },
    [HALLS_ZONE_GALLERY]  = { 80,  0,   60,   40,  0,    0,   0 },
    [HALLS_ZONE_ATRIUM]   = { 60,  0,   70,   50,  0,    0,   0 },
    [HALLS_ZONE_EXIT]     = { 0,   0,   0,    0,   0,    0,   0 },
};

typedef struct Planned {
    float share;            /* due once the builder is this far along */
    HallsPartKind kind;
    int cols;               /* the floor it takes */
} Planned;

/* The palace, in order. */
static const Planned k_plan[] = {
    { 0.05f, HPART_STAIRS, 16 },
    { 0.22f, HPART_PANEL, 12 },
    { 0.27f, HPART_COIN_ROOM, 18 },
    { 0.33f, HPART_PANEL, 12 },
    { 0.37f, HPART_ALCOVE, 20 },
    { 0.45f, HPART_CHASM, HALLS_CHASM_COLS },
    { 0.50f, HPART_CHASM, HALLS_CHASM_COLS },
    { 0.54f, HPART_CONSERVATORY, 46 },
    { 0.62f, HPART_CHASM, HALLS_CHASM_COLS },
    { 0.65f, HPART_COIN_ROOM, 18 },
    { 0.71f, HPART_CLIMB, 4 },
    { 0.74f, HPART_LIFT, 14 },
    { 0.78f, HPART_CLIMB, 4 },
    { 0.81f, HPART_PLATFORMS, 7 },
    { 0.84f, HPART_PANEL, 12 },
    { 0.87f, HPART_CRUMBLE, 7 },
    { 0.90f, HPART_CLIMB, 4 },
};
#define PLAN_COUNT ((int)(sizeof k_plan / sizeof k_plan[0]))

HallsZone halls_zone_at(int col, int length_cols)
{
    if (col >= length_cols - HALLS_EXIT_COLS) {
        return HALLS_ZONE_EXIT;
    }
    const float share = (float)col / (float)length_cols;
    if (share < HALLS_MIRRORS_FROM_SHARE) {
        return HALLS_ZONE_ENTRANCE;
    }
    if (share < HALLS_GALLERY_FROM_SHARE) {
        return HALLS_ZONE_MIRRORS;
    }
    return share < HALLS_ATRIUM_FROM_SHARE ? HALLS_ZONE_GALLERY : HALLS_ZONE_ATRIUM;
}

int halls_scale_weight(const Builder *b, HazardKind kind, int base)
{
    return base * k_zone_percent[halls_zone_at(b->col, b->params->length_cols)][kind] / 100;
}

static HallsPart *mark(Builder *b, HallsPartKind kind, int cols)
{
    HallsLayout *layout = &b->halls_layout;
    HallsPart *part = &layout->parts[layout->part_count < MAX_HALLS_PARTS - 1 ? layout->part_count++ : layout->part_count];
    *part = (HallsPart){ kind, b->col, cols, surface_row(b) };
    return part;
}

/* A step of the mirrored stairs: `way` rows up or down, one column of floor (the stairs' steps are narrow). */
static void step(Builder *b, int way)
{
    b->elevation += way;
    emit_flat(b, 1, false);
}

/* A stretch of nothing: the floor simply stops and goes on. */
static void gap(Builder *b, int cols)
{
    b->col += cols;
}

static void emit_part(Builder *b, const Planned *planned)
{
    (void)mark(b, planned->kind, planned->cols);
    const int row = surface_row(b);
    switch (planned->kind) {
    case HPART_STAIRS:                                      /* up two rows, a balcony, down again */
        step(b, 1);
        step(b, 1);
        emit_flat(b, planned->cols - 4, false);
        step(b, -1);
        step(b, -1);
        break;
    case HPART_CHASM:
        gap(b, planned->cols);
        break;
    case HPART_CLIMB:
        step(b, 1);
        emit_flat(b, planned->cols - 1, false);
        break;
    case HPART_PLATFORMS:
        gap(b, planned->cols);
        break;
    case HPART_CRUMBLE: {                                   /* two ledges of ice over the drop: they fall CRUMBLE_SECONDS after the first step */
        for (int dc = 0; dc < planned->cols; dc++) {
            if (dc % 3 != 0) {
                tilemap_set(b->map, b->col + dc, row, TILE_THIN_ICE);
            }
        }
        gap(b, planned->cols);
        break;
    }
    default:
        emit_flat(b, planned->cols, false);
        break;
    }
}

void halls_emit_parts(Builder *b, int limit)
{
    HallsLayout *layout = &b->halls_layout;
    while (layout->next < PLAN_COUNT && (float)b->col >= k_plan[layout->next].share * (float)b->params->length_cols) {
        const Planned *planned = &k_plan[layout->next++];
        if (b->col + planned->cols + b->params->flat_min_cols > limit || (planned->kind == HPART_CLIMB && b->elevation >= HALLS_TERRACE_ROWS)) {
            continue;                                       /* a short level leaves it out */
        }
        emit_part(b, planned);
        emit_flat(b, b->params->flat_min_cols, false);
    }
}

void halls_emit_exit(Builder *b)
{
    while (b->elevation < HALLS_TERRACE_ROWS) {
        step(b, 1);
    }
    (void)mark(b, HPART_DOORS, b->params->length_cols - b->col);
}

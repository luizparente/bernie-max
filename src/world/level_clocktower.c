/*
 * level_clocktower.c - See level_clocktower.h.
 */
#include "world/level_clocktower.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "core/tuning.h"
#include "world/level_builder.h"

#define LAYOUT_STREAM   0xC10C7001u
#define FOE_STREAM      0xC10C7002u
#define TRIM_STREAM     0xC10C7003u

#define FLOOR_ROW       BASE_SURFACE_ROW                    /* the tower's floor... */
#define FLOOR_Y         ((float)(FLOOR_ROW * TILE_SIZE))    /* ...and its top, px */
#define BELFRY_ROW      (FLOOR_ROW - 4)                     /* the belfry's deck, at the top of the last stair */
#define PIT_DRUM_Y      ((float)SCREEN_H - 1.0f)            /* a drum at the bottom of a gap (scenery: below the floor it hurts nobody) */
#define START_COLS      12
#define MAX_TOWER_COLS  1024

typedef struct Tower {
    Level *level;
    TileMap *map;
    Rng rng;            /* the layout... */
    Rng foes;           /* ...who stands where... */
    Rng trim;           /* ...and the clutter, each a stream of its own */
    int col;            /* the next column to lay */
    int percent;        /* how thick the creatures and hazards are */
    int trains;         /* lever and key groups given out */
    bool taken[MAX_TOWER_COLS];     /* columns something stands in: no clutter there */
} Tower;

static int most_of(int a, int b)
{
    return a > b ? a : b;
}

static float at_col(int col)
{
    return (float)(col * TILE_SIZE);
}

static float middle_of(int col)
{
    return at_col(col) + (float)TILE_SIZE / 2.0f;
}

static void take(Tower *t, int first, int count)
{
    for (int c = most_of(first, 0); c < first + count && c < MAX_TOWER_COLS; c++) {
        t->taken[c] = true;
    }
}

/* Ground from `row` to the bottom in columns col..col+count-1. */
static void ground(Tower *t, int first, int count, int row)
{
    for (int c = first; c < first + count; c++) {
        for (int r = row; r < LEVEL_ROWS; r++) {
            tilemap_set(t->map, c, r, TILE_GROUND);
        }
    }
}

static void lay(Tower *t, int count)
{
    ground(t, t->col, count, FLOOR_ROW);
    t->col += count;
}

static void row_of(Tower *t, int first, int count, int row, TileType tile)
{
    for (int c = first; c < first + count; c++) {
        tilemap_set(t->map, c, row, tile);
    }
}

/* ---- things -------------------------------------------------------------- */

/* One machine; its index (or -1 when the field is full). */
static int machine(Tower *t, ClockMachine what)
{
    ClockMachineField *field = &t->level->clocktower.machines;
    for (int i = 0; i < MAX_CLOCK_MACHINES; i++) {
        if (!field->items[i].active) {
            (void)clock_machines_add(field, what);
            return i;
        }
    }
    return -1;
}

static void prop(Tower *t, ClockPropKind kind, float x, float floor_y)
{
    (void)clock_props_add(&t->level->clocktower.props, kind, x, floor_y, 0);
}

static void spikes(Tower *t, float x, float floor_y, float width)
{
    (void)machine(t, (ClockMachine){ .kind = CMACH_SPIKES, .x = x, .y = floor_y, .size = width, .phase = rng_float(&t->trim, 0.0f, 1.0f) });
}

static void gap(Tower *t, int cols, bool drum)
{
    if (drum) {
        spikes(t, at_col(t->col) + at_col(cols) / 2.0f, PIT_DRUM_Y, at_col(cols) - 16.0f);
    }
    take(t, t->col - 1, cols + 2);
    t->col += cols;
}

static void beetle(Tower *t, int col, float floor_y, int percent)
{
    if (rng_percent(&t->foes, percent * t->percent / 100)) {
        (void)cog_beetles_add(&t->level->clocktower.beetles, (Vec2){ middle_of(col), floor_y }, rng_percent(&t->foes, 50) ? FACING_LEFT : FACING_RIGHT,
                              rng_range(&t->foes, 0, COG_BEETLE_VARIANTS - 1));
    }
}

static void rider(Tower *t, int on, int percent)
{
    if (rng_percent(&t->foes, percent * t->percent / 100)) {
        (void)cog_beetles_add_on(&t->level->clocktower.beetles, &t->level->clocktower.machines, on, rng_range(&t->foes, 0, COG_BEETLE_VARIANTS - 1));
    }
}

static void cuckoo(Tower *t, float x, float floor_y, int percent)
{
    if (rng_percent(&t->foes, percent * t->percent / 100)) {
        (void)cuckoos_add(&t->level->clocktower.cuckoos, (Vec2){ x, floor_y - CUCKOO_DOOR_UP_PX }, FACING_LEFT);
    }
}

/*
 * A Chime Gargoyle squatting on the floor, clear floor about it: he cannot leap it, so it is fought (two blows, from the ground), and its ring is jumped. It stands on the floor so
 * its ring runs where he walks and his fist can reach it.
 */
static void guard(Tower *t, int col, int percent)
{
    take(t, col - 3, 7);
    if (rng_percent(&t->foes, percent * t->percent / 100)) {
        (void)gargoyles_add(&t->level->clocktower.gargoyles, (Vec2){ middle_of(col), FLOOR_Y }, FACING_LEFT);
    }
}

/* Gear boxes (and the odd brick) three rows over the floor, to be punched or bumped for coins. */
static void boxes(Tower *t, int col, int count, int row)
{
    for (int i = 0; i < count; i++) {
        tilemap_set(t->map, col + i, row, i == count / 2 || rng_percent(&t->rng, 50) ? TILE_PRESENT : TILE_BRICK);
    }
}

/* ---- the foyer ----------------------------------------------------------- */

static void seg_pendulum(Tower *t)
{
    const int first = t->col;
    lay(t, 16);
    (void)machine(t, (ClockMachine){ .kind = CMACH_PENDULUM, .x = at_col(first + 8), .y = 4.0f, .size = 165.0f, .phase = rng_float(&t->rng, 0.0f, 1.0f) });
    take(t, first + 2, 12);
}

static void seg_doors(Tower *t)
{
    const int first = t->col;
    lay(t, 14);
    cuckoo(t, middle_of(first + 8), FLOOR_Y, 100);
    beetle(t, first + 4, FLOOR_Y, 80);
    take(t, first + 7, 3);
}

static void seg_weight(Tower *t)
{
    const int first = t->col;
    lay(t, 10);
    (void)machine(t, (ClockMachine){ .kind = CMACH_WEIGHT, .x = at_col(first + 5), .y = 6.0f, .size = FLOOR_Y - 26.0f, .phase = rng_float(&t->rng, 0.0f, 1.0f) });
    take(t, first + 3, 4);
}

/* A brass crate to hop up on and gear boxes over it. */
static void seg_boxes(Tower *t)
{
    const int first = t->col;
    lay(t, 14);
    row_of(t, first + 3, 2, FLOOR_ROW - 1, TILE_BRICK);
    boxes(t, first + 6, rng_range(&t->rng, 2, 4), FLOOR_ROW - 4);
    beetle(t, first + 11, FLOOR_Y, 70);
    take(t, first + 2, 9);
}

static void seg_drum(Tower *t)
{
    const int first = t->col;
    lay(t, 12);
    spikes(t, at_col(first + 6), FLOOR_Y, 32.0f);
    take(t, first + 4, 4);
}

/* A mail tube on the floor into a sealed coin room up in the works, and the tube that brings him back. */
static void seg_coin_room(Tower *t)
{
    const int first = t->col;
    const int room = first + 4;
    const float floor_in = at_col(5);                                   /* the room's floor */
    lay(t, 20);
    row_of(t, room, 12, 0, TILE_BRICK);
    row_of(t, room, 12, 5, TILE_BRICK);
    for (int r = 0; r <= 5; r++) {
        tilemap_set(t->map, room, r, TILE_BRICK);
        tilemap_set(t->map, room + 11, r, TILE_BRICK);
    }
    for (int c = room + 4; c <= room + 7; c++) {
        tilemap_set(t->map, c, 2, TILE_PRESENT);
    }
    tilemap_set(t->map, room + 5, 4, TILE_PRESENT);
    tilemap_set(t->map, room + 6, 4, TILE_PRESENT);
    WarpField *warps = &t->level->workshop.warps;
    const Vec2 in = { at_col(first + 2), FLOOR_Y };
    const Vec2 up = { at_col(room + 2), floor_in };
    const Vec2 back = { at_col(room + 10), floor_in };
    const Vec2 down = { at_col(first + 18), FLOOR_Y };
    (void)warps_add(warps, in, up, true);
    (void)warps_add(warps, back, down, true);
    prop(t, CPROP_TUBE, in.x, in.y);
    prop(t, CPROP_TUBE, up.x, up.y);
    prop(t, CPROP_TUBE, back.x, back.y);
    prop(t, CPROP_TUBE, down.x, down.y);
    take(t, first, 20);
}

/* ---- the gear hall ------------------------------------------------------- */

/* A wheel in a gap with a level ledge rocking on its crown. */
static int pit_wheel(Tower *t, int dir)
{
    const float middle = at_col(t->col) + at_col(CLOCK_PIT_COLS) / 2.0f;
    const int on = machine(t, (ClockMachine){ .kind = CMACH_GEAR, .x = middle, .y = FLOOR_Y + 14.0f, .size = 20.0f, .dir = dir, .rocks = true, .phase = rng_float(&t->rng, 0.0f, 1.0f) });
    gap(t, CLOCK_PIT_COLS, false);
    return on;
}

static void seg_rock(Tower *t)
{
    lay(t, 5);
    const int on = pit_wheel(t, rng_percent(&t->rng, 50) ? 1 : -1);
    rider(t, on, 40);
    lay(t, 5);
}

/* Two wheels turning against each other, a pillar between. */
static void seg_train(Tower *t)
{
    lay(t, 4);
    const int dir = rng_percent(&t->rng, 50) ? 1 : -1;
    (void)pit_wheel(t, dir);
    lay(t, 3);
    const int on = pit_wheel(t, -dir);
    rider(t, on, 60);
    lay(t, 4);
}

static void seg_rail(Tower *t)
{
    lay(t, 5);
    const float middle = at_col(t->col) + at_col(CLOCK_PIT_COLS) / 2.0f;
    const int on = machine(t, (ClockMachine){ .kind = CMACH_RAIL, .x = middle, .y = FLOOR_Y - 32.0f, .size = 44.0f, .phase = rng_float(&t->rng, 0.0f, 1.0f) });
    gap(t, CLOCK_PIT_COLS, true);
    rider(t, on, 40);
    lay(t, 5);
}

static void seg_rack(Tower *t)
{
    lay(t, 5);
    const float middle = at_col(t->col) + at_col(CLOCK_PIT_COLS) / 2.0f;
    (void)machine(t, (ClockMachine){ .kind = CMACH_RACK, .x = middle - 24.0f, .y = FLOOR_Y - 40.0f, .size = 48.0f, .phase = rng_float(&t->rng, 0.0f, 1.0f) });
    gap(t, CLOCK_PIT_COLS, true);
    lay(t, 5);
}

/* A great wheel on the wall whose ledge goes right round: up to a shelf of gear boxes. */
static void seg_wheel(Tower *t)
{
    const int first = t->col;
    lay(t, 20);
    const int on = machine(t, (ClockMachine){ .kind = CMACH_GEAR, .x = at_col(first + 6), .y = FLOOR_Y - 74.0f, .size = 26.0f, .dir = rng_percent(&t->rng, 50) ? 1 : -1,
                                              .phase = rng_float(&t->rng, 0.0f, 1.0f) });
    row_of(t, first + 11, 5, 4, TILE_SHELF);
    boxes(t, first + 12, 3, 1);
    rider(t, on, 30);
    beetle(t, first + 14, FLOOR_Y, 60);
    take(t, first + 3, 7);
}

/* Spring pawls snap over the lips of a narrow gap. */
static void seg_pawl(Tower *t)
{
    lay(t, 6);
    (void)machine(t, (ClockMachine){ .kind = CMACH_PAWL, .x = at_col(t->col) - 14.0f, .y = FLOOR_Y, .size = 16.0f, .phase = rng_float(&t->rng, 0.0f, 1.0f) });
    gap(t, 2, false);
    lay(t, 6);
}

/* A toothed wheel on the floor, and the lever box that stops it. */
static void seg_teeth(Tower *t)
{
    const int first = t->col;
    const int train = ++t->trains;
    lay(t, 16);
    (void)clock_switches_add(&t->level->clocktower.switches, &t->level->clocktower.props, (Vec2){ middle_of(first + 3), FLOOR_Y }, train, false);
    (void)machine(t, (ClockMachine){ .kind = CMACH_GEAR, .x = at_col(first + 10), .y = FLOOR_Y - 14.0f, .size = 14.0f, .dir = 1, .bare = true, .train = train });
    take(t, first + 2, 11);
}

/* A chain lift that stands still until its key is wound: it rises to a shelf of gear boxes (the ladder at the shelf's far end is the slow way up: nothing is out of reach). */
static void seg_key(Tower *t)
{
    const int first = t->col;
    const int train = ++t->trains;
    lay(t, 18);
    (void)clock_switches_add(&t->level->clocktower.switches, &t->level->clocktower.props, (Vec2){ middle_of(first + 3), FLOOR_Y }, train, true);
    (void)machine(t, (ClockMachine){ .kind = CMACH_LIFT, .x = at_col(first + 8), .y = FLOOR_Y - 42.0f, .size = 40.0f, .halted = true, .train = train, .phase = 0.25f });
    row_of(t, first + 10, 5, 5, TILE_SHELF);
    for (int r = 4; r < FLOOR_ROW; r++) {                             /* (a ladder stands a tile above its ledge) */
        tilemap_set(t->map, first + 15, r, TILE_LADDER);
    }
    boxes(t, first + 11, 3, 2);
    take(t, first + 2, 9);
    take(t, first + 14, 3);
}

static void seg_guard(Tower *t)
{
    const int first = t->col;
    lay(t, 14);
    guard(t, first + 9, 100);
    beetle(t, first + 3, FLOOR_Y, 50);
}

static void seg_watch(Tower *t)
{
    const int first = t->col;
    lay(t, 9);
    t->level->clocktower.layout.watch_col = first + 4;
    fire_lantern_pickup_set(&t->level->lantern, (Vec2){ middle_of(first + 4), FLOOR_Y });
    t->level->lantern.watch = true;
    take(t, first + 2, 5);
}

/* ---- the pendulum shaft -------------------------------------------------- */

static void tower_block(Tower *t, int cols, int up)
{
    ground(t, t->col, cols, FLOOR_ROW - up);
    take(t, t->col, cols);
    t->col += cols;
}

/*
 * The shaft, within the one screen: towers two rows higher each, up and over and down again, the gaps between them bottomless. A pendulum swings a ledge across one of the high
 * gaps and a chain lift rides in the other; both gaps are jumps as well.
 */
static void seg_climb(Tower *t, bool weight)
{
    lay(t, 4);
    tower_block(t, 3, 2);
    gap(t, 3, true);
    tower_block(t, 3, 4);
    cuckoo(t, at_col(t->col) - 24.0f, FLOOR_Y - at_col(4), 70);              /* on this tower, never over the pit: its post stands on it */
    gap(t, 3, true);
    boxes(t, t->col, 2, FLOOR_ROW - 9);                              /* clear of the pendulum's arc */
    beetle(t, t->col + 2, FLOOR_Y - at_col(6), 60);
    tower_block(t, 4, 6);
    const float swing_x = at_col(t->col) + at_col(CLOCK_PIT_COLS) / 2.0f;
    (void)machine(t, (ClockMachine){ .kind = CMACH_PENDULUM, .x = swing_x, .y = 4.0f, .size = 72.0f, .dir = 1, .phase = rng_float(&t->rng, 0.0f, 1.0f) });
    gap(t, CLOCK_PIT_COLS, true);
    boxes(t, t->col + 2, 2, FLOOR_ROW - 9);
    tower_block(t, 4, 6);
    const float lift_x = at_col(t->col) + at_col(CLOCK_PIT_COLS) / 2.0f;
    if (weight) {                                                   /* a counterweight falls through the gap instead: jump it between strokes */
        (void)machine(t, (ClockMachine){ .kind = CMACH_WEIGHT, .x = lift_x, .y = 6.0f, .size = 150.0f, .phase = rng_float(&t->rng, 0.0f, 1.0f) });
    } else {
        (void)machine(t, (ClockMachine){ .kind = CMACH_LIFT, .x = lift_x, .y = FLOOR_Y - 70.0f, .size = 40.0f, .phase = rng_float(&t->rng, 0.0f, 1.0f) });
    }
    gap(t, CLOCK_PIT_COLS, true);
    beetle(t, t->col + 1, FLOOR_Y - at_col(4), 40);
    tower_block(t, 3, 4);
    gap(t, 3, true);
    tower_block(t, 3, 2);
    lay(t, 4);
}

static void seg_weights(Tower *t)
{
    const int first = t->col;
    lay(t, 24);
    for (int i = 0; i < 2; i++) {
        (void)machine(t, (ClockMachine){ .kind = CMACH_WEIGHT, .x = at_col(first + 5 + 5 * i), .y = 6.0f, .size = FLOOR_Y - 26.0f, .phase = 0.5f * (float)i });
    }
    take(t, first + 3, 10);
    guard(t, first + 19, 100);
}

/* ---- the escapement room ------------------------------------------------- */

/*
 * The optional chamber: planks to climb onto its roof (the way on goes over it) and a brass panel under them, which any blow sends up. Inside, pawls and tiny wheels, the five
 * clock-mice in their glass cases, and past a second panel that only the last freed mouse opens, the hidden room of gear boxes.
 */
static void seg_escapement(Tower *t)
{
    Clocktower *tower = &t->level->clocktower;
    lay(t, 4);
    row_of(t, t->col, 3, FLOOR_ROW - 2, TILE_SHELF);                    /* the step up: planks he walks under */
    lay(t, 3);
    const int door = t->col;
    const int inner = CLOCK_PANEL_COLS + CLOCK_MICE * 4 + 2;            /* panel, the chamber... */
    const int hidden = door + inner;                                    /* ...the second panel, the hidden room... */
    const int wall = hidden + CLOCK_PANEL_COLS + 8;                     /* ...and the far wall */
    lay(t, wall - door + 1);
    row_of(t, door, wall - door + 1, FLOOR_ROW - 4, TILE_BRICK);        /* the roof */
    for (int r = FLOOR_ROW - 3; r < FLOOR_ROW; r++) {
        tilemap_set(t->map, wall, r, TILE_BRICK);
    }
    (void)clock_panels_add(&tower->panels, t->map, door, FLOOR_ROW - 3, false);
    (void)clock_panels_add(&tower->panels, t->map, hidden, FLOOR_ROW - 3, true);
    tower->layout.room_first = door + CLOCK_PANEL_COLS;
    tower->layout.room_last = wall - 1;
    prop(t, CPROP_PANEL, at_col(door + 1), FLOOR_Y);
    prop(t, CPROP_PANEL, at_col(hidden + 1), FLOOR_Y);
    for (int i = 0; i < CLOCK_MICE; i++) {
        (void)villagers_add(&t->level->villagers, (Vec2){ at_col(door + 4 + 4 * i), FLOOR_Y }, i);
    }
    for (int i = 0; i < 2; i++) {                                       /* two pawls among the cases, and two little wheels turning on the wall behind */
        (void)machine(t, (ClockMachine){ .kind = CMACH_PAWL, .x = at_col(door + 6 + 8 * i) - 4.0f, .y = FLOOR_Y, .size = 16.0f, .phase = 0.45f * (float)i });
    }
    (void)machine(t, (ClockMachine){ .kind = CMACH_GEAR, .x = at_col(door + 10), .y = FLOOR_Y - 36.0f, .size = 8.0f, .dir = -1, .bare = true, .harmless = true });
    (void)machine(t, (ClockMachine){ .kind = CMACH_GEAR, .x = at_col(door + 18), .y = FLOOR_Y - 36.0f, .size = 8.0f, .dir = 1, .bare = true, .harmless = true });
    for (int c = hidden + CLOCK_PANEL_COLS + 1; c < wall - 1; c++) {
        tilemap_set(t->map, c, FLOOR_ROW - 1, TILE_PRESENT);
        if (c % 2 == 0) {
            tilemap_set(t->map, c, FLOOR_ROW - 2, TILE_PRESENT);
        }
    }
    cuckoo(t, middle_of(door + 14), FLOOR_Y - at_col(4), 100);          /* up on the roof */
    beetle(t, door + 8, FLOOR_Y - at_col(4), 90);
    take(t, door - 4, wall - door + 8);
    row_of(t, t->col, 3, FLOOR_ROW - 2, TILE_SHELF);                    /* and down again */
    lay(t, 6);
}

/* ---- the bell chamber ---------------------------------------------------- */

/* The back of a face: the minute and hour hands sweep round one arbor, and ride him up to the gallery. */
static void seg_hands(Tower *t)
{
    const int first = t->col;
    lay(t, 26);
    const Vec2 arbor = { at_col(first + 9), FLOOR_Y - 92.0f };
    const float phase = rng_float(&t->rng, 0.0f, 1.0f);
    (void)machine(t, (ClockMachine){ .kind = CMACH_HAND, .x = arbor.x, .y = arbor.y, .size = 80.0f, .dir = 0, .phase = phase });
    (void)machine(t, (ClockMachine){ .kind = CMACH_HAND, .x = arbor.x, .y = arbor.y, .size = 56.0f, .dir = 1, .phase = phase + 0.5f });
    row_of(t, first + 16, 6, 4, TILE_SHELF);
    boxes(t, first + 17, 4, 1);
    cuckoo(t, middle_of(first + 22), FLOOR_Y, 50);
    take(t, first + 7, 5);
}

/* Up to the belfry in two steps of two rows, the great bell, the jammed wheel, and the pole. */
static void belfry(Tower *t, const LevelParams *p)
{
    Clocktower *tower = &t->level->clocktower;
    const int goal = p->length_cols - CLOCK_GOAL_FROM_END_COLS;
    const int deck = goal - 18;
    lay(t, most_of(deck - 4 - t->col, 0));
    ground(t, t->col, deck - t->col, FLOOR_ROW - 2);
    ground(t, deck, p->length_cols - deck, BELFRY_ROW);
    take(t, t->col - 2, p->length_cols - t->col + 2);
    t->col = p->length_cols;
    const float deck_y = at_col(BELFRY_ROW);
    tower->layout.bell_col = goal - 4;
    prop(t, CPROP_BELL, at_col(goal - 4), deck_y);
    const float wheel_x = at_col(goal - 11);
    (void)machine(t, (ClockMachine){ .kind = CMACH_GEAR, .x = wheel_x, .y = deck_y - 52.0f, .size = 24.0f, .dir = 1, .bare = true, .halted = true });
    prop(t, CPROP_SPARE_HAND, wheel_x - 20.0f, deck_y);                 /* wedged against it */
    (void)cog_beetles_add(&tower->beetles, (Vec2){ middle_of(deck + 3), deck_y }, FACING_LEFT, rng_range(&t->foes, 0, COG_BEETLE_VARIANTS - 1));
}

/* ---- the whole ----------------------------------------------------------- */

typedef void (*Segment)(Tower *t);

/* A stretch of plain floor between set pieces: gear boxes overhead now and then, a beetle now and then. */
static void rest(Tower *t, int cols)
{
    const int first = t->col;
    lay(t, cols);
    if (cols >= 7 && rng_percent(&t->rng, 40)) {
        boxes(t, first + 2, rng_range(&t->rng, 2, 3), FLOOR_ROW - 3);
        take(t, first + 2, 3);
    } else {
        beetle(t, first + cols / 2, FLOOR_Y, 35);
    }
}

/*
 * Every set piece of a zone once (in an order of the seed's own), a rest after each, then more of them while they still fit before `end`; the floor runs on to `end`.
 * `wide` is each one's width.
 */
static void zone(Tower *t, const Segment *pieces, const int *wide, int count, int end)
{
    int order[16];
    for (int i = 0; i < count; i++) {
        order[i] = i;
    }
    for (int i = count - 1; i > 0; i--) {
        const int j = rng_range(&t->rng, 0, i);
        const int held = order[i];
        order[i] = order[j];
        order[j] = held;
    }
    for (int i = 0; i < count; i++) {
        if (t->col + wide[order[i]] <= end) {
            pieces[order[i]](t);
            rest(t, mini(rng_range(&t->rng, 4, 8), most_of(end - t->col, 0)));
        }
    }
    for (int tries = 0; tries < 24; tries++) {
        const int i = rng_range(&t->rng, 0, count - 1);
        if (t->col + wide[i] <= end) {
            pieces[i](t);
            rest(t, mini(rng_range(&t->rng, 4, 8), most_of(end - t->col, 0)));
        }
    }
    if (end > t->col) {
        lay(t, end - t->col);
    }
}

static void trim(Tower *t, int last_col)
{
    static const ClockPropKind k_clutter[] = { CPROP_COGS, CPROP_SPRING, CPROP_SCREWS, CPROP_SPROCKET, CPROP_OILCAN, CPROP_WRENCH, CPROP_HAMMER, CPROP_SPARE_HAND, CPROP_VALVE };
    for (int col = START_COLS; col < last_col; col += rng_range(&t->trim, 7, 15)) {
        const bool clear = !t->taken[col] && tilemap_is_solid(t->map, col, FLOOR_ROW) && tilemap_is_solid(t->map, col - 1, FLOOR_ROW) && tilemap_is_solid(t->map, col + 1, FLOOR_ROW) &&
                           tilemap_get(t->map, col, FLOOR_ROW - 1) == TILE_EMPTY && tilemap_get(t->map, col, FLOOR_ROW - 2) == TILE_EMPTY;
        if (clear) {
            prop(t, k_clutter[rng_range(&t->trim, 0, (int)(sizeof k_clutter / sizeof k_clutter[0]) - 1)], middle_of(col), FLOOR_Y);
        }
    }
}

void carve_clocktower(Level *level, const LevelParams *p, uint32_t seed)
{
    Tower t = { .level = level, .map = &level->map, .percent = p->tower_percent };
    rng_seed(&t.rng, rng_hash(seed ^ LAYOUT_STREAM));
    rng_seed(&t.foes, rng_hash(seed ^ FOE_STREAM));
    rng_seed(&t.trim, rng_hash(seed ^ TRIM_STREAM));
    Clocktower *tower = &level->clocktower;
    tower->present = true;
    tower->hung = true;
    ClockLayout *layout = &tower->layout;
    const int goal = p->length_cols - CLOCK_GOAL_FROM_END_COLS;
    layout->hall_first = (int)((float)p->length_cols * CLOCK_GEAR_HALL_SHARE);
    layout->shaft_first = (int)((float)p->length_cols * CLOCK_SHAFT_SHARE);
    layout->escapement_first = (int)((float)p->length_cols * CLOCK_ESCAPEMENT_SHARE);
    layout->bell_first = (int)((float)p->length_cols * CLOCK_BELL_SHARE);

    /* The Clock Gate Foyer: the gate behind him, a sentry already on the move. */
    lay(&t, START_COLS);
    beetle(&t, START_COLS - 2, FLOOR_Y, 100);
    static const Segment k_foyer[] = { seg_pendulum, seg_coin_room, seg_doors, seg_weight, seg_boxes, seg_drum };
    static const int k_foyer_wide[] = { 16, 20, 14, 10, 14, 12 };
    zone(&t, k_foyer, k_foyer_wide, 6, layout->hall_first);

    /* The Gear Hall, the watch at its far end. */
    static const Segment k_hall[] = { seg_wheel, seg_train, seg_rail, seg_teeth, seg_key, seg_rock, seg_rack, seg_pawl, seg_guard, seg_coin_room };
    static const int k_hall_wide[] = { 20, 18, 14, 16, 18, 14, 14, 14, 14, 20 };
    zone(&t, k_hall, k_hall_wide, 10, layout->shaft_first - 10);
    seg_watch(&t);
    lay(&t, most_of(layout->shaft_first - t.col, 0));

    /* The Pendulum Shaft. */
    seg_climb(&t, false);
    rest(&t, 8);
    seg_weights(&t);
    if (t.col + 50 <= layout->escapement_first) {
        rest(&t, 8);
        seg_climb(&t, true);
    }
    lay(&t, most_of(layout->escapement_first - t.col, 0));

    /* The Escapement Room, over it or through it. */
    seg_escapement(&t);
    lay(&t, most_of(layout->bell_first - t.col, 0));

    /* The Bell Chamber. */
    static const Segment k_bell[] = { seg_hands, seg_rail, seg_guard, seg_weight, seg_hands };
    static const int k_bell_wide[] = { 26, 14, 14, 10, 26 };
    zone(&t, k_bell, k_bell_wide, 5, goal - 24);
    belfry(&t, p);
    trim(&t, goal - 20);

    clock_machines_attach(&tower->machines, &level->workshop.movers);
    level->spawn = (Vec2){ ((float)SPAWN_COL + 0.5f) * (float)TILE_SIZE, FLOOR_Y };
    level->goal_col = goal;
    level->goal_row = BELFRY_ROW;
}

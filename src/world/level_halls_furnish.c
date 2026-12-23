/*
 * level_halls_furnish.c - The finished floor of the Snow Queen's Halls dressed as a palace (see level_halls.h): the polished floor, what stands at each set piece of the plan, the mirrors (true and false),
 * the hazards, the snow-fairies, the Sunlight Hand Mirror on its cushion and the queen's creatures. Each kind of thing draws from a random stream of its own.
 */
#include "world/level_halls.h"

#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"

#define MIRROR_STREAM   0x4A11C001u
#define FALSE_STREAM    0x4A11C002u
#define LITTER_STREAM   0x4A11C003u
#define STATUE_STREAM   0x4A11C004u
#define SPIKE_STREAM    0x4A11C005u
#define ICICLE_STREAM   0x4A11C006u
#define SWEEP_STREAM    0x4A11C007u
#define BEAM_STREAM     0x4A11C008u
#define PRISM_STREAM    0x4A11C009u
#define MACHINE_STREAM  0x4A11C00Au

#define PANEL_ROWS      5           /* a sliding panel shuts this many rows: no jump clears them */
#define PANEL_TALL_PX   70.0f       /* the mirror on it, as drawn */
#define FIRST_COL       14          /* nothing but litter and mirrors before this column */
#define STREW_COLS      8192        /* as long as a level may be (level_params.c) */

static float middle_of(int col)
{
    return (float)(col * TILE_SIZE) + (float)TILE_SIZE / 2.0f;
}

static float edge_of(int col)
{
    return (float)(col * TILE_SIZE);
}

static float top_of(int row)
{
    return (float)(row * TILE_SIZE);
}

static HallsProp *put(Level *level, HallsPropKind kind, float x, float y)
{
    return halls_props_add(&level->halls.props, kind, x, y);
}

static bool is_floor(TileType tile)
{
    return tile == TILE_GROUND || tile == TILE_ICE || tile == TILE_THIN_ICE;
}

/* The row of the floor's surface in `col`, or -1 over a drop. */
static int surface_of(const TileMap *map, int col)
{
    int row = map->rows - 1;
    while (row >= 0 && is_floor(tilemap_get(map, col, row))) {
        row--;
    }
    return row == map->rows - 1 ? -1 : row + 1;
}

/* `cols` columns of level floor from `col`, each with `air` rows of nothing over it; the floor's row in `row`. */
static bool flat(const TileMap *map, int col, int cols, int air, int *row)
{
    const int first = surface_of(map, col);
    if (first < air) {
        return false;
    }
    for (int c = col; c < col + cols; c++) {
        if (surface_of(map, c) != first) {
            return false;
        }
        for (int r = first - air; r < first; r++) {
            if (tilemap_get(map, c, r) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *row = first;
    return true;
}

/* True when `col` .. `col + cols` keeps `margin` columns off every set piece of the plan (the stairs and the terrace aside: they are only floor). */
static bool off_the_parts(const HallsLayout *layout, int col, int cols, int margin)
{
    for (int i = 0; i < layout->part_count; i++) {
        const HallsPart *part = &layout->parts[i];
        if (part->kind != HPART_STAIRS && part->kind != HPART_DOORS && col < part->col + part->cols + margin && col + cols > part->col - margin) {
            return false;
        }
    }
    return true;
}

static void polish(TileMap *map)
{
    for (int col = 0; col < map->cols; col++) {
        const int row = surface_of(map, col);
        if (row >= 0 && tilemap_get(map, col, row) == TILE_GROUND) {
            tilemap_set(map, col, row, TILE_ICE);
        }
    }
}

static void coin_row(Level *level, int first_col, int count, int row)
{
    for (int i = 0; i < count; i++) {
        (void)put(level, QPROP_COIN, middle_of(first_col + i), top_of(row));
    }
}

/* (The set pieces are dressed before anything is strewn, so there is always room for them.) */
static int socket_add(Level *level, float x, float y, HallsOpens opens)
{
    Halls *halls = &level->halls;
    const HallsProp *prop = put(level, QPROP_SOCKET, x, y);
    halls->sockets[halls->socket_count] = (HallsSocket){ .prop = prop != NULL ? (int)(prop - halls->props.items) : 0, .opens = opens, .bridge = -1, .bridge2 = -1, .panel = -1 };
    return halls->socket_count++;
}

/* A rider of a moving platform: the prop goes where the mover goes (game_halls.c). */
static void link(Level *level, HallsProp *prop)
{
    Halls *halls = &level->halls;
    if (prop != NULL && halls->link_count < MAX_HALLS_LINKS) {
        halls->links[halls->link_count++] = (HallsLink){ (int)(prop - halls->props.items), movers_count(&level->workshop.movers) - 1 };
    }
}

/* A platform or lift that goes between two top-left corners, `width` wide, drawn as `kind`. */
static HallsProp *mover_piece(Level *level, MoverKind how, HallsPropKind kind, Vec2 from, Vec2 to, float width, float phase)
{
    const bool added = movers_add(&level->workshop.movers, how, from, to, width, phase);
    HallsProp *prop = added ? put(level, kind, from.x + width / 2.0f, from.y) : NULL;       /* (game_halls_chandeliers.c puts it where the mover is, every tick) */
    if (prop != NULL) {
        prop->w = width;
        link(level, prop);
    }
    return prop;
}

/* One span of a bridge of light over `cols` columns at `row`: dark until its socket is lit. Its prop's index, or -1. */
static int bridge_span(Level *level, int col, int row, int cols)
{
    HallsProp *prop = put(level, QPROP_BRIDGE, edge_of(col) + (float)(cols * TILE_SIZE) / 2.0f, top_of(row));
    if (prop != NULL) {
        prop->w = (float)(cols * TILE_SIZE);
    }
    return prop != NULL ? (int)(prop - level->halls.props.items) : -1;
}

static void bridge_socket(Level *level, float x, float y, int col, int row, int cols, int col2, int row2, int cols2)
{
    HallsSocket *socket = &level->halls.sockets[socket_add(level, x, y, HOPEN_BRIDGE)];
    socket->col = col;
    socket->row = row;
    socket->cols = cols;
    socket->col2 = col2;
    socket->row2 = row2;
    socket->cols2 = cols2;
    socket->bridge = bridge_span(level, col, row, cols);
    socket->bridge2 = bridge_span(level, col2, row2, cols2);
}

/* The grand staircases' balustrades. */
static void dress_stairs(Level *level, const HallsPart *part)
{
    const float base = top_of(part->row);
    HallsProp *up = put(level, QPROP_BALUSTRADE, edge_of(part->col), base);
    HallsProp *landing = put(level, QPROP_BALUSTRADE, edge_of(part->col + 2), top_of(part->row - 2));
    HallsProp *down = put(level, QPROP_BALUSTRADE, edge_of(part->col + part->cols - 3), base);
    if (up != NULL && landing != NULL && down != NULL) {
        up->w = up->h = down->w = down->h = 2.0f * (float)TILE_SIZE;
        up->variant = BALUSTRADE_RUN_UP;
        down->variant = BALUSTRADE_RUN_DOWN;
        landing->variant = BALUSTRADE_RUN_LEVEL;
        landing->w = (float)((part->cols - 5) * TILE_SIZE);
        landing->h = 0.0f;
    }
    (void)put(level, QPROP_CANDELABRA, middle_of(part->col - 1), base);
    (void)put(level, QPROP_CANDELABRA, middle_of(part->col + part->cols), base);
}

/* A passage with a sliding mirror panel across it (two columns, from the floor to a lintel of mirrored ice that runs up to the roof) and the lever that holds it open. */
static void dress_panel(Level *level, const HallsPart *part, Rng *rng)
{
    Halls *halls = &level->halls;
    const int col = part->col + 7;
    const int top = part->row - PANEL_ROWS;
    for (int c = col; c < col + 2; c++) {
        for (int r = 0; r < top; r++) {
            tilemap_set(&level->map, c, r, TILE_BRICK);
        }
    }
    const int i = portcullises_count(&halls->bars);
    (void)portcullises_add(&halls->bars, col, top, PANEL_ROWS, rng_float(rng, 0.0f, PORTCULLIS_OPEN_TIME - 1.0f));     /* (three in the stage: there is room) */
    halls->bars.items[i].cols = 2;
    if (level->lantern.mirror) {                                                    /* once he has the mirror, a socket before a panel holds it aside */
        halls->sockets[socket_add(level, middle_of(part->col + 2), top_of(part->row), HOPEN_GATE)].panel = i;
    }
    const Rect box = portcullis_lever_rect(&halls->bars.items[i]);
    HallsProp *panel = put(level, QPROP_SLIDING_PANEL, edge_of(col + 1), top_of(part->row));
    HallsProp *lever = put(level, QPROP_LEVER, box.x + box.w / 2.0f, box.y + box.h);
    if (panel != NULL && lever != NULL) {
        panel->h = PANEL_TALL_PX;                       /* its top rail lies just under the lintel */
        halls->panels[halls->panel_count++] = (HallsPanel){ (int)(panel - halls->props.items), (int)(lever - halls->props.items) };
    }
}

/*
 * A coin room over a flat stretch, sealed: in by the mirror on the floor, out by the mirror inside. The first stands open; the second is the hidden one, whose mirror on the floor appears only when
 * every snow-fairy is free.
 */
static void dress_coin_room(Level *level, const HallsPart *part, bool hidden)
{
    TileMap *map = &level->map;          /* (the coin rooms stand over the plain floor: every terrace of the plan comes after them) */
    const int first = part->col + 2, last = part->col + 15;
    for (int col = first; col <= last; col++) {
        tilemap_set(map, col, HALLS_LOFT_ROOF_ROW, TILE_BRICK);
        tilemap_set(map, col, HALLS_LOFT_FLOOR_ROW, TILE_BRICK);
    }
    for (int row = HALLS_LOFT_ROOF_ROW + 1; row < HALLS_LOFT_FLOOR_ROW; row++) {
        tilemap_set(map, first, row, TILE_BRICK);
        tilemap_set(map, last, row, TILE_BRICK);
    }
    const Vec2 in = { middle_of(part->col + 9), top_of(part->row) };
    const Vec2 arrive = { middle_of(part->col + 4), top_of(HALLS_LOFT_FLOOR_ROW) };
    const Vec2 back = { middle_of(part->col + 12), top_of(HALLS_LOFT_FLOOR_ROW) };
    const Vec2 out = { middle_of(part->col + 13), top_of(part->row) };
    coin_row(level, part->col + 6, 5, HALLS_LOFT_FLOOR_ROW);
    coin_row(level, part->col + 5, 7, HALLS_LOFT_FLOOR_ROW - 2);
    (void)put(level, QPROP_WARP_FRAME, back.x, back.y);
    (void)put(level, QPROP_CANDELABRA, middle_of(part->col + 3), top_of(HALLS_LOFT_FLOOR_ROW));
    (void)warps_add(&level->workshop.warps, back, out, true);
    if (hidden) {
        level->halls.loft_in = in;
        level->halls.loft_out = arrive;
        return;
    }
    (void)put(level, QPROP_WARP_FRAME, in.x, in.y);
    (void)warps_add(&level->workshop.warps, in, arrive, true);
}

/* The alcove at the end of the Hall of Mirrors: the Sunlight Hand Mirror on its cushion before a tall true glass, and the first prism socket, whose bridge of light goes up to coins. */
static void dress_alcove(Level *level, const HallsPart *part)
{
    const float floor = top_of(part->row);
    const int at = part->col + 5;
    (void)put(level, QPROP_MIRROR, middle_of(at), floor);
    (void)put(level, QPROP_CANDELABRA, middle_of(at - 3), floor);
    (void)put(level, QPROP_CANDELABRA, middle_of(at + 3), floor);
    fire_lantern_pickup_set(&level->lantern, (Vec2){ middle_of(at), floor });
    level->lantern.mirror = true;
    bridge_socket(level, middle_of(part->col + 10), floor, part->col + 12, part->row - 2, 2, part->col + 14, part->row - 4, 5);
    coin_row(level, part->col + 14, 5, part->row - 4);
    coin_row(level, part->col + 15, 3, part->row - 6);
    for (int r = part->row - 5; r < part->row; r++) {                   /* a ladder to a little balcony: the high coins are had without the bridge of light too */
        tilemap_set(&level->map, part->col + 19, r, TILE_LADDER);
    }
    for (int c = 20; c < 22; c++) {
        tilemap_set(&level->map, part->col + c, part->row - 4, TILE_SHELF);
    }
}

/* The chandelier that carries him over a chasm: a deck that swings from one bank to the other. */
static void dress_chasm(Level *level, const HallsPart *part, Rng *rng)
{
    const float left = edge_of(part->col) + 8.0f;
    const float right = edge_of(part->col + part->cols) - 8.0f - HALLS_CHANDELIER_W;
    const float y = top_of(part->row) - HALLS_CHANDELIER_DECK_UP;
    HallsProp *prop = mover_piece(level, MOVER_CATWALK, QPROP_CHANDELIER, (Vec2){ left, y }, (Vec2){ right, y }, HALLS_CHANDELIER_W, rng_float(rng, 0.0f, MOVER_CATWALK_PERIOD));
    if (prop != NULL) {
        prop->anchor = (left + right + HALLS_CHANDELIER_W) / 2.0f;
    }
    coin_row(level, part->col + 3, 3, part->row - 4);
}

/*
 * The Frozen Conservatory, the optional way: a glasshouse over the hall. A prism socket hidden up on a shelf, when a beam strikes it, lays two steps of light up to its floor; its far end is open and
 * drops him back to the hall. A ladder stands at its door for who has not found the way of light. Ice sculptures, frozen roses, shining beams, coins and two of the snow-fairies.
 */
static void dress_conservatory(Level *level, const HallsPart *part, int *fairies)
{
    TileMap *map = &level->map;
    const float floor = top_of(HALLS_LOFT_FLOOR_ROW);
    for (int c = 0; c < 2; c++) {
        tilemap_set(map, part->col + c, part->row - 3, TILE_SHELF);
    }
    bridge_socket(level, edge_of(part->col + 1), top_of(part->row - 3), part->col + 3, part->row - 2, 2, part->col + 6, part->row - 4, 2);
    for (int r = HALLS_LOFT_FLOOR_ROW - 1; r < part->row; r++) {       /* (a tile above the floor it leads to) */
        tilemap_set(map, part->col + HALLS_GLASS_FROM_COL - 2, r, TILE_LADDER);
    }
    for (int col = part->col + HALLS_GLASS_FROM_COL - 1; col < part->col + HALLS_GLASS_TO_COL; col++) {
        tilemap_set(map, col, HALLS_LOFT_FLOOR_ROW, TILE_BRICK);
        if (col > part->col + HALLS_GLASS_FROM_COL - 1) {
            tilemap_set(map, col, HALLS_LOFT_ROOF_ROW, TILE_BRICK);
        }
    }
    (void)put(level, QPROP_SWAN, middle_of(part->col + 14), floor);
    (void)put(level, QPROP_ANGEL, middle_of(part->col + 27), floor);
    (void)put(level, QPROP_ROSES, middle_of(part->col + 32), floor);
    (void)put(level, QPROP_ROSES, middle_of(part->col + 40), floor);
    (void)put(level, QPROP_CANDELABRA, middle_of(part->col + 11), floor);
    (void)put(level, QPROP_CANDELABRA, middle_of(part->col + 42), floor);
    coin_row(level, part->col + 19, 4, HALLS_LOFT_FLOOR_ROW - 1);
    coin_row(level, part->col + 30, 6, HALLS_LOFT_FLOOR_ROW - 3);
    (void)villagers_add(&level->villagers, (Vec2){ middle_of(part->col + 23), floor }, (*fairies)++);
    (void)villagers_add(&level->villagers, (Vec2){ middle_of(part->col + 37), floor }, (*fairies)++);
    Halls *halls = &level->halls;
    for (int i = 0; i < 4 && halls->beam_count < MAX_HALLS_BEAMS; i++) {
        const float angle = i % 2 ? 1.1f : 2.0f, from = top_of(HALLS_LOFT_ROOF_ROW + 1) + HALLS_BEAM_LOFT_HANG_PX;
        halls->beams[halls->beam_count++] = (HallsBeam){ edge_of(part->col + 12 + i * 9), from, angle, (int)((floor - from) / sinf(angle)), false, 0.0f };
    }
}

/* A glass lift up to a balcony of mirrored ice with coins and a snow-fairy on it. */
static void dress_lift(Level *level, const HallsPart *part, Rng *rng, int *fairies)
{
    const int top = part->row - 4;
    for (int c = 6; c < 12; c++) {
        tilemap_set(&level->map, part->col + c, top, TILE_SHELF);
    }
    (void)mover_piece(level, MOVER_LIFT, QPROP_LIFT, (Vec2){ edge_of(part->col + 4), top_of(part->row) - MOVER_THICK }, (Vec2){ edge_of(part->col + 4), top_of(top) }, 2.0f * (float)TILE_SIZE,
                      rng_float(rng, 0.0f, MOVER_LIFT_PERIOD));
    coin_row(level, part->col + 7, 4, top - 1);
    (void)villagers_add(&level->villagers, (Vec2){ middle_of(part->col + 11), top_of(top) }, (*fairies)++);
}

/* Two floating crystal platforms that rise and fall, one a half turn behind the other, over a drop. */
static void dress_platforms(Level *level, const HallsPart *part, Rng *rng)
{
    const float phase = rng_float(rng, 0.0f, MOVER_LIFT_PERIOD);
    for (int i = 0; i < 2; i++) {
        const float x = edge_of(part->col + 1 + 3 * i);
        (void)mover_piece(level, MOVER_LIFT, QPROP_PLATFORM, (Vec2){ x, top_of(part->row) + 12.0f }, (Vec2){ x, top_of(part->row) - 16.0f }, 2.0f * (float)TILE_SIZE, phase + (float)i * MOVER_LIFT_PERIOD / 2.0f);
    }
}

/* The throne-room's doors at the end of the terrace, candelabras, and two courtiers already bowing beside them. */
static void dress_doors(Level *level, uint32_t seed)
{
    const int row = level->goal_row;
    const int at = level->goal_col - 4;
    (void)put(level, QPROP_THRONE_DOORS, middle_of(at), top_of(row));
    (void)put(level, QPROP_CANDELABRA, middle_of(at - 4), top_of(row));
    (void)put(level, QPROP_CANDELABRA, middle_of(at + 3), top_of(row));
    (void)put(level, QPROP_MIRROR, middle_of(at - 8), top_of(row));           /* the last glass of the palace: it shatters with the rest */
    (void)put(level, QPROP_MIRROR, middle_of(at - 16), top_of(row));
    CourtierField *court = &level->halls.courtiers;
    for (int i = 0; i < 2; i++) {
        const int col = i == 0 ? at - 5 : at - 12;
        const int before = courtiers_count(court);
        if (courtiers_add(court, (Vec2){ middle_of(col), top_of(row) }, FACING_RIGHT, seed + (uint32_t)i)) {
            court->items[before].curtain = true;
        }
    }
}

static void dress_parts(Level *level, uint32_t seed)
{
    Halls *halls = &level->halls;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ MACHINE_STREAM));
    int rooms = 0, fairies = 0, panels = 0;
    for (int i = 0; i < halls->layout.part_count; i++) {
        const HallsPart *part = &halls->layout.parts[i];
        switch (part->kind) {
        case HPART_STAIRS:
            dress_stairs(level, part);
            (void)villagers_add(&level->villagers, (Vec2){ middle_of(part->col + 7), top_of(part->row - 2) }, fairies++);
            break;
        case HPART_PANEL:
            dress_panel(level, part, &rng);
            if (panels++ == 0) {                                /* one snow-fairy waits past the first panel */
                (void)villagers_add(&level->villagers, (Vec2){ middle_of(part->col + 11), top_of(part->row) }, fairies++);
            }
            break;
        case HPART_COIN_ROOM:
            dress_coin_room(level, part, rooms++ > 0);
            break;
        case HPART_ALCOVE:
            dress_alcove(level, part);
            break;
        case HPART_CHASM:
            dress_chasm(level, part, &rng);
            break;
        case HPART_CONSERVATORY:
            dress_conservatory(level, part, &fairies);
            break;
        case HPART_LIFT:
            dress_lift(level, part, &rng, &fairies);
            break;
        case HPART_PLATFORMS:
            dress_platforms(level, part, &rng);
            break;
        case HPART_CLIMB: {
            HallsProp *rail = put(level, QPROP_BALUSTRADE, edge_of(part->col), top_of(part->row));
            if (rail != NULL) {
                rail->w = rail->h = (float)TILE_SIZE;
                rail->variant = BALUSTRADE_RUN_UP;
            }
            break;
        }
        default:
            break;
        }
    }
}

/* ---- What is strewn along the way ---------------------------------------------------- */

typedef struct Strew {
    Level *level;
    bool used[STREW_COLS];     /* a hazard or a statue stands there: no other */
    int last;                       /* the last column anything is strewn in */
} Strew;

static bool free_cols(const Strew *strew, int col, int cols)
{
    for (int c = col; c < col + cols; c++) {
        if (c < 0 || c >= STREW_COLS || strew->used[c]) {
            return false;
        }
    }
    return true;
}

static void take(Strew *strew, int col, int cols)
{
    for (int c = col; c < col + cols; c++) {
        if (c >= 0 && c < STREW_COLS) {
            strew->used[c] = true;
        }
    }
}

/* Is there a mirror, true or false, within `px` of `x`? */
static bool mirror_near(const Level *level, float x, float px)
{
    for (int i = 0; i < MAX_HALLS_PROPS; i++) {
        const HallsProp *p = &level->halls.props.items[i];
        if (p->active && (p->kind == QPROP_MIRROR || p->kind == QPROP_MIRROR_DOOR || p->kind == QPROP_MIRROR_LEDGE || p->kind == QPROP_THRONE_DOORS) && fabsf(p->x - x) < px) {
            return true;
        }
    }
    return false;
}

/* The true mirrors: on flat floor, thickest in the Hall of Mirrors, where every other one has a real ledge of coins before it (and its reflection shows it sharp). */
static void strew_mirrors(Strew *strew, uint32_t seed)
{
    Level *level = strew->level;
    const HallsLayout *layout = &level->halls.layout;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ MIRROR_STREAM));
    int hung = 0;
    for (int col = 8; col + 4 < strew->last;) {
        const bool hall = halls_zone_at(col, level->map.cols) == HALLS_ZONE_MIRRORS;
        int row;
        if (!flat(&level->map, col, 4, 6, &row) || !off_the_parts(layout, col, 4, 1) || mirror_near(level, edge_of(col + 2), 70.0f)) {
            col++;
            continue;
        }
        (void)put(level, QPROP_MIRROR, edge_of(col + 2), top_of(row));
        if (hall && ++hung % 2 == 1) {
            for (int c = col + 1; c < col + 3; c++) {
                tilemap_set(&level->map, c, row - 3, TILE_SHELF);
            }
            coin_row(level, col + 1, 2, row - 3);
        }
        col += 4 + rng_range(&rng, HALLS_MIRROR_GAP_MIN, HALLS_MIRROR_GAP_MAX) * (hall ? 1 : 2);
    }
}

/* The false ones: a doorway painted behind a block that bars the way, a ledge painted over a drop. */
static void strew_false_mirrors(Strew *strew, uint32_t seed)
{
    Level *level = strew->level;
    const TileMap *map = &level->map;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ FALSE_STREAM));
    for (int col = 10; col + 4 < strew->last; col++) {
        const HallsZone zone = halls_zone_at(col, level->map.cols);
        const int before = surface_of(map, col - 1);
        if ((zone != HALLS_ZONE_MIRRORS && zone != HALLS_ZONE_GALLERY) || before < 1 || !off_the_parts(&level->halls.layout, col - 2, 6, 0) ||
            tilemap_get(map, col - 1, before - 1) != TILE_EMPTY) {
            continue;
        }
        const bool pit = surface_of(map, col) < 0;
        const TileType block = tilemap_get(map, col, before - 1);
        if ((!pit && block != TILE_BRICK && block != TILE_PRESENT) || !rng_percent(&rng, HALLS_FALSE_PERCENT)) {
            continue;
        }
        const float x = pit ? edge_of(col + 1) : middle_of(col);
        if (!mirror_near(level, x, 70.0f)) {
            (void)put(level, pit ? QPROP_MIRROR_LEDGE : QPROP_MIRROR_DOOR, x, top_of(before));
        }
    }
}

/* One hazard kind along `zone_from` onward: its gap, the flat floor and the air it wants. Returns the column it may go at and takes it, or -1 to try the next. */
static bool room_for(Strew *strew, int col, int cols, int air, int *row)
{
    return flat(&strew->level->map, col, cols, air, row) && off_the_parts(&strew->level->halls.layout, col, cols, 2) && free_cols(strew, col, cols);
}

static void strew_sweeps(Strew *strew, uint32_t seed)
{
    Level *level = strew->level;
    Halls *halls = &level->halls;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ SWEEP_STREAM));
    for (int col = halls->gallery_col + 4; col + HALLS_SWEEP_COLS < strew->last && halls->sweep_count < MAX_HALLS_SWEEPS;) {
        int row;
        if (!room_for(strew, col, HALLS_SWEEP_COLS, 6, &row)) {
            col++;
            continue;
        }
        HallsProp *p = put(level, QPROP_CHANDELIER, edge_of(col) + (float)(HALLS_SWEEP_COLS * TILE_SIZE) / 2.0f, top_of(row) - HALLS_SWEEP_DECK_UP);
        if (p != NULL) {
            p->w = HALLS_CHANDELIER_W;
            p->anchor = p->x;
            p->variant = 1;                                     /* a low one: it sweeps the way */
            halls->sweeps[halls->sweep_count++] = (HallsSweep){ (int)(p - halls->props.items), rng_float(&rng, 0.0f, HALLS_SWEEP_PERIOD) };
        }
        take(strew, col, HALLS_SWEEP_COLS);
        col += HALLS_SWEEP_COLS + rng_range(&rng, HALLS_SWEEP_GAP_MIN, HALLS_SWEEP_GAP_MAX);
    }
}

static void strew_statues(Strew *strew, uint32_t seed)
{
    static const HallsPropKind k_statue[3] = { QPROP_SWAN, QPROP_ANGEL, QPROP_ROSES };
    Level *level = strew->level;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ STATUE_STREAM));
    for (int col = 24; col + 3 < strew->last;) {
        int row;
        if (!room_for(strew, col, 3, 3, &row)) {
            col++;
            continue;
        }
        (void)put(level, k_statue[rng_range(&rng, 0, 2)], middle_of(col + 1), top_of(row));
        take(strew, col, 3);
        col += 3 + rng_range(&rng, HALLS_STATUE_GAP_MIN, HALLS_STATUE_GAP_MAX);
    }
}

static void strew_spikes(Strew *strew, uint32_t seed)
{
    Level *level = strew->level;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ SPIKE_STREAM));
    for (int col = level->halls.mirrors_col; col + 5 < strew->last;) {
        int row;
        if (!room_for(strew, col, 5, 4, &row)) {
            col++;
            continue;
        }
        (void)put(level, QPROP_SPIKES, middle_of(col + 2), top_of(row));
        take(strew, col, 5);
        col += 5 + rng_range(&rng, HALLS_SPIKE_GAP_MIN, HALLS_SPIKE_GAP_MAX);
    }
}

static void strew_icicles(Strew *strew, uint32_t seed)
{
    Level *level = strew->level;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ ICICLE_STREAM));
    for (int col = level->halls.gallery_col; col + 5 < strew->last;) {
        int row;
        if (!room_for(strew, col, 5, 6, &row)) {
            col++;
            continue;
        }
        (void)put(level, QPROP_ICICLES, middle_of(col + 2), top_of(row) - HALLS_ICICLES_UP);
        take(strew, col, 5);
        col += 5 + rng_range(&rng, HALLS_ICICLE_GAP_MIN, HALLS_ICICLE_GAP_MAX);
    }
}

/* The prism beams from the vault: straight down onto the floor; most pulse, the rest only shine. */
static void strew_beams(Strew *strew, uint32_t seed)
{
    Level *level = strew->level;
    Halls *halls = &level->halls;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ BEAM_STREAM));
    for (int col = halls->mirrors_col + 6; col + 5 < strew->last && halls->beam_count < MAX_HALLS_BEAMS;) {
        int row;
        if (!room_for(strew, col, 3, 6, &row) || surface_of(&level->map, col + 1) != row) {
            col++;
            continue;
        }
        const float x = middle_of(col + 1);
        int open = row - 1;
        while (open > 0 && tilemap_get(&level->map, col + 1, open - 1) == TILE_EMPTY) {
            open--;
        }
        const float from = top_of(open) + HALLS_BEAM_HANG_PX;
        const bool pulsing = rng_percent(&rng, HALLS_PULSE_PERCENT);
        halls->beams[halls->beam_count++] = (HallsBeam){ x, from, 1.5707963f, (int)(top_of(row) - from), pulsing, rng_float(&rng, 0.0f, HALLS_BEAM_ON_TIME + HALLS_BEAM_OFF_TIME) };
        take(strew, col, 3);
        col += 3 + rng_range(&rng, HALLS_BEAM_GAP_MIN, HALLS_BEAM_GAP_MAX);
    }
}

static void strew_litter(Strew *strew, uint32_t seed)
{
    static const HallsPropKind k_litter[8] = { QPROP_PETALS, QPROP_PETALS, QPROP_SHARDS, QPROP_MASK, QPROP_FAN, QPROP_GLOVE, QPROP_CANDELABRA, QPROP_CANDELABRA };
    Level *level = strew->level;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ LITTER_STREAM));
    for (int col = 6; col < strew->last; col += rng_range(&rng, HALLS_LITTER_GAP_MIN, HALLS_LITTER_GAP_MAX)) {
        int row;
        if (flat(&level->map, col, 1, 2, &row) && free_cols(strew, col, 1) && off_the_parts(&level->halls.layout, col, 1, 0)) {
            (void)put(level, k_litter[rng_range(&rng, 0, 7)], middle_of(col), top_of(row));
        }
    }
}

/* ---- The queen's creatures ----------------------------------------------------------- */

static void place_prisms(Level *level, uint32_t seed, int first, int last)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ PRISM_STREAM));
    for (int col = first; col < last;) {
        int row;
        if (!flat(&level->map, col, 3, 6, &row)) {
            col++;
            continue;
        }
        (void)prism_sprites_add(&level->halls.prisms, (Vec2){ middle_of(col + 1), top_of(row) - PRISM_HOVER_UP_PX }, rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT);     /* (a full field takes no more) */
        col += rng_range(&rng, HALLS_PRISM_GAP_MIN, HALLS_PRISM_GAP_MAX);
    }
}

/* Takes the creatures out of x0..x1 (px). The courtiers already bowing at the doors stay. */
static void clear_creatures_between(Halls *halls, float x0, float x1)
{
    for (int i = 0; i < MAX_COURTIERS; i++) {
        Courtier *c = &halls->courtiers.items[i];
        const float x = c->body.pos.x + c->body.size.x / 2.0f;
        c->active = c->active && (c->curtain || x < x0 || x > x1);
    }
    for (int i = 0; i < MAX_GLASS_SENTINELS; i++) {
        GlassSentinel *g = &halls->sentinels.items[i];
        const float x = g->body.pos.x + g->body.size.x / 2.0f;
        g->active = g->active && (x < x0 || x > x1);
    }
    for (int i = 0; i < MAX_PRISM_SPRITES; i++) {
        PrismSprite *s = &halls->prisms.items[i];
        const float x = s->anchor.x;
        s->active = s->active && (x < x0 || x > x1);
    }
}

static void place_creatures(Level *level, uint32_t seed)
{
    Halls *halls = &level->halls;
    const int last = level->goal_col - 16;
    (void)courtiers_place(&halls->courtiers, &level->map, seed, 20, last, 100);
    place_prisms(level, seed, halls->mirrors_col + 8, last);
    (void)glass_sentinels_place(&halls->sentinels, &level->map, seed, halls->gallery_col, last, 100);
    for (int i = 0; i < halls->layout.part_count; i++) {
        const HallsPart *part = &halls->layout.parts[i];
        if (part->kind == HPART_STAIRS || part->kind == HPART_DOORS) {
            continue;
        }
        const int cols = part->kind == HPART_CONSERVATORY ? 9 : part->cols;       /* (the hall under the glasshouse keeps its court) */
        const int margin = part->kind == HPART_ALCOVE || part->kind == HPART_PANEL || part->kind == HPART_COIN_ROOM ? 6 : 5;
        clear_creatures_between(halls, edge_of(part->col - margin), edge_of(part->col + cols + margin));
    }
    clear_creatures_between(halls, edge_of(level->goal_col - 24), edge_of(level->map.cols));      /* the throne terrace is the attendants' alone */
}

void carve_halls(Level *level, const LevelParams *p, uint32_t seed)
{
    Halls *halls = &level->halls;
    halls->present = true;
    halls->mirrors_col = (int)((float)p->length_cols * HALLS_MIRRORS_FROM_SHARE);
    halls->gallery_col = (int)((float)p->length_cols * HALLS_GALLERY_FROM_SHARE);
    halls->atrium_col = (int)((float)p->length_cols * HALLS_ATRIUM_FROM_SHARE);
    polish(&level->map);
    dress_parts(level, seed);
    dress_doors(level, seed);
    Strew strew = { .level = level, .last = level->goal_col - 14 };
    take(&strew, 0, FIRST_COL);
    strew_mirrors(&strew, seed);
    strew_false_mirrors(&strew, seed);
    strew_sweeps(&strew, seed);
    strew_statues(&strew, seed);
    strew_spikes(&strew, seed);
    strew_icicles(&strew, seed);
    strew_beams(&strew, seed);
    strew_litter(&strew, seed);
    place_creatures(level, seed);
    (void)movers_clear_paths(&level->workshop.movers, &level->map);
}

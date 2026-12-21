/*
 * level_wreck.c - What makes a level the Icebound Wreck (see level_wreck.h).
 */
#include "world/level_wreck.h"

#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"
#include "world/level_builder.h"
#include "world/mover.h"

/* How much of its plain weight each hazard keeps in each part of the wreck, in percent: the bay is open ice with water gaps, floes and cargo; the deck has hatches, cargo and rails and no steps (it is
 * one level, glazed and listing); the rigging likewise with more rails; the stern is one level too (the deck has to stay a ship deck for the painter). A pit on a deck is a hatch (onto a plate below), on the bay's ice a gap of water. */
static const int k_zone_percent[WRECK_ZONE_COUNT][HAZARD_KIND_COUNT] = {
    /*                         pit  step block bar  field thin crevasse */
    [WRECK_ZONE_BAY]      = { 70,  0,   90,   40,  0,    0,   110 },
    [WRECK_ZONE_DECK]     = { 65,  0,   150,  100, 0,    0,   0 },
    [WRECK_ZONE_RIGGING]  = { 70,  0,   110,  120, 0,    0,   0 },
    [WRECK_ZONE_STERN]    = { 55,  0,  140,  90,  0,    0,   0 },
    [WRECK_ZONE_EXIT]     = { 0,   0,   0,    0,   0,    0,   0 },
};

WreckZone wreck_zone_at(int col, int length_cols)
{
    if (col >= length_cols - WRECK_EXIT_COLS) {
        return WRECK_ZONE_EXIT;
    }
    const float share = (float)col / (float)length_cols;
    if (share < WRECK_DECK_FROM_SHARE) {
        return WRECK_ZONE_BAY;
    }
    if (share < WRECK_RIGGING_FROM_SHARE) {
        return WRECK_ZONE_DECK;
    }
    return share < WRECK_STERN_FROM_SHARE ? WRECK_ZONE_RIGGING : WRECK_ZONE_STERN;
}

int wreck_scale_weight(const Builder *b, HazardKind kind, int base)
{
    return base * k_zone_percent[wreck_zone_at(b->col, b->params->length_cols)][kind] / 100;
}

/* ---- The parts laid in once -------------------------------------------------- */

bool wreck_gangway_due(const Builder *b, const WreckLayout *layout, int limit)
{
    return layout->gangway_first == 0 && (float)b->col / (float)b->params->length_cols >= WRECK_DECK_FROM_SHARE &&
           b->col + WRECK_DECK_ELEVATION * WRECK_GANGWAY_STEP_COLS + b->params->flat_min_cols <= limit;
}

void wreck_emit_gangway(Builder *b, WreckLayout *layout)
{
    layout->gangway_first = b->col;
    for (int i = 0; i < WRECK_DECK_ELEVATION; i++) {
        b->elevation++;
        emit_flat(b, WRECK_GANGWAY_STEP_COLS, false);
    }
    layout->deck_first = b->col;
}

bool wreck_hold_due(const Builder *b, const WreckLayout *layout, int limit)
{
    return layout->deck_first > 0 && layout->hold_first == 0 && (float)b->col / (float)b->params->length_cols >= WRECK_HOLD_FROM_SHARE &&
           b->col + WRECK_LID_ELEVATION * WRECK_GANGWAY_STEP_COLS + WRECK_HOLD_COLS + b->params->flat_min_cols <= limit;
}

/* The lid's own row: the surface of the rigging's deck. */
static int lid_row(void)
{
    return BASE_SURFACE_ROW - WRECK_LID_ELEVATION;
}

/* One hatch in the lid at `col0`: four columns open, a pool of two under them with a plate at each side, a rope net up from the left plate to the deck. */
static void carve_hatch(Builder *b, int col0)
{
    for (int dc = 0; dc < WRECK_HATCH_COLS; dc++) {
        tilemap_set(b->map, col0 + dc, lid_row(), TILE_EMPTY);
    }
    for (int dc = (WRECK_HATCH_COLS - WRECK_POOL_COLS) / 2; dc < (WRECK_HATCH_COLS + WRECK_POOL_COLS) / 2; dc++) {
        for (int row = BASE_SURFACE_ROW; row < LEVEL_ROWS; row++) {
            tilemap_set(b->map, col0 + dc, row, TILE_EMPTY);                // the pool: the water shows through the floor
        }
    }
    for (int row = lid_row() - 1; row < BASE_SURFACE_ROW; row++) {
        tilemap_set(b->map, col0, row, TILE_LADDER);
    }
}

void wreck_emit_hold(Builder *b, WreckLayout *layout)
{
    while (b->elevation < WRECK_LID_ELEVATION) {                        /* a ramp up to the lid's height */
        b->elevation++;
        emit_flat(b, WRECK_GANGWAY_STEP_COLS, false);
    }
    const int first = b->col;
    layout->hold_first = first;
    layout->hold_last = first + WRECK_HOLD_COLS - 1;
    for (int c = 0; c < WRECK_HOLD_COLS; c++) {
        tilemap_set(b->map, first + c, lid_row(), TILE_GROUND);         // the lid
        for (int row = BASE_SURFACE_ROW; row < LEVEL_ROWS; row++) {
            tilemap_set(b->map, first + c, row, TILE_GROUND);           // the hold's floor
        }
    }
    int pos = 0;
    layout->hold_spans = 0;
    int span = WRECK_HOLD_EDGE_COLS + rng_range(&b->rng, WRECK_HOLD_SPAN_MIN_COLS, WRECK_HOLD_SPAN_MAX_COLS);
    for (;;) {
        if (pos + span + WRECK_HATCH_COLS + WRECK_HOLD_SPAN_MIN_COLS > WRECK_HOLD_COLS - WRECK_HOLD_EDGE_COLS || layout->hold_spans >= MAX_WRECK_SPANS - 1) {
            span = WRECK_HOLD_COLS - pos;                               // the last stretch runs on to the end
            layout->span_first[layout->hold_spans] = first + pos;
            layout->span_cols[layout->hold_spans++] = span;
            break;
        }
        layout->span_first[layout->hold_spans] = first + pos;
        layout->span_cols[layout->hold_spans++] = span;
        carve_hatch(b, first + pos + span);
        pos += span + WRECK_HATCH_COLS;
        span = rng_range(&b->rng, WRECK_HOLD_SPAN_MIN_COLS, WRECK_HOLD_SPAN_MAX_COLS);
    }
    b->col += WRECK_HOLD_COLS;
}

void wreck_emit_exit(Builder *b, WreckLayout *layout)
{
    layout->exit_first = b->col;
}

/* ---- Gaps: floes, hatches ------------------------------------------------------ */

static void record_gap(WreckLayout *layout, int first_col, int cols, int row, bool floes, bool hatch)
{
    if (layout->gap_count < MAX_WRECK_GAPS) {
        layout->gaps[layout->gap_count++] = (WreckGap){ first_col, cols, row, floes, hatch };
    }
}

void wreck_emit_floes(Builder *b, int cols)
{
    record_gap(&b->wreck_layout, b->col, cols, surface_row(b), true, false);
    const int kind = rng_range(&b->rng, 0, 99);
    if (kind < 40) {                                                    /* ice floes */
        emit_slabs(b, cols, TILE_ICE, WRECK_PLATE_COLS, WRECK_PLATE_GAP_MIN_COLS, WRECK_PLATE_GAP_MAX_COLS, LIST_JUMP_LOSS_COLS);
    } else if (kind < 75) {                                             /* cracked plates: they go WRECK_CRACK_SECONDS after the first step */
        emit_slabs(b, cols, TILE_THIN_ICE, WRECK_PLATE_COLS, WRECK_PLATE_GAP_MIN_COLS, WRECK_PLATE_GAP_MAX_COLS, LIST_JUMP_LOSS_COLS);
    } else {                                                            /* floating barrels: planks he can jump up through and stand on */
        emit_slabs(b, cols, TILE_SHELF, WRECK_PLATE_COLS, WRECK_PLATE_GAP_MIN_COLS, WRECK_PLATE_GAP_MAX_COLS, LIST_JUMP_LOSS_COLS);
    }
}

void wreck_emit_hatch(Builder *b, int cols)
{
    record_gap(&b->wreck_layout, b->col, cols, surface_row(b), false, true);
    for (int dc = 0; dc < cols; dc++) {
        for (int row = BASE_SURFACE_ROW; row < LEVEL_ROWS; row++) {
            tilemap_set(b->map, b->col + dc, row, TILE_GROUND);         // the plate it opens onto
        }
    }
    for (int row = surface_row(b) - 1; row < BASE_SURFACE_ROW; row++) {
        tilemap_set(b->map, b->col, row, TILE_LADDER);                  // a rope net up
    }
}

/* ---- What is laid on the finished floor ------------------------------------------ */

/* The deck's glaze: the top of every column outside the hold's lid turns to slick ice (the bay, the deck, the stern); the lid and the hold stay dry wood. */
static void freeze_decks(Level *level)
{
    TileMap *map = &level->map;
    const WreckLayout *lay = &level->wreck.layout;
    for (int col = 0; col < map->cols; col++) {
        if (col >= lay->hold_first && col <= lay->hold_last) {
            continue;
        }
        for (int row = 0; row < map->rows; row++) {
            if (tilemap_is_solid(map, col, row)) {
                if (tilemap_get(map, col, row) == TILE_GROUND) {
                    tilemap_set(map, col, row, TILE_ICE);
                }
                break;
            }
        }
    }
}

typedef struct Scatter {
    WreckPropKind kind;
    int gap_min;
    int gap_max;
} Scatter;

/* The scenery along the whole wreck: the ground detail and what marks the way, by how often each turns up. */
static const Scatter k_scatter[] = {
    { WPROP_COINS, 14, 28 }, { WPROP_GOBLET, 30, 54 }, { WPROP_CUTLASS, 20, 38 }, { WPROP_PISTOL, 34, 58 }, { WPROP_SAIL, 24, 44 }, { WPROP_ROPE, 12, 24 },
    { WPROP_CASK, 16, 30 }, { WPROP_MAP, 40, 70 }, { WPROP_CHEST, 36, 64 }, { WPROP_FLAG, 40, 66 }, { WPROP_LANTERN, 22, 36 }, { WPROP_BELL, 52, 84 }, { WPROP_CANNON, 44, 74 },
};

static void lay_props(Level *level, uint32_t seed)
{
    Wreck *wreck = &level->wreck;
    const WreckLayout *lay = &wreck->layout;
    const int first = SPAWN_COL + WRECK_PROP_FIRST_COLS;
    const int last = lay->exit_first - 2;
    for (int i = 0; i < (int)(sizeof k_scatter / sizeof k_scatter[0]); i++) {
        (void)wreck_props_scatter(&wreck->props, &level->map, seed, k_scatter[i].kind, first, last, k_scatter[i].gap_min, k_scatter[i].gap_max);
    }
}

/* The ship's wheel at the end of the deck, with the Ghost Bow standing on its pedestal beside it: the nearest flat floor before the rigging. */
static void lay_wheel(Level *level)
{
    WreckLayout *lay = &level->wreck.layout;
    for (int col = lay->hold_first - WRECK_BOW_FROM_END_COLS; col > lay->deck_first + 4; col--) {
        int row;
        if (bone_walk_spot(&level->map, col, 4, &row)) {
            lay->wheel_col = col;
            const Vec2 base = { ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) };
            fire_lantern_pickup_set(&level->lantern, base);
            level->lantern.bow = true;
            (void)wreck_props_add(&level->wreck.props, WPROP_WHEEL, base.x - (float)(2 * TILE_SIZE), base.y, 0);     /* beside the pedestal, not behind the bow */
            return;
        }
    }
}

/* Rope nets up to yardarms, and hoists (a cargo crate on a chain) up to them: on flat floor over the rigging and the stern, WRECK_RIGGING_GAP_MIN_COLS..MAX apart. */
static void lay_rigging(Level *level, uint32_t seed)
{
    TileMap *map = &level->map;
    Wreck *wreck = &level->wreck;
    const WreckLayout *lay = &wreck->layout;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0x817617CBu));
    int col = lay->deck_first + 20;
    int made = 0;
    while (col < lay->exit_first - 14 && made < MAX_WRECK_NETS) {
        const bool hoist = rng_percent(&rng, 35);
        const int rows = hoist ? MOVER_LIFT_ROWS : rng_range(&rng, WRECK_NET_ROWS_MIN, WRECK_NET_ROWS_MAX);
        const int len = rng_range(&rng, WRECK_YARDARM_COLS_MIN, WRECK_YARDARM_COLS_MAX);
        const int lead = hoist ? MOVER_LIFT_COLS : 1;
        bool brick;
        const int surface = bone_top_row(map, col, &brick);
        bool good = surface >= rows + 3 && !brick;
        for (int dc = -1; dc <= lead + len + 1 && good; dc++) {
            good = bone_top_row(map, col + dc, &brick) == surface && !brick;
            for (int up = 1; up <= rows + 2 && good; up++) {
                good = tilemap_get(map, col + dc, surface - up) == TILE_EMPTY;
            }
        }
        if (!good) {
            col++;
            continue;
        }
        const int top = surface - rows;
        for (int dc = 0; dc < len; dc++) {                              /* the yardarm: planks, and a brick cap at its far end (the stalactites hang from it) */
            tilemap_set(map, col + lead + dc, top, dc >= len - 2 ? TILE_BRICK : TILE_SHELF);
        }
        if (hoist) {
            const float x = (float)(col * TILE_SIZE);
            (void)movers_add(&level->workshop.movers, MOVER_LIFT, (Vec2){ x, (float)(surface * TILE_SIZE) - MOVER_THICK - (float)WRECK_HOIST_BODY_PX }, (Vec2){ x, (float)(top * TILE_SIZE) },     /* (rests with its crate's bottom ON the floor) */
                             (float)(MOVER_LIFT_COLS * TILE_SIZE), rng_float(&rng, 0.0f, MOVER_LIFT_PERIOD));
        } else {
            for (int row = top - 1; row < surface; row++) {
                tilemap_set(map, col, row, TILE_LADDER);
            }
        }
        tilemap_set(map, col + lead + len / 2, top - 1, TILE_PRESENT);          /* a treasure chest on the yardarm */
        made++;
        col += lead + len + rng_range(&rng, WRECK_RIGGING_GAP_MIN_COLS, WRECK_RIGGING_GAP_MAX_COLS);
    }
}

/* The Flooded Hold: the deckhands in cargo nets in five of its crawl spaces, a crab or two among the cargo, gold on the floor of the rest. */
static void lay_hold(Level *level, uint32_t seed)
{
    const WreckLayout *lay = &level->wreck.layout;
    if (lay->hold_spans <= 0) {
        return;
    }
    const float floor_y = (float)(BASE_SURFACE_ROW * TILE_SIZE);
    for (int i = 0; i < WRECK_DECKHANDS; i++) {                         /* five of the stretches, as far apart as there are stretches */
        const int span = i * lay->hold_spans / WRECK_DECKHANDS;
        const float x = ((float)lay->span_first[span] + (float)lay->span_cols[span] / 2.0f) * (float)TILE_SIZE;
        (void)villagers_add(&level->villagers, (Vec2){ x, floor_y }, i);
    }
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0xF100DED5u));
    for (int span = 0; span < lay->hold_spans; span++) {
        const float x0 = (float)lay->span_first[span] * (float)TILE_SIZE;
        const float width = (float)lay->span_cols[span] * (float)TILE_SIZE;
        if (rng_percent(&rng, 60) && lay->span_cols[span] >= 8) {       /* a crab among the cargo (the crawl space is too low to jump: it is punched) */
            (void)scuttlers_add(&level->wreck.scuttlers, (Vec2){ x0 + width * 0.75f, floor_y }, rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT, rng_hash(seed + (uint32_t)span));
        }
        (void)wreck_props_add(&level->wreck.props, WPROP_COINS, x0 + width * 0.3f, floor_y, rng_range(&rng, 0, WRECK_PROP_VARIANTS - 1));
        (void)wreck_props_add(&level->wreck.props, WPROP_CASK, x0 + width * 0.55f, floor_y, rng_range(&rng, 0, WRECK_PROP_VARIANTS - 1));
    }
}

/* Treasure chests (gift boxes) in the iced corners: where the floor steps up to a wall on its left, a box in the corner, WRECK_CHEST_GAP_MIN_COLS..MAX apart. */
static void lay_chests(Level *level, uint32_t seed)
{
    TileMap *map = &level->map;
    const WreckLayout *lay = &level->wreck.layout;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0xC4E57F00u));
    int col = lay->deck_first + 6;
    while (col < lay->exit_first - 6) {
        bool brick;
        const int here = bone_top_row(map, col, &brick);
        const int wall = bone_top_row(map, col - 1, &brick);
        if (here > 0 && wall >= 0 && here - wall >= 1 && here - wall <= 2 && tilemap_get(map, col, here - 1) == TILE_EMPTY && tilemap_get(map, col, here - 2) == TILE_EMPTY) {
            tilemap_set(map, col, here - 1, TILE_PRESENT);
            col += rng_range(&rng, WRECK_CHEST_GAP_MIN_COLS, WRECK_CHEST_GAP_MAX_COLS);
            continue;
        }
        col++;
    }
}

/* The catwalk over a hatch of the lid: a swinging boom that carries him across (he may also jump it, or drop through: an extra, never the only way). */
static void lay_booms(Level *level, uint32_t seed)
{
    const WreckLayout *lay = &level->wreck.layout;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0xB00AA511u));
    for (int i = 0; i < lay->gap_count; i++) {
        const WreckGap *gap = &lay->gaps[i];
        if (gap->hatch && gap->cols > MOVER_CATWALK_COLS && rng_percent(&rng, WRECK_BOOM_PERCENT)) {     /* (inside the hatch's own columns: a moving platform never overlaps the floor) */
            const float top = (float)(gap->surface_row * TILE_SIZE);
            const float from = (float)(gap->first_col * TILE_SIZE);
            const float to = (float)((gap->first_col + gap->cols) * TILE_SIZE - MOVER_CATWALK_COLS * TILE_SIZE);
            (void)movers_add(&level->workshop.movers, MOVER_CATWALK, (Vec2){ from, top }, (Vec2){ to, top }, (float)(MOVER_CATWALK_COLS * TILE_SIZE), rng_float(&rng, 0.0f, MOVER_CATWALK_PERIOD));
        }
    }
}

/* No creature near the bow's pedestal: a gunner or a crab beside it hides it, and it must be seen (the user missed the first pickup). */
static void clear_around_bow(Wreck *wreck)
{
    const float lo = (float)((wreck->layout.wheel_col - WRECK_BOW_CLEAR_COLS) * TILE_SIZE);
    const float hi = (float)((wreck->layout.wheel_col + WRECK_BOW_CLEAR_COLS + 1) * TILE_SIZE);
    for (int i = 0; i < MAX_SCUTTLERS; i++) {
        Scuttler *c = &wreck->scuttlers.items[i];
        c->active = c->active && !(c->body.pos.x >= lo && c->body.pos.x < hi);
    }
    for (int i = 0; i < MAX_PARROTS; i++) {
        Parrot *c = &wreck->parrots.items[i];
        c->active = c->active && !(c->body.pos.x >= lo && c->body.pos.x < hi);
    }
    for (int i = 0; i < MAX_CANNONEERS; i++) {
        Cannoneer *c = &wreck->cannoneers.items[i];
        c->active = c->active && !(c->body.pos.x >= lo && c->body.pos.x < hi);
    }
}

void carve_wreck(Level *level, const LevelParams *p, uint32_t seed)
{
    Wreck *wreck = &level->wreck;
    WreckLayout *layout = &wreck->layout;
    TileMap *map = &level->map;
    wreck->present = true;
    layout->stern_first = layout->hold_last > 0 ? layout->hold_last + 1 : (int)((float)p->length_cols * WRECK_STERN_FROM_SHARE);
    freeze_decks(level);
    listing_init(&wreck->listing, rng_hash(seed ^ 0x115713D3u));
    barrels_init(&wreck->barrels, seed);
    lay_wheel(level);
    const int deck_end = layout->hold_first > 0 ? layout->hold_first - 1 : layout->exit_first;
    (void)listing_add_zone(&wreck->listing, layout->deck_first, deck_end);                              /* the list: the deck... */
    (void)barrels_add_zone(&wreck->barrels, layout->deck_first + 6, deck_end);                          /* ...the cargo that rolls down it... */
    if (layout->stern_first < layout->exit_first) {
        (void)listing_add_zone(&wreck->listing, layout->stern_first, layout->exit_first);               /* ...and the stern's. */
        (void)barrels_add_zone(&wreck->barrels, layout->stern_first + 4, mini(layout->stern_first + WRECK_STERN_BARREL_COLS, layout->exit_first - 8));
    }
    lay_rigging(level, seed);
    lay_booms(level, seed);
    lay_chests(level, seed);
    lay_hold(level, seed);
    (void)warps_place(&level->workshop.warps, map, seed, layout->deck_first + 6, layout->exit_first - WRECK_WARP_END_COLS, layout->exit_first - 12, NULL, NULL);
    lay_props(level, seed);
    /* The creatures: along the whole wreck, one call each (their crowd thickens along it). */
    (void)scuttlers_place(&wreck->scuttlers, map, seed, SPAWN_COL + SCUTTLER_START_MARGIN_COLS, layout->exit_first - SCUTTLER_END_MARGIN_COLS, 100);
    (void)cannoneers_place(&wreck->cannoneers, map, seed, layout->deck_first + 8, layout->exit_first - CANNONEER_END_MARGIN_COLS, 100);
    (void)parrots_place(&wreck->parrots, map, seed, layout->deck_first + 4, layout->exit_first - PARROT_END_MARGIN_COLS, 100);
    clear_around_bow(wreck);
    (void)icicles_place(&wreck->icicles, map, seed, layout->deck_first, layout->exit_first - 4);
    (void)spikes_place(&level->spikes, map, seed, SPAWN_COL + WRECK_SPIKE_START_COLS, layout->exit_first - 6, NULL);
    (void)movers_clear_paths(&level->workshop.movers, map);               /* a moving platform never overlaps anything: the last word */
}

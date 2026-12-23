/*
 * level_hazards.[ch] - The ground hazards (pits, steps, blocks, bars) and the
 *   flat stretches between them, with the floating bricks and presents on the
 *   long ones.
 */
#include "world/level_hazards.h"

#include "core/config.h"
#include "core/mathutil.h"
#include "world/level_falls.h"
#include "world/level_halls.h"
#include "world/level_fort.h"
#include "world/level_mine.h"
#include "world/level_pass.h"
#include "world/level_stables.h"
#include "world/level_village.h"
#include "world/level_workshop.h"
#include "world/level_wreck.h"

/* Floating bricks sit 3 tiles above the ground: a standing Bernie walks under
 * them and a jump reaches them. They stay this many tiles clear of both ends
 * of a flat stretch, so no jump that starts or lands at a hazard can bump
 * one. */
#define OVERHEAD_ROWS_ABOVE 3

#define OVERHEAD_MARGIN     6

#define OVERHEAD_MIN_COLS   2

#define OVERHEAD_MAX_COLS   5

#define OVERHEAD_PRESENT_PERCENT 50

/* A bar leaves exactly one tile of headroom: enough to duck under, too low to
 * walk under. */
#define BAR_ROWS_ABOVE      2

/* Floating bricks, with at least one present among them to bump open. */
static void place_overhead(Builder *b, int first_col, int count)
{
    const int row = surface_row(b) - OVERHEAD_ROWS_ABOVE;
    bool has_present = false;

    for (int i = 0; i < count; i++) {
        const bool present = rng_percent(&b->rng, OVERHEAD_PRESENT_PERCENT) ||
                             (i == count - 1 && !has_present);
        tilemap_set(b->map, first_col + i, row,
                    present ? TILE_PRESENT : TILE_BRICK);
        has_present = has_present || present;
    }
}

void emit_flat(Builder *b, int count, bool allow_overhead)
{
    const int first = b->col;

    for (int i = 0; i < count; i++) {
        put_ground_column(b, first + i);
    }
    if (allow_overhead && count >= 2 * OVERHEAD_MARGIN + OVERHEAD_MIN_COLS &&
        rng_percent(&b->rng, b->params->overhead_percent)) {
        const int most = count - 2 * OVERHEAD_MARGIN;
        const int n = rng_range(&b->rng, OVERHEAD_MIN_COLS,
                                mini(most, OVERHEAD_MAX_COLS));
        place_overhead(b, first + rng_range(&b->rng, OVERHEAD_MARGIN,
                                            count - OVERHEAD_MARGIN - n), n);
    }
    b->col += count;
}

/* How far a step up or down may go from the current elevation. */
static int step_up_limit(const Builder *b)
{
    return mini(b->params->step_max_rows,
                   b->params->max_elevation_rows - b->elevation);
}

static int step_down_limit(const Builder *b)
{
    return b->params->step_max_rows > 0 ? b->elevation : 0;
}

static int hazard_weight(const Builder *b, HazardKind kind)
{
    const LevelParams *p = b->params;

    const int weights[HAZARD_KIND_COUNT] = {
        /* Pits only on the base floor: that is where the pit's dark backdrop is. */
        [HAZARD_PIT] = b->elevation == 0 || p->theme == LEVEL_THEME_WRECK || p->theme == LEVEL_THEME_FORT || p->theme == LEVEL_THEME_FALLS ? p->pit_weight : 0,   /* (a deck's pit is a hatch onto a plate; a fort's, a gap between towers) */
        [HAZARD_STEP] = step_up_limit(b) > 0 || step_down_limit(b) > 0 ? p->step_weight : 0,
        [HAZARD_BLOCK] = p->block_weight,
        [HAZARD_BAR] = p->bar_weight,
        [HAZARD_LAVA_FIELD] = b->elevation == 0 ? p->lava_field_weight : 0,
        [HAZARD_THIN_ICE] = b->elevation == 0 || p->theme == LEVEL_THEME_FALLS ? p->thin_ice_weight : 0,
        [HAZARD_CREVASSE] = b->elevation == 0 || p->theme == LEVEL_THEME_FORT || p->theme == LEVEL_THEME_FALLS ? p->crevasse_weight : 0,
    };
    return kind >= 0 && kind < HAZARD_KIND_COUNT
        ? (p->theme == LEVEL_THEME_VILLAGE ? village_scale_weight(b, kind, weights[kind])
            : (p->theme == LEVEL_THEME_WORKSHOP ? workshop_scale_weight(b, kind, weights[kind])
            : (p->theme == LEVEL_THEME_PASS ? pass_scale_weight(b, kind, weights[kind])
            : (p->theme == LEVEL_THEME_WRECK ? wreck_scale_weight(b, kind, weights[kind])
            : (p->theme == LEVEL_THEME_FALLS ? falls_scale_weight(b, kind, weights[kind])
            : (p->theme == LEVEL_THEME_FORT ? fort_scale_weight(b, kind, weights[kind])
            : (p->theme == LEVEL_THEME_STABLES ? stables_scale_weight(b, kind, weights[kind])
            : (p->theme == LEVEL_THEME_HALLS ? halls_scale_weight(b, kind, weights[kind])
            : (p->theme == LEVEL_THEME_MINE ? mine_scale_weight(b, kind, weights[kind]) : weights[kind]))))))))) : 0;
}

static HazardKind pick_hazard_kind(Builder *b)
{
    int total = 0;
    for (int kind = 0; kind < HAZARD_KIND_COUNT; kind++) {
        total += hazard_weight(b, (HazardKind)kind);
    }
    if (total == 0) {
        return HAZARD_NONE;
    }

    /* The kind whose weight the roll falls in; the last one takes what is left (roll < total). */
    int roll = rng_range(&b->rng, 0, total - 1);
    int kind = 0;
    while (kind < HAZARD_KIND_COUNT - 1) {
        roll -= hazard_weight(b, (HazardKind)kind);
        if (roll < 0) {
            break;
        }
        kind++;
    }
    return (HazardKind)kind;
}

Hazard plan_hazard(Builder *b)
{
    const LevelParams *p = b->params;
    Hazard h = { pick_hazard_kind(b), 0, 0, 0, TILE_EMPTY };

    switch (h.kind) {
    case HAZARD_PIT:
        h.cols = rng_range(&b->rng, p->pit_min_cols, p->pit_max_cols);
        if (p->theme == LEVEL_THEME_WRECK && b->elevation > 0) {
            h.cols = mini(h.cols, WRECK_HATCH_COLS);        /* a hatch in a deck, not a gap */
        }
        break;
    case HAZARD_STEP: {
        const int up = step_up_limit(b);
        const int down = step_down_limit(b);
        const bool go_up = up > 0 && (down == 0 || rng_percent(&b->rng, 50));
        h.delta = go_up ? rng_range(&b->rng, 1, up)
                        : -rng_range(&b->rng, 1, down);
        break;
    }
    case HAZARD_BLOCK:
        h.cols = rng_range(&b->rng, 1, p->block_max_cols);
        h.rows = rng_range(&b->rng, 1, p->block_max_rows);
        h.tile = rng_percent(&b->rng, p->block_present_percent) ? TILE_PRESENT
                                                                : TILE_BRICK;
        break;
    case HAZARD_BAR:
        h.cols = rng_range(&b->rng, p->bar_min_cols, p->bar_max_cols);
        h.tile = TILE_BRICK;
        break;
    case HAZARD_LAVA_FIELD:
        h.cols = rng_range(&b->rng, p->lava_field_min_cols, p->lava_field_max_cols);
        break;
    case HAZARD_THIN_ICE:
        h.rows = rng_range(&b->rng, LAKE_THIN_PATCHES_MIN, LAKE_THIN_PATCHES_MAX);     /* a field: this many patches with a rib between each two */
        h.cols = h.rows * LAKE_THIN_PATCH_COLS + (h.rows - 1) * LAKE_THIN_RIB_COLS;
        break;
    case HAZARD_CREVASSE:
        h.cols = p->theme == LEVEL_THEME_WRECK ? rng_range(&b->rng, WRECK_FLOE_MIN_COLS, WRECK_FLOE_MAX_COLS)
               : (p->theme == LEVEL_THEME_FORT ? rng_range(&b->rng, FORT_MOAT_MIN_COLS, FORT_MOAT_MAX_COLS)
                                               : (p->theme == LEVEL_THEME_FALLS ? rng_range(&b->rng, FALLS_GAP_MIN_COLS, FALLS_GAP_MAX_COLS)
                                                                                : rng_range(&b->rng, PASS_CREVASSE_MIN_COLS, PASS_CREVASSE_MAX_COLS)));
        break;
    default:
        break;
    }
    return h;
}

/*
 * The cave's wide pit over `cols` columns: nothing but lava, with brick stones LAVA_STONE_COLS wide (a double, never a single) standing
 * LAVA_STONE_RISE_ROWS above the floor (clear of the lava, not half sunk in it). They are laid from the near bank, each after a random gap
 * of `lava_gap_min_cols`..`lava_gap_max_cols` (never under two columns: a double too), until what is left to the far bank is a jump he can
 * make. The last stone either touches the far bank or leaves at least two columns before it, never one. Every stone is a brick: the way
 * across never depends on a present that a fireball or a fist could break, so the field carries no presents.
 */
static void emit_lava_field(Builder *b, int cols)
{
    const LevelParams *p = b->params;
    const int row = surface_row(b) - LAVA_STONE_RISE_ROWS;
    int pos = 0;                                    /* the first column not yet crossed */
    while (cols - pos > p->lava_gap_max_cols) {
        const int room = cols - pos - LAVA_STONE_COLS;      /* the widest gap that still leaves the stone before the far bank */
        const int widest = mini(p->lava_gap_max_cols, room);
        int gap = rng_range(&b->rng, p->lava_gap_min_cols, widest);
        if (room - gap == 1) {                      /* it would leave a single column to the bank: widen it, or narrow it at the widest */
            gap += gap < widest ? 1 : -1;
        }
        for (int i = 0; i < LAVA_STONE_COLS; i++) {
            tilemap_set(b->map, b->col + pos + gap + i, row, TILE_BRICK);
        }
        pos += gap + LAVA_STONE_COLS;
    }
}

void emit_hazard(Builder *b, const Hazard *h)
{
    switch (h->kind) {
    case HAZARD_PIT:
    default:                                /* (HAZARD_NONE builds nothing either) */
        if (b->params->theme == LEVEL_THEME_WRECK && b->elevation > 0 && h->kind == HAZARD_PIT) {
            wreck_emit_hatch(b, h->cols);   /* a hatch in a deck: a plate below, a net up */
        }
        break;                              /* the floor simply stops */
    case HAZARD_LAVA_FIELD:
        emit_lava_field(b, h->cols);
        break;
    case HAZARD_THIN_ICE:                   /* the floor goes on, but thin: both its rows are ice that will break */
        for (int i = 0; i < h->cols; i++) {
            const bool rib = i % (LAKE_THIN_PATCH_COLS + LAKE_THIN_RIB_COLS) >= LAKE_THIN_PATCH_COLS;   /* between two patches: ice that holds */
            for (int row = surface_row(b); row < LEVEL_ROWS; row++) {
                tilemap_set(b->map, b->col + i, row, rib ? TILE_GROUND : TILE_THIN_ICE);
            }
        }
        break;
    case HAZARD_CREVASSE:
        if (b->params->theme == LEVEL_THEME_WRECK) {
            wreck_emit_floes(b, h->cols);   /* water crossed on floes, cracked plates or floating barrels */
        } else if (b->params->theme == LEVEL_THEME_FORT) {
            fort_emit_moat(b, h->cols);     /* a moat crossed on floes, crumbling ledges, a drawbridge or a sliding ice block */
        } else if (b->params->theme == LEVEL_THEME_FALLS) {
            falls_emit_gap(b, h->cols);     /* the rapids: ice slabs, cracked plates or snow bridges */
        } else {
            pass_emit_crevasse(b, h->cols);
        }
        break;
    case HAZARD_STEP:
        b->elevation += h->delta;           /* the floor changes from here on */
        break;
    case HAZARD_BLOCK:
    case HAZARD_BAR:
        for (int i = 0; i < h->cols; i++) {
            put_ground_column(b, b->col + i);
            const int rows = h->kind == HAZARD_BAR ? 1 : h->rows;
            const int top = h->kind == HAZARD_BAR
                ? surface_row(b) - BAR_ROWS_ABOVE
                : surface_row(b) - h->rows;
            for (int r = 0; r < rows; r++) {
                tilemap_set(b->map, b->col + i, top + r, h->tile);
            }
        }
        break;
    }
    b->col += h->cols;
}

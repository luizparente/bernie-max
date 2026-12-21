/*
 * test_fort.c - The Snow Fort (world/level_fort.h, fort.h): its level as a whole (parts in order, what is placed, the same every time, no stage chains to it) and its machines: the
 * drawbridges and lever boxes, the portcullises, the catapults, the pups' cells; each as a unit and in the running game (blows, shoves, sounds, effects).
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "player/player_shield.h"
#include "presentation/fx.h"
#include "presentation/fx_fort_works.h"
#include "sound/sfx.h"
#include "world/carry.h"
#include "world/catapult.h"
#include "world/drawbridge.h"
#include "world/game.h"
#include "world/game_catapults.h"
#include "world/game_fort.h"
#include "npc/bone_ground.h"
#include "world/level_builder.h"
#include "world/fort_props.h"
#include "world/levelgen.h"
#include "world/portcullis.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480
#define SHIFT ((uint32_t)(BUTTON_FIRE | BUTTON_SNOW))   /* Shift: snow and fire at once; it raises the Holly Shield (Ctrl and Alt are fire and punch: they punch) */
#define FLOOR_ROW (SCREEN_H / TILE_SIZE - 2)
#define FLOOR_Y ((float)(FLOOR_ROW * TILE_SIZE))

typedef struct Rig {
    Game game;
    Sfx sfx;
    Fx fx;
    Input input;
    int heard[SOUND_COUNT];
} Rig;

static const Stage *fort_stage(void)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, "snow-fort"));
}

static void rig_tick(Rig *rig, uint32_t buttons)
{
    input_update(&rig->input, buttons);
    game_update(&rig->game, &rig->input);
    sfx_update(&rig->sfx, &rig->game);
    fx_update(&rig->fx, &rig->game);
    for (int i = 0; i < rig->sfx.count; i++) {
        rig->heard[rig->sfx.events[i].sound]++;
    }
}

static void rig_ticks(Rig *rig, uint32_t buttons, int count)
{
    for (int i = 0; i < count; i++) {
        rig_tick(rig, buttons);
    }
}

/* The generated fort with a flat stone floor and none of its creatures or machines: what is under test is what the test adds. */
static void rig_init(Rig *rig)
{
    memset(rig, 0, sizeof *rig);
    CHECK(game_init_stage(&rig->game, VIEW_W, fort_stage(), 21u));
    Game *game = &rig->game;
    sfx_init(&rig->sfx, 1);
    fx_init(&rig->fx, VIEW_W, 3u);
    for (int col = 0; col < game->map.cols; col++) {
        for (int row = 0; row < game->map.rows; row++) {
            tilemap_set(&game->map, col, row, row == FLOOR_ROW ? TILE_GROUND : (row > FLOOR_ROW ? TILE_GROUND : TILE_EMPTY));
        }
    }
    snowlings_clear(&game->fort.snowlings);
    kite_scouts_clear(&game->fort.kites);
    ice_knights_clear(&game->fort.knights);
    icicles_clear(&game->fort.icicles);
    drawbridges_clear(&game->fort.bridges);
    portcullises_clear(&game->fort.gates);
    catapults_clear(&game->fort.catapults);
    movers_clear(&game->workshop.movers);
    spikes_clear(&game->spikes);
    memset(&game->villagers, 0, sizeof game->villagers);
    game->lantern_item.active = false;
    game->boomerang_item.active = false;
    game->claire.present = false;
    game->thin_ice.count = 0;
    player_init(&game->player, (Vec2){ 400.0f, FLOOR_Y });
    game->camera.x = 200.0f;
    rig_ticks(rig, 0, 30);
    CHECK(game->player.on_ground);
    game->player.facing = FACING_RIGHT;
}

/* ---- The level --------------------------------------------------------------- */

static void test_the_stage_exists_and_only_reindeer_stables_leads_into_it(void)
{
    CHECK(fort_stage() != NULL && !fort_stage()->coming_soon);
    CHECK(fort_stage()->theme == LEVEL_THEME_FORT);
    StageList list = stage_list();
    for (int i = 0; i < list.count; i++) {
        const Stage *from = stage_at(&list, i);
        if (from->coming_soon) {
            continue;                                                           /* (no one can finish a stage that is not built, so nothing leads on from it) */
        }
        const bool leads_in = stage_next(&list, from) == fort_stage();
        CHECK(leads_in == (strcmp(from->key, "reindeer-stables") == 0));                          /* the user, 2026-12-20: hooked to the tail of Reindeer Stables, and only there */
    }
    const Stage *after = stage_next(&list, fort_stage());                                       /* the user, 2026-12-21: Arctic Falls is hooked to the tail of the fort */
    CHECK(after != NULL && strcmp(after->key, "arctic-falls") == 0);
}

static void test_every_level_has_its_parts_in_order_and_its_machines_and_pups(void)
{
    for (int d = 0; d < 3; d++) {
        for (uint32_t seed = 1; seed <= 12; seed++) {
            LevelParams params = level_params_for_theme(LEVEL_THEME_FORT, (float)d * 0.5f);
            Level level;
            CHECK(level_generate(&level, &params, seed));
            const FortLayout *lay = &level.fort.layout;
            CHECK(level.fort.present);
            CHECK(lay->courtyard_first > 0 && lay->stair_first > lay->courtyard_first);
            CHECK(lay->maze_first > lay->stair_first && lay->maze_last > lay->maze_first);
            CHECK(lay->battlement_first > lay->maze_last && lay->keep_first > lay->battlement_first && lay->exit_first >= lay->keep_first);
            CHECK(lay->shield_col > lay->courtyard_first && lay->shield_col < lay->stair_first);
            CHECK(level.lantern.active && level.lantern.shield);                    /* the Holly Shield waits on its rack */
            CHECK(lay->maze_spans >= 3 && lay->maze_spans <= MAX_FORT_SPANS);
            CHECK(villagers_count(&level.villagers) == FORT_PUPS);                  /* the five pups, one cell each, under the lid */
            CHECK(catapults_count(&level.fort.catapults) >= 3);
            CHECK(icicles_count(&level.fort.icicles) >= 3);
            CHECK(snowlings_count(&level.fort.snowlings) >= 20 && ice_knights_count(&level.fort.knights) >= 5 && kite_scouts_count(&level.fort.kites) >= 5);
            for (int i = 0; i < lay->gap_count; i++) {                                 /* every moat is crossed one way or another */
                const FortGap *gap = &lay->gaps[i];
                if (gap->kind == FORT_GAP_BRIDGE) {
                    CHECK(drawbridges_count(&level.fort.bridges) > 0);
                }
                CHECK(gap->cols >= 3);
            }
            level_free(&level);
        }
    }
}

static void test_the_machines_stand_where_they_can_work(void)
{
    int bridges = 0;
    int gates = 0;
    int terraces = 0;
    for (uint32_t seed = 1; seed <= 24; seed++) {
        LevelParams params = level_params_for_theme(LEVEL_THEME_FORT, 0.5f);
        Level level;
        CHECK(level_generate(&level, &params, seed));
        for (int i = 0; i < MAX_DRAWBRIDGES; i++) {
            const Drawbridge *b = &level.fort.bridges.items[i];
            if (!b->active) {
                continue;
            }
            bridges++;
            const Rect lever = drawbridge_lever_rect(b);
            CHECK(tilemap_is_solid(&level.map, (int)((lever.x + lever.w / 2.0f) / (float)TILE_SIZE), b->row));     /* the lever box stands on the near bank */
            CHECK(!tilemap_is_solid(&level.map, b->first_col, b->row) && !tilemap_is_solid(&level.map, b->first_col + b->cols - 1, b->row));   /* the gap is open... */
            CHECK(tilemap_is_solid(&level.map, b->first_col + b->cols, b->row) && b->cols * TILE_SIZE > 6 * TILE_SIZE);                       /* ...and more than he can jump */
        }
        for (int i = 0; i < MAX_PORTCULLISES; i++) {
            const Portcullis *g = &level.fort.gates.items[i];
            if (!g->active) {
                continue;
            }
            gates++;
            CHECK(g->col >= level.fort.layout.maze_first && g->col <= level.fort.layout.maze_last);
            for (int r = 0; r < g->rows; r++) {
                CHECK(tilemap_get(&level.map, g->col, g->top_row + r) == TILE_EMPTY);           /* open at the start: the bars are in the roof */
            }
            CHECK(tilemap_is_solid(&level.map, g->col, g->top_row - 1));                       /* the roof they hang from... */
            CHECK(tilemap_is_solid(&level.map, g->col, g->top_row + g->rows));                 /* ...and the floor they drop to */
        }
        for (int i = 0; i < MAX_CATAPULTS; i++) {
            const Catapult *c = &level.fort.catapults.items[i];
            if (!c->active) {
                continue;
            }
            terraces++;
            const int col = (int)(c->x / (float)TILE_SIZE);
            const int top = (int)(c->feet / (float)TILE_SIZE);
            CHECK(tilemap_get(&level.map, col, top) == TILE_BRICK);                             /* it stands on its block of brick */
            CHECK(!tilemap_is_solid(&level.map, col, top - 1));
            CHECK(c->x > (float)(level.fort.layout.battlement_first * TILE_SIZE));
        }
        level_free(&level);
    }
    CHECK(bridges >= 5 && gates >= 20 && terraces >= 80);
}

static void test_the_same_seed_makes_the_same_fort(void)
{
    LevelParams params = level_params_for_theme(LEVEL_THEME_FORT, 0.5f);
    Level a;
    Level b;
    CHECK(level_generate(&a, &params, 11u));
    CHECK(level_generate(&b, &params, 11u));
    int same = 1;
    for (int col = 0; col < a.map.cols; col++) {
        for (int row = 0; row < a.map.rows; row++) {
            same = same && tilemap_get(&a.map, col, row) == tilemap_get(&b.map, col, row);
        }
    }
    CHECK(same);
    CHECK(memcmp(&a.fort.layout, &b.fort.layout, sizeof a.fort.layout) == 0);
    CHECK(catapults_count(&a.fort.catapults) == catapults_count(&b.fort.catapults));
    level_free(&a);
    level_free(&b);
}

/* ---- The sliding ice block ---------------------------------------------------- */

/* A moat of `cols` columns across the floor with a sliding block on its rail as the generator lays it (level_fort.c `lay_moat_machines`), `phase` seconds into its cycle. */
static void lay_slider_moat(Rig *rig, int first_col, int cols, float phase)
{
    Game *game = &rig->game;
    for (int c = first_col; c < first_col + cols; c++) {
        tilemap_set(&game->map, c, FLOOR_ROW, TILE_EMPTY);
        tilemap_set(&game->map, c, FLOOR_ROW + 1, TILE_EMPTY);
    }
    const float top = (float)(FLOOR_ROW * TILE_SIZE);
    CHECK(movers_add(&game->workshop.movers, MOVER_CATWALK, (Vec2){ (float)(first_col * TILE_SIZE), top },
                     (Vec2){ (float)((first_col + cols - FORT_SLIDER_COLS) * TILE_SIZE), top }, (float)(FORT_SLIDER_COLS * TILE_SIZE), phase));
}

/* What a patient player does: walk to the brink, wait for the block to come in, step on, ride, step off at the far bank. */
static uint32_t slider_buttons(const Rig *rig, int first_col, int cols)
{
    const Game *game = &rig->game;
    const Mover *block = &game->workshop.movers.items[0];
    const float centre = game->player.body.pos.x + game->player.body.size.x / 2.0f;
    const float right = game->player.body.pos.x + game->player.body.size.x;
    const float near_brink = (float)(first_col * TILE_SIZE);
    const float far_brink = (float)((first_col + cols) * TILE_SIZE);
    const float block_right = block->pos.x + block->width;
    if (centre < near_brink) {                                                  /* on the near bank */
        if (right < near_brink - 4.0f) {
            return BUTTON_RIGHT;                                                /* to the brink */
        }
        return block->pos.x <= near_brink + 2.0f && block_right >= near_brink + 24.0f ? BUTTON_RIGHT : 0u;       /* waits for the block to be in, then steps on */
    }
    if (centre < far_brink) {                                                   /* over the moat: on the block, riding */
        return block_right >= far_brink - 2.0f ? BUTTON_RIGHT : 0u;
    }
    return BUTTON_RIGHT;                                                        /* across: on */
}

static void test_a_sliding_block_carries_him_across_a_moat_he_cannot_jump_from_any_phase(void)
{
    for (int step = 0; step < 6; step++) {
        Rig rig;
        rig_init(&rig);
        Game *game = &rig.game;
        const int first = 30;
        const int cols = 9;
        lay_slider_moat(&rig, first, cols, (float)step * 1.1f);
        player_init(&game->player, (Vec2){ (float)((first - 6) * TILE_SIZE), FLOOR_Y });
        game->camera.x = (float)((first - 10) * TILE_SIZE);
        bool across = false;
        bool fell = false;
        for (int i = 0; i < 60 * 30 && !across && !fell; i++) {
            rig_tick(&rig, slider_buttons(&rig, first, cols));
            across = game->player.body.pos.x > (float)((first + cols + 2) * TILE_SIZE) && game->player.on_ground;
            fell = game->player.body.pos.y > FLOOR_Y + 40.0f || game->respawn_ticks > 0;
        }
        CHECK(across && !fell);
        game_free(game);
    }
    /* He cannot jump it: the plain run-and-jump across 9 columns lands in the moat (the bridge's and the block's moats are wider than a jump). */
    Rig rig;
    rig_init(&rig);
    lay_slider_moat(&rig, 30, 9, 0.0f);
    rig.game.workshop.movers.items[0].active = false;
    player_init(&rig.game.player, (Vec2){ (float)(24 * TILE_SIZE), FLOOR_Y });
    bool fell = false;
    for (int i = 0; i < 200 && !fell; i++) {
        rig_tick(&rig, (i % 40 < 20 ? BUTTON_RIGHT : BUTTON_RIGHT | BUTTON_JUMP));
        fell = rig.game.player.body.pos.y > FLOOR_Y + 40.0f || rig.game.respawn_ticks > 0;
    }
    CHECK(fell);
    game_free(&rig.game);
}

/* The user, 2026-12-20: "the moving platforms that help Bernie cross the pits are going into the floor". On every generated fort, at every moment of the block's cycle, no tile of its slab or its hanging body is solid
 * ground (it never enters a bank), and its slab's top is level with the floor on either side. */
static void test_a_sliding_block_never_touches_the_ground_in_any_phase(void)
{
    int blocks = 0;
    for (uint32_t seed = 1; seed <= 40; seed++) {
        LevelParams params = level_params_for_theme(LEVEL_THEME_FORT, (float)(seed % 3) * 0.5f);
        Level level;
        CHECK(level_generate(&level, &params, seed));
        for (int i = 0; i < MAX_MOVERS; i++) {
            Mover *block = &level.workshop.movers.items[i];
            if (!block->active) {
                continue;
            }
            blocks++;
            const int row = (int)(block->from.y / (float)TILE_SIZE);
            CHECK(tilemap_is_solid(&level.map, (int)(block->from.x / (float)TILE_SIZE) - 1, row));                      /* a bank before it... */
            CHECK(tilemap_is_solid(&level.map, (int)((block->to.x + block->width) / (float)TILE_SIZE), row));           /* ...and one after */
            CHECK(!tilemap_is_solid(&level.map, (int)(block->from.x / (float)TILE_SIZE), row));
            for (int tick = 0; tick < 60 * 16; tick++) {                                                                  /* two whole cycles at least */
                movers_update(&level.workshop.movers);
                const Rect whole = { block->pos.x, block->pos.y, block->width, MOVER_THICK + (float)FORT_SLIDER_BODY_PX };
                bool clear = true;
                for (int col = (int)(whole.x / (float)TILE_SIZE); col <= (int)((whole.x + whole.w - 0.01f) / (float)TILE_SIZE); col++) {
                    for (int r = (int)(whole.y / (float)TILE_SIZE); r <= (int)((whole.y + whole.h - 0.01f) / (float)TILE_SIZE); r++) {
                        clear = clear && !tilemap_is_solid(&level.map, col, r);
                    }
                }
                CHECK(clear);
            }
        }
        level_free(&level);
    }
    CHECK(blocks >= 20);                                                                                                  /* there were blocks to test */
}

/* ---- The hatches in the maze's lid -------------------------------------------- */

static float feet(const Game *game)
{
    return game->player.body.pos.y + game->player.body.size.y;
}

/* The real generated fort, with nothing in it but its ground, its lid and its hatches; he stands on the lid `before` columns before the first hatch. */
static int open_the_maze(Rig *rig, uint32_t seed, int before)
{
    static StageList list;
    list = stage_list();
    memset(rig, 0, sizeof *rig);
    CHECK(game_init_stage(&rig->game, VIEW_W, stage_at(&list, stage_find(&list, "snow-fort")), seed));
    Game *game = &rig->game;
    sfx_init(&rig->sfx, 1);
    fx_init(&rig->fx, VIEW_W, 3u);
    snowlings_clear(&game->fort.snowlings);
    kite_scouts_clear(&game->fort.kites);
    ice_knights_clear(&game->fort.knights);
    icicles_clear(&game->fort.icicles);
    catapults_clear(&game->fort.catapults);
    portcullises_clear(&game->fort.gates);
    spikes_clear(&game->spikes);
    game->claire.present = false;
    int col0 = -1;
    for (int g = 0; g < game->fort.layout.gap_count && col0 < 0; g++) {
        col0 = game->fort.layout.gaps[g].kind == FORT_GAP_HATCH ? game->fort.layout.gaps[g].first_col : -1;
    }
    CHECK(col0 > 0);
    const float lid_y = (float)((BASE_SURFACE_ROW - FORT_LID_ELEVATION) * TILE_SIZE);
    player_init(&game->player, (Vec2){ (float)((col0 - before) * TILE_SIZE), lid_y });
    game->camera.x = (float)((col0 - before - 8) * TILE_SIZE);
    rig_ticks(rig, 0, 30);
    CHECK(game->player.on_ground);
    return col0;
}

static void test_a_run_and_a_jump_clears_a_hatch_and_a_fall_into_one_climbs_back_out_by_its_ladder(void)
{
    for (uint32_t seed = 1; seed <= 6; seed++) {
        Rig rig;
        const int col0 = open_the_maze(&rig, seed, 6);
        Game *game = &rig.game;
        const float lid_y = (float)((BASE_SURFACE_ROW - FORT_LID_ELEVATION) * TILE_SIZE);
        bool jumped = false;
        for (int i = 0; i < 240 && game->player.body.pos.x < (float)((col0 + FORT_HATCH_COLS) * TILE_SIZE) + 4.0f; i++) {
            const float right = game->player.body.pos.x + game->player.body.size.x;
            const bool brink = right >= (float)(col0 * TILE_SIZE) - 6.0f && !jumped;
            jumped = jumped || brink;
            rig_tick(&rig, brink && game->player.on_ground ? (BUTTON_RIGHT | BUTTON_JUMP) : (BUTTON_RIGHT | (game->player.body.vel.y < 0.0f ? BUTTON_JUMP : 0u)));
        }
        CHECK(game->player.body.pos.x > (float)((col0 + FORT_HATCH_COLS) * TILE_SIZE) && feet(game) <= lid_y + 1.0f);          /* over it, on the lid */
        game_free(game);

        /* The other way: he walks in and drops to the dungeon, goes back along its floor to the ladder at the hatch's left edge and climbs out. */
        const int col1 = open_the_maze(&rig, seed, 6);
        game = &rig.game;
        rig_ticks(&rig, BUTTON_RIGHT, 100);
        CHECK(feet(game) > lid_y + 8.0f);                                        /* he has fallen in */
        rig_ticks(&rig, 0, 40);
        int steps = 0;
        while (game->player.body.pos.x + game->player.body.size.x / 2.0f > (float)(col1 * TILE_SIZE) + 8.0f && steps++ < 200) {
            rig_tick(&rig, BUTTON_LEFT);
        }
        for (int i = 0; i < 180 && feet(game) > lid_y + 1.0f; i++) {
            rig_tick(&rig, BUTTON_UP);
        }
        CHECK(feet(game) <= lid_y + 1.0f);                                      /* the top of the ladder: his feet are level with the lid */
        rig_ticks(&rig, BUTTON_LEFT, 40);
        CHECK(game->player.on_ground && game->player.body.pos.x < (float)(col1 * TILE_SIZE) && feet(game) <= lid_y + 1.0f);   /* and he steps off onto it */
        game_free(game);
    }
}

/* ---- The scenery and the coin pockets ------------------------------------------------ */

static void test_the_scenery_lies_where_the_brief_puts_it_and_the_torches_keep_to_calm_stretches(void)
{
    for (uint32_t seed = 1; seed <= 16; seed++) {
        LevelParams params = level_params_for_theme(LEVEL_THEME_FORT, 0.5f);
        Level level;
        CHECK(level_generate(&level, &params, seed));
        const FortLayout *lay = &level.fort.layout;
        const FortPropField *props = &level.fort.props;
        CHECK(props->count > 60 && props->count < MAX_FORT_PROPS);               /* the pool is not full at the thickest seed */
        CHECK(fort_props_count(props, FORT_PROP_DUMMY) >= 1 && fort_props_count(props, FORT_PROP_RACK) >= 1);
        CHECK(fort_props_count(props, FORT_PROP_KEEP_OUT) == 1);
        CHECK(fort_props_count(props, FORT_PROP_TALLY) == lay->maze_spans && fort_props_count(props, FORT_PROP_FOOTPRINTS) >= lay->maze_spans);
        CHECK(fort_props_count(props, FORT_PROP_STANDARD) >= 3);
        CHECK(fort_props_count(props, FORT_PROP_TORCH) >= lay->maze_spans + 4);
        for (int i = 0; i < props->count; i++) {
            const FortProp *p = &props->items[i];
            const int col = (int)(p->x / (float)TILE_SIZE);
            for (int j = i + 1; j < props->count; j++) {                                          /* nothing stands on another thing (a flag over a lamp, a sled on a bucket); the dungeon's board and lamp have a board's width between them; footprints are only marks in the snow */
                const FortProp *q = &props->items[j];
                const bool dungeon = p->y == (float)(BASE_SURFACE_ROW * TILE_SIZE) && q->y == p->y && (p->kind == FORT_PROP_TALLY || q->kind == FORT_PROP_TALLY);
                const float apart = dungeon ? 24.0f : (float)(FORT_PROP_APART_COLS * TILE_SIZE);
                CHECK(p->y != q->y || p->kind == FORT_PROP_FOOTPRINTS || q->kind == FORT_PROP_FOOTPRINTS || fabsf(p->x - q->x) >= apart);
            }
            CHECK(p->active && p->variant >= 0 && p->variant < FORT_PROP_VARIANTS && col > SPAWN_COL && col < level.map.cols);
            if (p->kind == FORT_PROP_DUMMY || p->kind == FORT_PROP_RACK) {
                CHECK(col >= lay->courtyard_first && col < lay->stair_first);                     /* the courtyard's own */
                CHECK(fabsf(p->x - ((float)lay->shield_col + 0.5f) * (float)TILE_SIZE) > (float)(FORT_SHIELD_CLEAR_COLS * TILE_SIZE));
            }
            if (p->kind == FORT_PROP_KEEP_OUT) {
                CHECK(col >= lay->stair_first - 6 && col < lay->stair_first);
            }
            if (p->kind == FORT_PROP_TALLY) {
                CHECK(col >= lay->maze_first && col <= lay->maze_last && p->y == (float)(BASE_SURFACE_ROW * TILE_SIZE));       /* on the dungeon's floor */
            }
            if (p->kind == FORT_PROP_TORCH && col < lay->maze_first) {                            /* a torch marks a calm stretch: nothing near it hurts or drops him */
                for (int c = col - FORT_TORCH_CLEAR_COLS; c <= col + FORT_TORCH_CLEAR_COLS; c++) {
                    bool brick;
                    CHECK(bone_top_row(&level.map, c, &brick) >= 0);                              /* no pit, no moat */
                    for (int k = 0; k < MAX_CATAPULTS; k++) {
                        const Catapult *cat = &level.fort.catapults.items[k];
                        CHECK(!cat->active || (int)(cat->x / (float)TILE_SIZE) != c);
                    }
                    for (int k = 0; k < MAX_ICICLES; k++) {
                        const Icicle *ic = &level.fort.icicles.items[k];
                        CHECK(!ic->active || (int)(ic->x / (float)TILE_SIZE) != c);
                    }
                    for (int k = 0; k < MAX_SPIKES; k++) {
                        const Spike *sp = &level.spikes.items[k];
                        CHECK(!sp->active || (int)(sp->feet.x / (float)TILE_SIZE) != c);
                    }
                }
            }
        }
        level_free(&level);
    }
}

static void test_the_props_field_edges(void)
{
    FortPropField field;
    fort_props_clear(&field);
    CHECK(fort_props_count(&field, FORT_PROP_TORCH) == 0 && fort_props_count(NULL, FORT_PROP_TORCH) == 0);
    for (int i = 0; i < MAX_FORT_PROPS; i++) {
        CHECK(fort_props_add(&field, i % 2 ? FORT_PROP_TORCH : FORT_PROP_SLED, (float)i, 100.0f, 0));
    }
    CHECK(!fort_props_add(&field, FORT_PROP_TORCH, 1.0f, 1.0f, 0) && !fort_props_add(NULL, FORT_PROP_TORCH, 1.0f, 1.0f, 0));
    CHECK(fort_props_count(&field, FORT_PROP_TORCH) == MAX_FORT_PROPS / 2);
    fort_props_clear(&field);
    CHECK(field.count == 0);
    fort_props_clear(NULL);
    TileMap map;
    CHECK(tilemap_init(&map, 200, 14));
    for (int c = 0; c < 200; c++) {
        tilemap_set(&map, c, 12, TILE_GROUND);
        tilemap_set(&map, c, 13, TILE_GROUND);
    }
    const int hazard = 100;
    const int placed = fort_props_scatter_torches(&field, &map, 5u, 10, 190, 16, 26, &hazard, 1);
    CHECK(placed >= 4);
    for (int i = 0; i < field.count; i++) {
        CHECK(abs((int)(field.items[i].x / (float)TILE_SIZE) - hazard) > FORT_TORCH_CLEAR_COLS);     /* the hazard's neighbourhood has none */
    }
    CHECK(fort_props_scatter(&field, &map, 5u, FORT_PROP_SLED, 50, 50, 60, 60) <= 1);                /* a one-column window starts inside itself */
    tilemap_free(&map);
}

/* Opens the real level at `col` for a seed with every creature and machine out of the way. */
static void open_at(Rig *rig, uint32_t seed, int col)
{
    static StageList list;
    list = stage_list();
    memset(rig, 0, sizeof *rig);
    CHECK(game_init_stage(&rig->game, VIEW_W, stage_at(&list, stage_find(&list, "snow-fort")), seed));
    Game *game = &rig->game;
    sfx_init(&rig->sfx, 1);
    fx_init(&rig->fx, VIEW_W, 3u);
    snowlings_clear(&game->fort.snowlings);
    kite_scouts_clear(&game->fort.kites);
    ice_knights_clear(&game->fort.knights);
    icicles_clear(&game->fort.icicles);
    catapults_clear(&game->fort.catapults);
    portcullises_clear(&game->fort.gates);
    spikes_clear(&game->spikes);
    game->claire.present = false;
    game->lantern_item.active = false;
    int row = 0;
    while (row < game->map.rows && !tilemap_is_solid(&game->map, col, row)) {
        row++;
    }
    player_init(&game->player, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) });
    game->camera.x = (float)((col - 8) * TILE_SIZE);
    rig_ticks(rig, 0, 30);
}

static void test_every_coin_pocket_is_shut_by_cracked_brick_and_the_shields_dash_opens_it(void)
{
    int pockets = 0;
    for (uint32_t seed = 1; seed <= 12; seed++) {
        LevelParams params = level_params_for_theme(LEVEL_THEME_FORT, 0.5f);
        Level level;
        CHECK(level_generate(&level, &params, seed));
        int cols[FORT_COIN_POCKETS] = { 0 };
        int found = 0;
        for (int col = 0; col < level.map.cols; col++) {
            for (int row = 0; row < level.map.rows; row++) {
                if (tilemap_get(&level.map, col, row) == TILE_CRACKED) {
                    CHECK(tilemap_get(&level.map, col, row + 1) == TILE_CRACKED || tilemap_get(&level.map, col, row - 1) == TILE_CRACKED);   /* two rows tall */
                    CHECK(col > level.fort.layout.shield_col);                                           /* every one after the rack that holds the shield */
                    if (found < FORT_COIN_POCKETS && (found == 0 || cols[found - 1] != col)) {
                        cols[found++] = col;
                    }
                }
            }
        }
        CHECK(found >= 2 && found <= FORT_COIN_POCKETS);
        pockets += found;
        for (int i = 0; i < found; i++) {
            int row = 0;
            while (tilemap_get(&level.map, cols[i], row) != TILE_CRACKED) {
                row++;
            }
            CHECK(tilemap_get(&level.map, cols[i] + 3, row + 1) == TILE_PRESENT && tilemap_get(&level.map, cols[i] + 4, row + 1) == TILE_PRESENT);    /* the boxes of coins inside */
            CHECK(tilemap_get(&level.map, cols[i] - 2, row + 1) == TILE_BRICK && tilemap_get(&level.map, cols[i] - 2, row) == TILE_EMPTY);          /* the step before it */
            CHECK(tilemap_get(&level.map, cols[i] + 1, row) == TILE_EMPTY && tilemap_get(&level.map, cols[i] + 2, row + 1) == TILE_EMPTY);          /* and room to stand */
        }
        level_free(&level);
    }
    CHECK(pockets >= 24);
    /* The real thing: with the shield up, a dash breaks the wall (and a fist does not), he walks in and punches a box open. */
    Rig rig;
    LevelParams params = level_params_for_theme(LEVEL_THEME_FORT, 0.5f);
    Level level;
    CHECK(level_generate(&level, &params, 3u));
    int wall_col = -1;
    int wall_row = 0;
    for (int col = level.fort.layout.shield_col + 1; col < level.map.cols && wall_col < 0; col++) {
        for (int row = 0; row < level.map.rows && wall_col < 0; row++) {
            if (tilemap_get(&level.map, col, row) == TILE_CRACKED) {
                wall_col = col;
                wall_row = row;
            }
        }
    }
    level_free(&level);
    CHECK(wall_col > 0);
    open_at(&rig, 3u, wall_col - 1);
    Game *game = &rig.game;
    const int coins = coins_pool_active_count(&game->coins);
    game->player.facing = FACING_RIGHT;
    rig_ticks(&rig, 0, 4);
    rig_tick(&rig, BUTTON_PUNCH);
    rig_ticks(&rig, 0, 12);
    CHECK(tilemap_get(&game->map, wall_col, wall_row) == TILE_CRACKED);          /* a fist does nothing to it */
    game->player.has_lantern = true;
    game->player.lantern_is_shield = true;
    rig_ticks(&rig, SHIFT, 6);
    rig_tick(&rig, SHIFT | BUTTON_RIGHT);
    rig_ticks(&rig, SHIFT | BUTTON_RIGHT, 24);
    CHECK(tilemap_get(&game->map, wall_col, wall_row) == TILE_EMPTY && tilemap_get(&game->map, wall_col, wall_row + 1) == TILE_EMPTY);
    rig_ticks(&rig, SHIFT | BUTTON_RIGHT, 50);                            /* in, the shield still raised: its face breaks the boxes of coins */
    CHECK(game->player.body.pos.x > (float)((wall_col + 1) * TILE_SIZE));       /* he is inside */
    CHECK(tilemap_get(&game->map, wall_col + 3, wall_row + 1) != TILE_PRESENT && coins_pool_active_count(&game->coins) > coins);
    game_free(game);
}

/* The user, 2026-12-20: "the shield doesnt break presents, but it should". A raised or dashing shield breaks a present pressed to its face, on the side it faces only; a shield that is only carried does not. */
static void test_the_shield_breaks_presents_in_front_of_it(void)
{
    for (int mode = 0; mode < 4; mode++) {                                       /* no shield, carried, raised, raised and walking at it */
        Rig rig;
        rig_init(&rig);
        Game *game = &rig.game;
        const int col = 40;
        player_init(&game->player, (Vec2){ (float)(col * TILE_SIZE), FLOOR_Y });
        game->player.facing = FACING_RIGHT;
        game->player.has_lantern = mode != 0;
        game->player.lantern_is_shield = mode != 0;
        rig_ticks(&rig, 0, 5);                                                  /* he settles where he stands */
        const int front_col = (int)((game->player.body.pos.x + game->player.body.size.x + 4.0f) / (float)TILE_SIZE);   /* a present a few px from his chest... */
        const int behind_col = (int)((game->player.body.pos.x - 6.0f) / (float)TILE_SIZE) - 1;                           /* ...and one behind him */
        tilemap_set(&game->map, front_col, FLOOR_ROW - 1, TILE_PRESENT);
        tilemap_set(&game->map, behind_col, FLOOR_ROW - 1, TILE_PRESENT);
        const int coins = coins_pool_active_count(&game->coins);
        for (int i = 0; i < 40; i++) {
            rig_tick(&rig, mode == 2 ? SHIFT : (mode == 3 ? SHIFT | BUTTON_RIGHT : 0u));
        }
        const bool front = tilemap_get(&game->map, front_col, FLOOR_ROW - 1) != TILE_PRESENT;
        const bool behind = tilemap_get(&game->map, behind_col, FLOOR_ROW - 1) != TILE_PRESENT;
        CHECK(!behind);                                                         /* never the one behind it */
        if (mode < 2) {
            CHECK(!front);                                                      /* no shield, or one only carried: nothing breaks */
        } else {
            CHECK(front && coins_pool_active_count(&game->coins) > coins);      /* raised, or dashing at it: it bursts and gives its coins */
        }
        game_free(game);
    }
}

/* ---- The drawbridge ---------------------------------------------------------- */

static void test_a_blow_on_the_lever_box_lowers_the_bridge_and_lays_its_boards(void)
{
    Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    for (int c = 30; c < 40; c++) {                                             /* a ten-column moat in the floor */
        tilemap_set(&game->map, c, FLOOR_ROW, TILE_EMPTY);
    }
    CHECK(drawbridges_add(&game->fort.bridges, 30, 10, FLOOR_ROW));
    const Drawbridge *b = &game->fort.bridges.items[0];
    const Rect lever = drawbridge_lever_rect(b);
    CHECK(lever.x >= (float)(28 * TILE_SIZE) && lever.x < (float)(29 * TILE_SIZE) && lever.y + lever.h == FLOOR_Y);   /* two columns before the gap, on the floor */
    CHECK(b->state == BRIDGE_RAISED && drawbridge_lowered(b) == 0.0f);
    CHECK(drawbridges_strike(&game->fort.bridges, (Rect){ 0, 0, 10, 10 }) == 0);          /* a blow elsewhere does nothing */
    player_init(&game->player, (Vec2){ lever.x + 4.0f, FLOOR_Y });
    game->player.facing = FACING_RIGHT;
    game->camera.x = lever.x - 100.0f;
    rig_ticks(&rig, 0, 5);
    rig_tick(&rig, BUTTON_PUNCH);
    rig_ticks(&rig, 0, 12);
    CHECK(b->state == BRIDGE_LOWERING && rig.heard[SOUND_FORT_LEVER] == 1 && rig.heard[SOUND_BRIDGE_LOWER] == 1);
    const float half = drawbridge_lowered(b);
    CHECK(half > 0.0f && half < 1.0f);
    CHECK(!tilemap_is_solid(&game->map, 34, FLOOR_ROW) && tilemap_get(&game->map, 34, FLOOR_ROW) == TILE_EMPTY);      /* nothing to stand on yet */
    rig_ticks(&rig, 0, (int)(FORT_BRIDGE_LOWER_TIME * 60.0f) + 4);
    CHECK(b->state == BRIDGE_DOWN && drawbridge_lowered(b) == 1.0f);
    for (int c = 30; c < 40; c++) {
        CHECK(tilemap_get(&game->map, c, FLOOR_ROW) == TILE_SHELF);             /* boards across the gap: one-way, he walks over */
    }
    CHECK(drawbridges_all_down(&game->fort.bridges));
    CHECK(drawbridges_strike(&game->fort.bridges, lever) == 0);                  /* a second blow does nothing more */
    game_free(game);
}

static void test_a_bridge_unit_edges(void)
{
    DrawbridgeField field;
    drawbridges_clear(&field);
    TileMap map;
    CHECK(tilemap_init(&map, 80, 14));
    CHECK(drawbridges_count(&field) == 0 && drawbridges_all_down(&field));
    for (int i = 0; i < MAX_DRAWBRIDGES; i++) {
        CHECK(drawbridges_add(&field, 10 + i * 12, 5, 12));
    }
    CHECK(!drawbridges_add(&field, 5, 5, 12));                                  /* full */
    CHECK(drawbridges_count(&field) == MAX_DRAWBRIDGES && !drawbridges_all_down(&field));
    drawbridges_lower_all(&field, &map);
    CHECK(drawbridges_all_down(&field) && tilemap_get(&map, 10, 12) == TILE_SHELF && tilemap_get(&map, 14, 12) == TILE_SHELF);
    drawbridges_update(&field, &map);                                           /* nothing is pending */
    CHECK(field.items[0].events == 0);
    CHECK(!drawbridges_add(NULL, 1, 1, 1) && drawbridges_strike(NULL, (Rect){ 0 }) == 0 && drawbridges_count(NULL) == 0 && drawbridges_all_down(NULL));
    drawbridges_clear(NULL);
    drawbridges_update(NULL, &map);
    drawbridges_lower_all(NULL, &map);
    tilemap_free(&map);
}

/* ---- The portcullis ------------------------------------------------------------ */

static void test_a_portcullis_rises_shudders_and_drops_on_a_rhythm_and_never_on_him(void)
{
    PortcullisField field;
    portcullises_clear(&field);
    TileMap map;
    CHECK(tilemap_init(&map, 40, 14));
    CHECK(portcullises_add(&field, 20, 8, 4, 0.0f));
    const Portcullis *g = &field.items[0];
    const Rect away = { 5.0f * TILE_SIZE, 10.0f * TILE_SIZE, 12.0f, 22.0f };
    CHECK(portcullis_drop(g) == 0.0f);
    int ticks = 0;
    bool warned = false;
    while (g->state != PORTCULLIS_SHUT && ticks < 1000) {
        portcullises_update(&field, &map, away);
        warned = warned || (g->events & PORTCULLIS_EVENT_WARN);
        ticks++;
    }
    CHECK(warned && g->state == PORTCULLIS_SHUT && (g->events & PORTCULLIS_EVENT_SLAM));
    CHECK(ticks >= (int)((PORTCULLIS_OPEN_TIME + PORTCULLIS_WARN_TIME) * 60.0f) - 2);
    for (int r = 8; r < 12; r++) {
        CHECK(tilemap_get(&map, 20, r) == TILE_GATE && tilemap_is_solid(&map, 20, r));          /* the bars are solid */
    }
    CHECK(portcullis_drop(g) == 1.0f);
    bool rose = false;
    for (int i = 0; i < 400 && g->state == PORTCULLIS_SHUT; i++) {
        portcullises_update(&field, &map, away);
        rose = rose || (g->events & PORTCULLIS_EVENT_RISE);
    }
    CHECK(rose && g->state == PORTCULLIS_OPEN && tilemap_get(&map, 20, 9) == TILE_EMPTY);
    /* The user, 2026-12-20: it retracts up into the roof, it does not vanish: the drop eases from 1 to 0 over PORTCULLIS_RISE_TIME, never increasing. */
    CHECK(portcullis_drop(g) > 0.9f);
    float last = portcullis_drop(g);
    int rising_ticks = 0;
    while (portcullis_drop(g) > 0.0f && rising_ticks < 200) {
        portcullises_update(&field, &map, away);
        CHECK(portcullis_drop(g) <= last + 1e-6f);
        last = portcullis_drop(g);
        rising_ticks++;
    }
    CHECK(rising_ticks >= (int)(PORTCULLIS_RISE_TIME * 60.0f) - 2 && rising_ticks <= (int)(PORTCULLIS_RISE_TIME * 60.0f) + 2);
    CHECK(portcullis_drop(g) == 0.0f && g->state == PORTCULLIS_OPEN);
    /* With him standing under the bars it waits up, however long. */
    const Rect under = { 20.0f * TILE_SIZE, 9.0f * TILE_SIZE, 12.0f, 22.0f };
    for (int i = 0; i < 900; i++) {
        portcullises_update(&field, &map, under);
    }
    CHECK(g->state == PORTCULLIS_WARNING && tilemap_get(&map, 20, 9) == TILE_EMPTY);
    const float sink = portcullis_drop(g);
    CHECK(sink > 0.0f && sink < 1.0f);                                          /* it shudders, sunk a little */
    portcullises_update(&field, &map, away);
    CHECK(g->state == PORTCULLIS_SHUT);                                         /* and drops the moment he is clear */
    tilemap_free(&map);
}

static void test_a_lever_holds_a_portcullis_up_for_good_even_when_it_is_shut(void)
{
    PortcullisField field;
    portcullises_clear(&field);
    TileMap map;
    CHECK(tilemap_init(&map, 40, 14));
    CHECK(portcullises_add(&field, 20, 8, 4, 0.0f));
    Portcullis *g = &field.items[0];
    const Rect away = { 5.0f * TILE_SIZE, 10.0f * TILE_SIZE, 12.0f, 22.0f };
    const Rect lever = portcullis_lever_rect(g);
    CHECK(lever.x < (float)(20 * TILE_SIZE) && lever.y + lever.h == (float)(12 * TILE_SIZE));
    for (int i = 0; i < 600 && g->state != PORTCULLIS_SHUT; i++) {
        portcullises_update(&field, &map, away);
    }
    CHECK(g->state == PORTCULLIS_SHUT && tilemap_get(&map, 20, 9) == TILE_GATE);
    CHECK(portcullises_strike(&field, &map, (Rect){ 0, 0, 4, 4 }) == 0);
    CHECK(portcullises_strike(&field, &map, lever) == 1 && (g->events & PORTCULLIS_EVENT_LEVER));
    CHECK(g->held && g->state == PORTCULLIS_OPEN && tilemap_get(&map, 20, 9) == TILE_EMPTY);    /* a shut gate lifts at once */
    CHECK(portcullis_drop(g) > 0.9f);                                                           /* ...but in the picture it slides up into the roof, held or not */
    for (int i = 0; i < (int)(PORTCULLIS_RISE_TIME * 60.0f) + 3; i++) {
        portcullises_update(&field, &map, away);
    }
    CHECK(portcullis_drop(g) == 0.0f);
    for (int i = 0; i < 1200; i++) {
        portcullises_update(&field, &map, away);
    }
    CHECK(g->state == PORTCULLIS_OPEN && tilemap_get(&map, 20, 9) == TILE_EMPTY);               /* and stays up */
    CHECK(portcullises_strike(&field, &map, lever) == 0);
    for (int i = 1; i < MAX_PORTCULLISES; i++) {
        CHECK(portcullises_add(&field, 2 + i, 8, 4, 0.0f));
    }
    CHECK(!portcullises_add(&field, 30, 8, 4, 0.0f) && portcullises_count(&field) == MAX_PORTCULLISES);
    CHECK(!portcullises_add(NULL, 1, 1, 1, 0.0f) && portcullises_strike(NULL, &map, lever) == 0 && portcullises_count(NULL) == 0);
    portcullises_clear(NULL);
    portcullises_update(NULL, &map, away);
    tilemap_free(&map);
}

static void test_the_game_runs_the_gates_and_a_punch_on_the_lever_holds_one_up(void)
{
    Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    CHECK(portcullises_add(&game->fort.gates, 40, FLOOR_ROW - 4, 4, PORTCULLIS_OPEN_TIME - 0.05f));
    const Portcullis *g = &game->fort.gates.items[0];
    game->camera.x = 400.0f;
    rig_ticks(&rig, 0, 6);
    CHECK(g->state == PORTCULLIS_WARNING && rig.heard[SOUND_GATE_CHAIN] == 1);
    rig_ticks(&rig, 0, (int)(PORTCULLIS_WARN_TIME * 60.0f) + 2);
    CHECK(g->state == PORTCULLIS_SHUT && rig.heard[SOUND_GATE_SLAM] == 1 && tilemap_get(&game->map, 40, FLOOR_ROW - 1) == TILE_GATE);
    const Rect lever = portcullis_lever_rect(g);
    player_init(&game->player, (Vec2){ lever.x + 4.0f, FLOOR_Y });
    game->player.facing = FACING_RIGHT;
    rig_ticks(&rig, 0, 5);
    rig_tick(&rig, BUTTON_PUNCH);
    rig_ticks(&rig, 0, 12);
    CHECK(g->held && g->state == PORTCULLIS_OPEN && rig.heard[SOUND_FORT_LEVER] >= 1);
    CHECK(tilemap_get(&game->map, 40, FLOOR_ROW - 1) == TILE_EMPTY);
    game_free(game);
}

/* ---- The catapult ------------------------------------------------------------- */

static void test_catapults_are_placed_on_terraces_of_brick_on_flat_floor(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 300, 14));
    for (int c = 0; c < 300; c++) {
        tilemap_set(&map, c, 12, TILE_GROUND);
        tilemap_set(&map, c, 13, TILE_GROUND);
    }
    CatapultField field;
    const int placed = catapults_place(&field, &map, 5u, 10, 290);
    CHECK(placed >= 5 && placed == catapults_count(&field));
    float last = -1000.0f;
    for (int i = 0; i < MAX_CATAPULTS; i++) {
        const Catapult *c = &field.items[i];
        if (!c->active) {
            continue;
        }
        const int col = (int)(c->x / (float)TILE_SIZE);
        CHECK(c->feet == (float)((12 - CATAPULT_TERRACE_ROWS) * TILE_SIZE));
        CHECK(tilemap_get(&map, col, 11) == TILE_BRICK && tilemap_get(&map, col, 10) == TILE_BRICK && tilemap_get(&map, col, 9) == TILE_EMPTY);
        CHECK(c->x - last >= (float)(CATAPULT_GAP_COLS * TILE_SIZE) * 0.7f);               /* spaced out along the run */
        last = c->x;
    }
    TileMap pit;                                                                 /* nowhere flat: none placed */
    CHECK(tilemap_init(&pit, 300, 14));
    CatapultField none;
    CHECK(catapults_place(&none, &pit, 5u, 10, 290) == 0 && catapults_count(&none) == 0);
    CHECK(catapults_place(NULL, &map, 5u, 10, 290) == 0);
    tilemap_free(&map);
    tilemap_free(&pit);
}

static void test_a_catapult_winds_aims_flings_and_bursts_where_he_stood(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 100, 14));
    for (int c = 0; c < 100; c++) {
        tilemap_set(&map, c, 12, TILE_GROUND);
    }
    CatapultField field;
    catapults_clear(&field);
    CHECK(catapults_add(&field, 60.0f * TILE_SIZE, 12.0f * TILE_SIZE, 3u));
    Catapult *c = &field.items[0];
    Rect far = { 10.0f * TILE_SIZE, 12.0f * TILE_SIZE - 22.0f, 12.0f, 22.0f };         /* out of range */
    for (int i = 0; i < 600; i++) {
        catapults_update(&field, &map, far);
    }
    CHECK(c->state == CATAPULT_IDLE);
    Rect near = { 59.0f * TILE_SIZE, 12.0f * TILE_SIZE - 22.0f, 12.0f, 22.0f };        /* too near */
    for (int i = 0; i < 600; i++) {
        catapults_update(&field, &map, near);
    }
    CHECK(c->state == CATAPULT_IDLE);
    Rect in = { 52.0f * TILE_SIZE, 12.0f * TILE_SIZE - 22.0f, 12.0f, 22.0f };          /* in range, 8 columns before it */
    bool creaked = false;
    for (int i = 0; i < 1000 && c->state != CATAPULT_CREAKING; i++) {
        catapults_update(&field, &map, in);
        creaked = creaked || (c->events & CATAPULT_EVENT_CREAK);
    }
    CHECK(creaked && c->state == CATAPULT_CREAKING && !c->ball_flying);
    CHECK_NEAR(c->target_x, in.x + in.w / 2.0f, 0.01f);
    CHECK(c->target_y == (float)(12 * TILE_SIZE));
    CHECK(catapult_arm(c) < 0.1f);
    in.x += 30.0f;                                                              /* he moves: the marker follows until it lets go */
    for (int i = 0; i < 10; i++) {
        catapults_update(&field, &map, in);
    }
    CHECK_NEAR(c->target_x, in.x + in.w / 2.0f, 0.01f);
    CHECK(catapult_arm(c) > 0.1f && catapult_arm(c) <= 1.0f);
    bool launched = false;
    for (int i = 0; i < 120 && c->state == CATAPULT_CREAKING; i++) {
        catapults_update(&field, &map, in);
        launched = launched || (c->events & CATAPULT_EVENT_LAUNCH);
    }
    CHECK(launched && c->state == CATAPULT_FLINGING && c->ball_flying);
    const float locked = c->target_x;
    in.x += 60.0f;                                                              /* once let go, the target is fixed */
    int land_tick = 0;
    float peak = c->ball.y;
    for (int i = 0; i < 120 && c->ball_flying; i++) {
        catapults_update(&field, &map, in);
        peak = fminf(peak, c->ball.y);
        land_tick = i;
        CHECK(c->target_x == locked);
    }
    CHECK(!c->ball_flying && (c->events & CATAPULT_EVENT_LAND) && c->burst > 0.0f);
    CHECK(land_tick >= (int)(CATAPULT_FLIGHT_TIME * 60.0f) - 3 && land_tick <= (int)(CATAPULT_FLIGHT_TIME * 60.0f) + 3);
    CHECK(peak < c->target_y - 40.0f);                                          /* it went up in an arc */
    const Rect hit = { locked - 5.0f, c->target_y - 22.0f, 12.0f, 22.0f };
    CHECK(catapults_touching(&field, hit) == 0);                                /* the burst shoves him */
    CHECK(catapults_touching(&field, in) == -1);
    for (int i = 0; i < 60 && c->state == CATAPULT_FLINGING; i++) {
        catapults_update(&field, &map, far);
    }
    CHECK(c->state == CATAPULT_IDLE && c->burst == 0.0f);
    CHECK(catapult_arm(c) == 0.0f);
    tilemap_free(&map);
}

/* The user, 2026-12-20: the catapult's ball is a bigger snowball, "make it break up when it hits something or the ground or some surface". A wall or a ceiling in its path bursts it right there; hitting him
 * or his shield bursts it there too, with a splash that does not shove him a second time; a ball that is not flying cannot burst. */
static void test_the_ball_breaks_up_on_the_first_wall_him_or_his_shield(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 100, 14));
    for (int c = 0; c < 100; c++) {
        tilemap_set(&map, c, 12, TILE_GROUND);
    }
    for (int row = 4; row < 12; row++) {
        tilemap_set(&map, 52, row, TILE_BRICK);                                  /* a wall across the arc, between the machine and the spot aimed at */
    }
    CatapultField field;
    catapults_clear(&field);
    CHECK(catapults_add(&field, 60.0f * TILE_SIZE, 12.0f * TILE_SIZE, 3u));
    Catapult *c = &field.items[0];
    const Rect in = { 46.0f * TILE_SIZE, 12.0f * TILE_SIZE - 22.0f, 12.0f, 22.0f };          /* he is on the far side of the wall */
    bool burst_early = false;
    for (int i = 0; i < 900 && !burst_early; i++) {
        catapults_update(&field, &map, in);
        if (c->events & CATAPULT_EVENT_LAND) {
            burst_early = c->timer < CATAPULT_FLIGHT_TIME - 0.15f;
            CHECK(!c->ball_flying && c->burst > 0.0f && !c->burst_harmless);
            CHECK(c->target_x > 52.0f * TILE_SIZE - 2.0f && c->target_x < 53.0f * TILE_SIZE + (float)CATAPULT_BALL_SIZE);   /* the splash is on the wall, not where he stood */
            break;
        }
    }
    CHECK(burst_early);
    tilemap_free(&map);
    /* On him or on his shield: the burst is where the ball was and harmless. */
    catapults_clear(&field);
    CHECK(catapults_add(&field, 60.0f * TILE_SIZE, 12.0f * TILE_SIZE, 3u));
    c = &field.items[0];
    catapult_ball_burst(c, true);                                               /* nothing flies: nothing happens */
    CHECK(c->burst == 0.0f && c->events == 0);
    catapult_ball_burst(NULL, true);
    c->ball_flying = true;
    c->ball = (Vec2){ 300.0f, 120.0f };
    catapult_ball_burst(c, true);
    CHECK(!c->ball_flying && c->burst > 0.0f && c->burst_harmless && (c->events & CATAPULT_EVENT_LAND));
    CHECK(c->target_x == 300.0f && c->target_y == 120.0f + (float)CATAPULT_BALL_SIZE / 2.0f);
    CHECK(catapults_touching(&field, (Rect){ 296.0f, 110.0f, 12.0f, 22.0f }) == -1);     /* a harmless splash shoves nobody */
}

static void test_a_flying_ball_touches_him_and_a_blow_breaks_the_machine(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 100, 14));
    for (int c = 0; c < 100; c++) {
        tilemap_set(&map, c, 12, TILE_GROUND);
    }
    CatapultField field;
    catapults_clear(&field);
    for (int i = 0; i < MAX_CATAPULTS; i++) {
        CHECK(catapults_add(&field, (float)(20 + i * 8) * TILE_SIZE, 12.0f * TILE_SIZE, 1u + (uint32_t)i));
    }
    CHECK(!catapults_add(&field, 5.0f, 5.0f, 1u) && !catapults_add(NULL, 5.0f, 5.0f, 1u));
    Catapult *c = &field.items[0];
    c->ball_flying = true;
    c->ball = (Vec2){ 200.0f, 100.0f };
    const Rect body = { 196.0f, 96.0f, 12.0f, 22.0f };
    CHECK(catapults_touching(&field, body) == 0);
    CHECK(catapult_ball_rect(c).w == (float)CATAPULT_BALL_SIZE);
    c->ball_flying = false;
    CHECK(catapults_touching(&field, body) == -1);
    CHECK(catapults_strike(&field, (Rect){ 0, 0, 1, 1 }) == 0);
    CHECK(catapults_strike(&field, catapult_rect(c)) == 1 && c->state == CATAPULT_BROKEN && (c->events & CATAPULT_EVENT_BREAK));
    CHECK(catapults_strike(&field, catapult_rect(c)) == 0);                      /* broken once, gone for good */
    Rect in = { c->x - 100.0f, 12.0f * TILE_SIZE - 22.0f, 12.0f, 22.0f };
    for (int i = 0; i < 600; i++) {
        catapults_update(&field, &map, in);
    }
    CHECK(c->state == CATAPULT_BROKEN && !c->ball_flying);
    CHECK(catapults_strike(NULL, (Rect){ 0 }) == 0 && catapults_touching(NULL, body) == -1 && catapults_count(NULL) == 0);
    catapults_clear(NULL);
    catapults_update(NULL, &map, in);
    tilemap_free(&map);
}

static void test_the_game_runs_a_catapult_and_its_ball_shoves_him_or_glances_off_the_shield(void)
{
    Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    for (int col = 40; col < 44; col++) {
        for (int dr = 1; dr <= CATAPULT_TERRACE_ROWS; dr++) {
            tilemap_set(&game->map, col, FLOOR_ROW - dr, TILE_BRICK);
        }
    }
    CHECK(catapults_add(&game->fort.catapults, 42.0f * TILE_SIZE, (float)((FLOOR_ROW - CATAPULT_TERRACE_ROWS) * TILE_SIZE), 5u));
    Catapult *c = &game->fort.catapults.items[0];
    player_init(&game->player, (Vec2){ 34.0f * TILE_SIZE, FLOOR_Y });
    game->player.facing = FACING_RIGHT;
    game->camera.x = 400.0f;
    int creak = 0;
    int launch = 0;
    int land = 0;
    float x0 = game->player.body.pos.x;
    for (int i = 0; i < 400 && land == 0; i++) {
        rig_tick(&rig, 0);
        creak += (c->events & CATAPULT_EVENT_CREAK) ? 1 : 0;
        launch += (c->events & CATAPULT_EVENT_LAUNCH) ? 1 : 0;
        land += (c->events & CATAPULT_EVENT_LAND) ? 1 : 0;
    }
    CHECK(creak == 1 && launch == 1 && land == 1);
    CHECK(rig.heard[SOUND_CATAPULT_CREAK] == 1 && rig.heard[SOUND_CATAPULT_LAUNCH] == 1 && rig.heard[SOUND_CATAPULT_LAND] == 1);
    rig_ticks(&rig, 0, 10);
    CHECK(fabsf(game->player.body.pos.x - x0) > 1.0f);                           /* the ball broke up on him: shoved */
    /* With the Holly Shield up and facing it, the ball glances off. */
    player_init(&game->player, (Vec2){ 36.0f * TILE_SIZE, FLOOR_Y });
    game->player.facing = FACING_RIGHT;
    game->player.has_lantern = true;
    game->player.lantern_is_shield = true;
    c->state = CATAPULT_IDLE;
    c->timer = CATAPULT_GAP_MIN_S;
    c->burst = 0.0f;
    int glanced = 0;
    for (int i = 0; i < 400; i++) {
        rig_tick(&rig, SHIFT);
        glanced += (game->player.shield_events & SHIELD_EVENT_GLANCE) ? 1 : 0;
        if (game->player.shield_events & SHIELD_EVENT_GLANCE) {
            CHECK(!c->ball_flying && c->burst_harmless);                         /* the ball broke up on the shield: a splash that shoves nobody */
        }
    }
    CHECK(glanced >= 1);
    CHECK(c->state == CATAPULT_IDLE || c->state == CATAPULT_FLINGING || c->state == CATAPULT_CREAKING);
    /* Any blow on the machine breaks it, with a sound and a puff. */
    player_init(&game->player, (Vec2){ c->x - 20.0f, (float)((FLOOR_ROW - CATAPULT_TERRACE_ROWS) * TILE_SIZE) });
    game->player.has_lantern = false;
    game->player.lantern_is_shield = false;
    game->player.facing = FACING_RIGHT;
    rig_ticks(&rig, 0, 10);
    rig_tick(&rig, BUTTON_PUNCH);
    rig_ticks(&rig, 0, 12);
    CHECK(c->state == CATAPULT_BROKEN);
    game_free(game);
}

/* ---- The pups ---------------------------------------------------------------- */

static void test_freeing_all_five_pups_rains_coins_with_barks_and_a_cheer(void)
{
    Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    for (int i = 0; i < FORT_PUPS; i++) {
        CHECK(villagers_add(&game->villagers, (Vec2){ (float)(30 + i * 3) * TILE_SIZE, FLOOR_Y }, i));
    }
    CHECK(villagers_count(&game->villagers) == FORT_PUPS);
    player_init(&game->player, (Vec2){ 28.0f * TILE_SIZE, FLOOR_Y });
    game->player.facing = FACING_RIGHT;
    game->camera.x = 300.0f;
    const int coins = coins_pool_active_count(&game->coins);
    for (int i = 0; i < FORT_PUPS; i++) {                                        /* any blow opens a cell */
        CHECK(villagers_swirl(&game->villagers, villager_rect(&game->villagers.items[i])) == 1);
    }
    rig_ticks(&rig, 0, 120);
    CHECK(villagers_freed(&game->villagers) == FORT_PUPS && game->villagers.rewarded);
    CHECK(coins_pool_active_count(&game->coins) > coins);
    CHECK(rig.heard[SOUND_PUP_BARK] >= FORT_PUPS);                           /* each is heard barking as it runs free */
    game_free(game);
}

static void test_the_fort_opens_a_cell_with_any_blow(void)
{
    Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    CHECK(villagers_add(&game->villagers, (Vec2){ 30.0f * TILE_SIZE, FLOOR_Y }, 2));
    player_init(&game->player, (Vec2){ 30.0f * TILE_SIZE - 14.0f, FLOOR_Y });
    game->player.facing = FACING_RIGHT;
    game->camera.x = 300.0f;
    rig_ticks(&rig, 0, 4);
    rig_tick(&rig, BUTTON_PUNCH);
    rig_ticks(&rig, 0, 10);
    CHECK(game->villagers.items[0].state != VILLAGER_ICED);
    CHECK(rig.heard[SOUND_PUP_FREE] >= 1);                                     /* the bars crack with the pups' own sound */
    game_free(game);
}

static void test_the_banner_shatters_when_the_pole_is_touched(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.clear_ticks = 1;
    sfx_update(&rig.sfx, &rig.game);
    int heard = 0;
    for (int i = 0; i < rig.sfx.count; i++) {
        heard += rig.sfx.events[i].sound == SOUND_BANNER_SHATTER ? 1 : 0;
    }
    CHECK(heard == 1);
    game_free(&rig.game);
}

static void test_the_machines_make_snow_and_dust(void)
{
    Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    CHECK(drawbridges_add(&game->fort.bridges, 30, 8, FLOOR_ROW));
    CHECK(portcullises_add(&game->fort.gates, 50, FLOOR_ROW - 4, 4, 0.0f));
    CHECK(catapults_add(&game->fort.catapults, 70.0f * TILE_SIZE, FLOOR_Y, 4u));
    game->fort.bridges.items[0].events = BRIDGE_EVENT_LEVER | BRIDGE_EVENT_LANDED;
    game->fort.gates.items[0].events = PORTCULLIS_EVENT_SLAM | PORTCULLIS_EVENT_LEVER;
    game->fort.catapults.items[0].events = CATAPULT_EVENT_CREAK | CATAPULT_EVENT_LAUNCH | CATAPULT_EVENT_LAND | CATAPULT_EVENT_BREAK;
    const int before = fx_particle_count(&rig.fx);
    fx_observe_fort_works(&rig.fx, game);
    CHECK(fx_particle_count(&rig.fx) > before + 40);
    const int pole = fx_particle_count(&rig.fx);
    fx_observe_fort_works(&rig.fx, game);                                        /* ...and the next tick, with the machines quiet, nothing new but... */
    game->fort.bridges.items[0].events = game->fort.gates.items[0].events = game->fort.catapults.items[0].events = 0;
    const int still = fx_particle_count(&rig.fx);
    game->clear_ticks = 1;                                                       /* ...the pole touched: the Baron's banners shatter into red and gold */
    fx_observe_fort_works(&rig.fx, game);
    CHECK(fx_particle_count(&rig.fx) > still + 50 && pole > before);
    game->clear_ticks = 0;
    Catapult *flying = &game->fort.catapults.items[0];                          /* a ball in the air sheds snow on every other tick (the user, 2026-12-20: like his snowball) */
    fx_init(&rig.fx, VIEW_W, 1);                                                  /* (a fresh pool: the ring may be full of the bursts above) */
    flying->ball_flying = true;
    flying->ball = (Vec2){ 300.0f, 100.0f };
    flying->timer = 0.0f;
    const int trail0 = fx_particle_count(&rig.fx);
    fx_observe_fort_works(&rig.fx, game);
    CHECK(fx_particle_count(&rig.fx) == trail0 + 1);
    flying->timer = 1.0f / 60.0f * 1.01f;
    fx_observe_fort_works(&rig.fx, game);
    CHECK(fx_particle_count(&rig.fx) == trail0 + 1);
    flying->ball_flying = false;
    game->fort.present = true;
    game->fort.present = false;                                                  /* outside the fort nothing is seen or heard */
    const int quiet = fx_particle_count(&rig.fx);
    fx_observe_fort_works(&rig.fx, game);
    CHECK(fx_particle_count(&rig.fx) == quiet);
    game_free(game);
}

void test_fort(void)
{
    test_the_stage_exists_and_only_reindeer_stables_leads_into_it();
    test_every_level_has_its_parts_in_order_and_its_machines_and_pups();
    test_the_machines_stand_where_they_can_work();
    test_the_same_seed_makes_the_same_fort();
    test_a_sliding_block_carries_him_across_a_moat_he_cannot_jump_from_any_phase();
    test_a_sliding_block_never_touches_the_ground_in_any_phase();
    test_a_run_and_a_jump_clears_a_hatch_and_a_fall_into_one_climbs_back_out_by_its_ladder();
    test_the_scenery_lies_where_the_brief_puts_it_and_the_torches_keep_to_calm_stretches();
    test_the_props_field_edges();
    test_every_coin_pocket_is_shut_by_cracked_brick_and_the_shields_dash_opens_it();
    test_the_shield_breaks_presents_in_front_of_it();
    test_a_blow_on_the_lever_box_lowers_the_bridge_and_lays_its_boards();
    test_a_bridge_unit_edges();
    test_a_portcullis_rises_shudders_and_drops_on_a_rhythm_and_never_on_him();
    test_a_lever_holds_a_portcullis_up_for_good_even_when_it_is_shut();
    test_the_game_runs_the_gates_and_a_punch_on_the_lever_holds_one_up();
    test_catapults_are_placed_on_terraces_of_brick_on_flat_floor();
    test_a_catapult_winds_aims_flings_and_bursts_where_he_stood();
    test_the_ball_breaks_up_on_the_first_wall_him_or_his_shield();
    test_a_flying_ball_touches_him_and_a_blow_breaks_the_machine();
    test_the_game_runs_a_catapult_and_its_ball_shoves_him_or_glances_off_the_shield();
    test_freeing_all_five_pups_rains_coins_with_barks_and_a_cheer();
    test_the_fort_opens_a_cell_with_any_blow();
    test_the_banner_shatters_when_the_pole_is_touched();
    test_the_machines_make_snow_and_dust();
}

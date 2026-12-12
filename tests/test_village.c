/*
 * test_village.c - Gingerbread Village: the level built for the village theme (zones, the underpass, the foundry's gate and arena, syrup pits),
 * the Gumdrop Grunts (npc/grunt.h, world/game_grunts.h) and falling into the syrup (world/game_syrup.h).
 */
#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "npc/freeze.h"
#include "npc/grunt.h"
#include "npc/sniper.h"
#include "npc/crusher.h"
#include "world/game.h"
#include "world/game_crushers.h"
#include "world/game_grunts.h"
#include "world/game_icy_sword.h"
#include "world/game_snipers.h"
#include "world/game_syrup.h"
#include "world/level_builder.h"
#include "world/level_village.h"
#include "world/levelgen.h"
#include "world/stage.h"
#include "ui/worldmap.h"
#include "world/progress.h"
#include "world/worlds.h"
#include "test.h"

#define VIEW_W 480

static void village_game(Game *game);
static void flatten(Game *game);
static void run_for(Game *game, uint32_t buttons, int ticks);

static const Stage *village_stage(void)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, "gingerbread-village"));
}

static void test_the_village_stage_is_built_and_has_no_pole(void)
{
    const Stage *stage = village_stage();
    CHECK(stage != NULL && stage->theme == LEVEL_THEME_VILLAGE && !stage->coming_soon);
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, stage, 5u));
    CHECK(game.params.theme == LEVEL_THEME_VILLAGE && game.single_stage && !game.has_goal);
    CHECK(game.village.arena_first > game.village.gate_first && game.village.gate_first > game.village.tunnel_last);
    game_free(&game);
}

static void test_the_zones_run_in_order_along_the_level(void)
{
    const int length = 800;
    VillageZone last = VILLAGE_ZONE_GATE;
    for (int col = 0; col < length; col++) {
        const VillageZone zone = village_zone_at(col, length);
        CHECK(zone >= last && zone < VILLAGE_ZONE_COUNT);
        last = zone;
    }
    CHECK(village_zone_at(0, length) == VILLAGE_ZONE_GATE && village_zone_at(length - 1, length) == VILLAGE_ZONE_FOUNDRY);
    CHECK(village_zone_at((int)((float)length * VILLAGE_ROOFTOPS_FROM_SHARE) + 1, length) == VILLAGE_ZONE_ROOFTOPS);
    CHECK(village_zone_at((int)((float)length * VILLAGE_UNDERPASS_FROM_SHARE) + 1, length) == VILLAGE_ZONE_UNDERPASS);
    CHECK(village_zone_at((int)((float)length * VILLAGE_FALLS_FROM_SHARE) + 1, length) == VILLAGE_ZONE_FALLS);
}

static void test_every_village_level_has_its_underpass_gate_and_arena(void)
{
    const float difficulties[] = { 0.0f, 0.5f, 1.0f };
    for (size_t d = 0; d < sizeof difficulties / sizeof difficulties[0]; d++) {
        for (uint32_t seed = 1; seed <= 10; seed++) {
            const LevelParams params = level_params_for_theme(LEVEL_THEME_VILLAGE, difficulties[d]);
            Level level;
            CHECK(level_generate(&level, &params, seed * 31u));
            const VillageLayout v = level.village;
            CHECK(v.tunnel_first > 0 && v.tunnel_last - v.tunnel_first + 1 == VILLAGE_UNDERPASS_COLS - 2 * VILLAGE_TUNNEL_IN_COLS);
            CHECK(v.falls_first > v.tunnel_last && v.gate_first > v.falls_first);
            CHECK(v.gate_first > v.tunnel_last && v.arena_first == v.gate_first + VILLAGE_GATE_COLS);
            CHECK(level.map.cols - v.gate_first == VILLAGE_FOUNDRY_COLS);                    /* the foundry is the end of the level */
            /* The tunnel: a roof over the street and open air under it for the whole of its length. */
            for (int col = v.tunnel_first; col <= v.tunnel_last; col++) {
                int ground = -1;
                for (int row = 0; row < level.map.rows && ground < 0; row++) {
                    ground = tilemap_get(&level.map, col, row) == TILE_GROUND ? row : -1;
                }
                CHECK(ground > 0 && tilemap_get(&level.map, col, ground - 1) == TILE_EMPTY);
                CHECK(tilemap_get(&level.map, col, ground - 1 - VILLAGE_TUNNEL_OPEN_ROWS) == TILE_BRICK);    /* the roof: the rooftop route above */
            }
            /* The Frosted Gate shows a first Icing Sniper, and the street has its folk. */
            int first_sniper = 9999;
            for (int i = 0; i < MAX_SNIPERS; i++) {
                const int col = (int)(level.snipers.items[i].feet.x / (float)TILE_SIZE);
                first_sniper = level.snipers.items[i].active && col < first_sniper ? col : first_sniper;
            }
            CHECK(first_sniper < (int)((float)level.map.cols * VILLAGE_ROOFTOPS_FROM_SHARE));
            CHECK(snipers_count(&level.snipers) >= 2 && grunts_count(&level.grunts) > 20);
            /* The gate is the street going on: no ceiling, no iron anywhere before the door grows; the arena has ledges. */
            for (int col = v.gate_first; col < level.map.cols; col++) {
                for (int row = 0; row < level.map.rows; row++) {
                    CHECK(tilemap_get(&level.map, col, row) != TILE_ROCK);
                }
            }
            bool ledge = false;
            for (int col = v.arena_first; col < level.map.cols; col++) {
                ledge = ledge || tilemap_get(&level.map, col, 8) == TILE_SHELF;
            }
            CHECK(ledge);
            /* Pits are syrup columns: the floor is missing at the bottom. */
            int syrup = 0;
            for (int col = 0; col < level.map.cols; col++) {
                syrup += (!tilemap_is_solid(&level.map, col, level.map.rows - 1)) ? 1 : 0;
            }
            CHECK(syrup > 100);                                                              /* Syrup Falls is full of it */
            int falls_syrup = 0;
            for (int col = v.falls_first; col < v.gate_first; col++) {
                falls_syrup += (!tilemap_is_solid(&level.map, col, level.map.rows - 1)) ? 1 : 0;
            }
            CHECK(falls_syrup * 4 > (v.gate_first - v.falls_first));                         /* at least a quarter of the Falls is syrup */
            level_free(&level);
        }
    }
}

/* ---- The Gumdrop Grunts ------------------------------------------------------------------------------ */

/* A street: a floor of `cols` tiles at the base. */
static void street(TileMap *map, int cols)
{
    tilemap_free(map);                                                 /* (a map from before, if there is one: a zeroed TileMap has none) */
    CHECK(tilemap_init(map, cols, 14));
    for (int col = 0; col < cols; col++) {
        tilemap_set(map, col, 12, TILE_GROUND);
        tilemap_set(map, col, 13, TILE_GROUND);
    }
}

static void test_grunts_are_placed_on_the_street_a_few_tiles_apart(void)
{
    TileMap map = { 0 };
    street(&map, 200);
    GruntField grunts;
    const int placed = grunts_place(&grunts, &map, 7u, 10, 190, 100);
    CHECK(placed > 6 && placed == grunts_count(&grunts));
    float last = -1000.0f;
    int colours[GRUNT_COLOURS] = { 0 };
    for (int i = 0; i < MAX_GRUNTS; i++) {
        const Grunt *grunt = &grunts.items[i];
        if (!grunt->active) {
            continue;
        }
        CHECK(grunt->body.pos.y + grunt->body.size.y == 12.0f * (float)TILE_SIZE);
        CHECK(grunt->body.pos.x - last >= (float)TILE_SIZE * 3.0f);
        CHECK(grunt->colour >= 0 && grunt->colour < GRUNT_COLOURS);
        colours[grunt->colour]++;
        last = grunt->body.pos.x;
    }
    int seen = 0;
    for (int c = 0; c < GRUNT_COLOURS; c++) {
        seen += colours[c] > 0 ? 1 : 0;
    }
    CHECK(seen >= 3);                                                  /* assorted colours */
    /* The same seed, the same street. */
    GruntField again;
    CHECK(grunts_place(&again, &map, 7u, 10, 190, 100) == placed);
    /* A closer gap puts more of them. */
    CHECK(grunts_place(&again, &map, 7u, 10, 190, 50) > placed);
    /* No floor, no grunts: and not under a low roof, nor on a roof it could not stand under. */
    TileMap pits;
    CHECK(tilemap_init(&pits, 60, 14));
    CHECK(grunts_place(&again, &pits, 7u, 0, 59, 100) == 0);
    for (int col = 0; col < 60; col++) {
        tilemap_set(&pits, col, 12, TILE_GROUND);
        tilemap_set(&pits, col, 11, col % 2 == 0 ? TILE_BRICK : TILE_EMPTY);       /* a ragged floor */
    }
    CHECK(grunts_place(&again, &pits, 7u, 0, 59, 100) == 0);
    TileMap low;
    street(&low, 60);
    for (int col = 0; col < 60; col++) {
        tilemap_set(&low, col, 10, TILE_BRICK);                                      /* one tile of air: too low */
    }
    CHECK(grunts_place(&again, &low, 7u, 0, 59, 100) == 0);
    TileMap cap;
    street(&cap, 60);
    for (int col = 0; col < 60; col++) {
        tilemap_set(&cap, col, 0, TILE_BRICK);
    }
    CHECK(grunts_place(&again, &cap, 7u, 0, 59, 100) > 0);
    TileMap ceiling;
    CHECK(tilemap_init(&ceiling, 60, 3));                                            /* the screen's top is a ceiling */
    for (int col = 0; col < 60; col++) {
        tilemap_set(&ceiling, col, 1, TILE_GROUND);
    }
    CHECK(grunts_place(&again, &ceiling, 7u, 0, 59, 100) == 0);
    tilemap_free(&pits);
    tilemap_free(&low);
    tilemap_free(&cap);
    tilemap_free(&ceiling);
    tilemap_free(&map);
}

static void test_a_full_field_takes_no_more_grunts(void)
{
    GruntField grunts;
    grunts_clear(&grunts);
    for (int i = 0; i < MAX_GRUNTS; i++) {
        CHECK(grunts_add(&grunts, (Vec2){ 100.0f + (float)i, 100.0f }, FACING_RIGHT, (uint32_t)i));
    }
    CHECK(!grunts_add(&grunts, (Vec2){ 5.0f, 5.0f }, FACING_LEFT, 1u));
    CHECK(grunts_count(&grunts) == MAX_GRUNTS);
}

static Grunt *one_grunt(GruntField *grunts, TileMap *map, int cols)
{
    street(map, cols);
    grunts_clear(grunts);
    CHECK(grunts_add(grunts, (Vec2){ (float)(cols / 2 * TILE_SIZE), 12.0f * (float)TILE_SIZE }, FACING_RIGHT, 3u));
    return &grunts->items[0];
}

static void test_a_grunt_ambles_about_its_start_and_turns_round(void)
{
    TileMap map = { 0 };
    GruntField grunts;
    Grunt *grunt = one_grunt(&grunts, &map, 80);
    const float home = grunt->home_x;
    bool left = false;
    bool right = false;
    int steps = 0;
    for (int i = 0; i < 20 * TICKS_PER_SECOND; i++) {
        grunts_update(&grunts, &map);
        steps += (grunt->events & GRUNT_EVENT_STEP) ? 1 : 0;
        CHECK(fabsf(grunt->body.pos.x + GRUNT_WIDTH / 2.0f - home) <= GRUNT_PATROL_RADIUS_PX + 6.0f);
        left = left || grunt->facing < 0;
        right = right || grunt->facing > 0;
        CHECK(grunt->body.pos.y + grunt->body.size.y == 12.0f * (float)TILE_SIZE);
    }
    CHECK(left && right && steps > 20);
    CHECK(fabsf(grunt_pose(grunt).stretch) <= 1.0f);
    tilemap_free(&map);
}

static void test_a_grunt_never_walks_off_a_ledge_and_turns_at_a_wall(void)
{
    TileMap map = { 0 };
    GruntField grunts;
    Grunt *grunt = one_grunt(&grunts, &map, 20);
    for (int col = 12; col < 20; col++) {                              /* a ledge at column 12 */
        tilemap_set(&map, col, 12, TILE_EMPTY);
        tilemap_set(&map, col, 13, TILE_EMPTY);
    }
    grunt->body.pos.x = 11.0f * (float)TILE_SIZE - GRUNT_WIDTH;
    grunt->home_x = grunt->body.pos.x + GRUNT_WIDTH / 2.0f;
    for (int i = 0; i < 10 * TICKS_PER_SECOND; i++) {
        grunts_update(&grunts, &map);
        CHECK(grunt->body.pos.x + GRUNT_WIDTH <= 12.0f * (float)TILE_SIZE + 3.0f);       /* (it turns as the front foot is at the edge: a pixel or two of overshoot) */
    }
    /* A wall: it comes up against it and goes back. */
    street(&map, 20);
    tilemap_set(&map, 12, 11, TILE_BRICK);
    tilemap_set(&map, 12, 10, TILE_BRICK);
    grunt->body.pos = (Vec2){ 11.0f * (float)TILE_SIZE - GRUNT_WIDTH, 12.0f * (float)TILE_SIZE - GRUNT_HEIGHT };
    grunt->home_x = 11.0f * (float)TILE_SIZE;
    grunt->facing = 1;
    bool turned = false;
    for (int i = 0; i < 4 * TICKS_PER_SECOND && !turned; i++) {
        grunts_update(&grunts, &map);
        turned = grunt->facing < 0;
        CHECK(grunt->body.pos.x + GRUNT_WIDTH <= 12.0f * (float)TILE_SIZE + 0.5f);
    }
    CHECK(turned);
    tilemap_free(&map);
}

static void test_a_stomp_flattens_a_grunt_and_a_blow_flings_it(void)
{
    TileMap map = { 0 };
    GruntField grunts;
    Grunt *grunt = one_grunt(&grunts, &map, 40);
    const Rect box = grunt_rect(grunt);
    CHECK(grunts_stomp(&grunts, (Rect){ 0.0f, 0.0f, 4.0f, 4.0f }) == 0);                     /* nowhere near */
    CHECK(grunts_stomp(&grunts, box) == 1 && grunt->state == GRUNT_FLUNG && grunt->body.vel.y < 0.0f && (grunt->events & GRUNT_EVENT_STOMPED));
    CHECK(grunts_stomp(&grunts, box) == 0 && grunts_strike(&grunts, box, 1) == 0 && grunts_freeze(&grunts, box) == 0);   /* once is enough */
    CHECK(grunts_touching(&grunts, box) < 0);                                                  /* harmless, flat */
    grunts_update(&grunts, &map);
    CHECK(grunt->active && grunt->state == GRUNT_FLUNG && grunt_pose(grunt).stretch == 1.0f);   /* thrown at once, as a struck penguin is: it never lies there first */
    for (int i = 0; i < 400 && grunt->active; i++) {
        grunts_update(&grunts, &map);
    }
    CHECK(!grunt->active && grunts_count(&grunts) == 0);
    /* A blow flings it, to the side it came from, and it is gone for good. */
    grunt = one_grunt(&grunts, &map, 40);
    CHECK(grunts_strike(&grunts, grunt_rect(grunt), -1) == 1 && grunt->state == GRUNT_FLUNG && grunt->body.vel.x < 0.0f);
    CHECK((grunt->events & GRUNT_EVENT_STRUCK) && grunt_pose(grunt).stretch == 1.0f);
    CHECK(grunts_touching(&grunts, grunt_rect(grunt)) < 0 && grunts_stomp(&grunts, grunt_rect(grunt)) == 0);
    for (int i = 0; i < 400 && grunt->active; i++) {
        grunts_update(&grunts, &map);
    }
    CHECK(!grunt->active);
    grunt = one_grunt(&grunts, &map, 40);
    CHECK(grunts_strike(&grunts, grunt_rect(grunt), 1) == 1 && grunt->body.vel.x > 0.0f);
    tilemap_free(&map);
}

static void test_the_ice_holds_a_grunt_still_and_harmless_then_lets_it_go(void)
{
    TileMap map = { 0 };
    GruntField grunts;
    Grunt *grunt = one_grunt(&grunts, &map, 40);
    for (int i = 0; i < 30; i++) {
        grunts_update(&grunts, &map);
    }
    CHECK(grunts_freeze(&grunts, grunt_rect(grunt)) == 1 && (grunt->events & GRUNT_EVENT_FROZEN));
    CHECK(grunts_freeze(&grunts, grunt_rect(grunt)) == 0);                                     /* already frozen */
    const Vec2 held = grunt->body.pos;
    CHECK(grunts_touching(&grunts, grunt_rect(grunt)) < 0);                                    /* a frozen grunt shoves no one */
    CHECK(grunt_pose(grunt).frozen > 0.9f);
    for (int i = 0; i < (int)(FREEZE_SECONDS * (float)TICKS_PER_SECOND) - 3; i++) {
        grunts_update(&grunts, &map);
        CHECK(grunt->body.pos.x == held.x && grunt_pose(grunt).stretch == 0.0f);
    }
    bool thawed = false;
    for (int i = 0; i < 12 && !thawed; i++) {
        grunts_update(&grunts, &map);
        thawed = (grunt->events & GRUNT_EVENT_THAWED) != 0;
    }
    CHECK(thawed);
    for (int i = 0; i < 30; i++) {
        grunts_update(&grunts, &map);
    }
    CHECK(grunt->body.pos.x != held.x);                                                         /* it ambles on */
    CHECK(grunts_touching(&grunts, grunt_rect(grunt)) == 0);
    tilemap_free(&map);
}


/* ---- The Icing Snipers -------------------------------------------------------------------------------- */

/* A house on the street: bricks `rows` high from column `first` to `last`. */
static void house(TileMap *map, int first, int last, int rows)
{
    for (int col = first; col <= last; col++) {
        for (int r = 0; r < rows; r++) {
            tilemap_set(map, col, 11 - r, TILE_BRICK);
        }
    }
}

static void test_snipers_stand_on_rooftops_and_never_on_the_street(void)
{
    TileMap map = { 0 };
    street(&map, 240);
    for (int first = 30; first < 220; first += 24) {
        house(&map, first, first + 4, 2);                              /* houses: bricks two tiles high */
    }
    house(&map, 100, 100, 3);                                          /* a chimney: too narrow a perch */
    SniperField snipers;
    const int placed = snipers_place(&snipers, &map, 7u, 3, 230, 100);
    CHECK(placed >= 2 && placed == snipers_count(&snipers));
    for (int i = 0; i < MAX_SNIPERS; i++) {
        const Sniper *sniper = &snipers.items[i];
        if (!sniper->active) {
            continue;
        }
        const int col = (int)(sniper->feet.x / (float)TILE_SIZE);
        const int row = (int)(sniper->feet.y / (float)TILE_SIZE);
        CHECK(tilemap_get(&map, col, row) == TILE_BRICK);              /* on a roof... */
        CHECK(tilemap_get(&map, col, row - 1) == TILE_EMPTY);          /* ...in the open */
        CHECK(col >= 3 + SNIPER_FIRST_FROM_COL);                       /* not at the very start */
        CHECK(sniper->gap >= SNIPER_FIRE_GAP * 0.79f && sniper->gap <= SNIPER_FIRE_GAP * 1.21f);   /* a rhythm of its own */
    }
    SniperField again;
    CHECK(snipers_place(&again, &map, 7u, 3, 230, 100) == placed);
    CHECK(snipers_place(&again, &map, 7u, 3, 230, 50) >= placed);
    /* A bare street; ground up there (not a roof); a ragged top; the top of the screen. */
    TileMap odd = { 0 };
    street(&odd, 100);
    CHECK(snipers_place(&again, &odd, 7u, 3, 90, 100) == 0);
    for (int col = 40; col <= 60; col++) {
        tilemap_set(&odd, col, 10, TILE_GROUND);
    }
    CHECK(snipers_place(&again, &odd, 7u, 3, 90, 100) == 0);
    street(&odd, 100);
    for (int col = 40; col <= 60; col++) {
        tilemap_set(&odd, col, col % 2 == 0 ? 10 : 9, TILE_BRICK);
    }
    CHECK(snipers_place(&again, &odd, 7u, 3, 90, 100) == 0);
    for (int col = 0; col < 100; col++) {
        tilemap_set(&odd, col, 1, TILE_BRICK);
        tilemap_set(&odd, col, 9, TILE_EMPTY);
        tilemap_set(&odd, col, 10, TILE_EMPTY);
    }
    CHECK(snipers_place(&again, &odd, 7u, 3, 90, 100) == 0);
    /* A roof with ladders rising over it is not open air: no perch. */
    street(&odd, 100);
    for (int col = 40; col <= 60; col++) {
        tilemap_set(&odd, col, 10, TILE_BRICK);
    }
    CHECK(snipers_place(&again, &odd, 7u, 3, 90, 100) >= 1);                         /* (the same roof, bare, is a perch) */
    for (int col = 40; col <= 60; col++) {
        tilemap_set(&odd, col, 9, TILE_LADDER);
    }
    for (int col = 0; col < 100; col++) {
        tilemap_set(&odd, col, 1, TILE_EMPTY);
    }
    CHECK(snipers_place(&again, &odd, 7u, 3, 90, 100) == 0);
    tilemap_free(&odd);
    tilemap_free(&map);
}

static void test_a_full_field_takes_no_more_snipers(void)
{
    SniperField snipers;
    snipers_clear(&snipers);
    for (int i = 0; i < MAX_SNIPERS; i++) {
        CHECK(snipers_add(&snipers, (Vec2){ 100.0f + (float)i, 100.0f }, FACING_RIGHT, (uint32_t)i));
    }
    CHECK(!snipers_add(&snipers, (Vec2){ 5.0f, 5.0f }, FACING_LEFT, 1u));
}

#define POST_X (20.0f * (float)TILE_SIZE)
#define POST_Y (10.0f * (float)TILE_SIZE)
#define STREET_Y (12.0f * (float)TILE_SIZE)
static const Rect NO_BODY = { -9999.0f, -9999.0f, 12.0f, 22.0f };
static const Vec2 OUT_OF_RANGE = { 70.0f * (float)TILE_SIZE, STREET_Y };

/* One soldier on a roof two tiles over a street. */
static Sniper *one_sniper(SniperField *snipers, TileMap *map)
{
    street(map, 80);
    snipers_clear(snipers);
    CHECK(snipers_add(snipers, (Vec2){ POST_X, POST_Y }, FACING_RIGHT, 5u));
    return &snipers->items[0];
}

static void test_a_sniper_watches_fires_on_its_own_rhythm_and_has_no_warning(void)
{
    TileMap map = { 0 };
    SniperField snipers;
    Sniper *sniper = one_sniper(&snipers, &map);
    for (int i = 0; i < 5 * TICKS_PER_SECOND; i++) {
        CHECK(snipers_update(&snipers, &map, OUT_OF_RANGE, NO_BODY) == 0 && snipers_blobs_flying(&snipers) == 0);
    }
    CHECK(sniper->countdown == SNIPER_FIRST_DELAY && sniper_pose(sniper).kick == 0.0f);
    /* In range: it turns to him, fires SNIPER_FIRST_DELAY later, then every `gap` seconds. */
    const Vec2 near = { POST_X - 64.0f, STREET_Y };
    int shots = 0;
    int first_shot = -1;
    int last_shot = -1;
    float gaps = 0.0f;
    for (int i = 0; i < 12 * TICKS_PER_SECOND; i++) {
        (void)snipers_update(&snipers, &map, near, NO_BODY);
        CHECK(sniper->facing == -1);
        if (sniper->events & SNIPER_EVENT_FIRE) {
            shots++;
            first_shot = first_shot < 0 ? i : first_shot;
            gaps += last_shot < 0 ? 0.0f : (float)(i - last_shot) / (float)TICKS_PER_SECOND;
            last_shot = i;
            CHECK(sniper_pose(sniper).kick > 0.95f);                  /* it kicks back */
        }
    }
    const int delay = (int)(SNIPER_FIRST_DELAY * (float)TICKS_PER_SECOND);
    CHECK(first_shot >= delay - 1 && first_shot <= delay + 1);
    CHECK(shots >= 3 && fabsf(gaps / (float)(shots - 1) - sniper->gap) < 0.05f);
    /* A shot already in the air does not stop the next one: it takes the next free slot. */
    snipers.blobs[0] = (IcingBlob){ .active = true, .pos = { 5.0f, 5.0f }, .vel = { 0.0f, 0.0f } };
    sniper->countdown = 0.0f;
    (void)snipers_update(&snipers, &map, near, NO_BODY);
    CHECK((sniper->events & SNIPER_EVENT_FIRE) && snipers.blobs[1].active);
    snipers.blobs[0].active = false;
    snipers.blobs[1].active = false;
    (void)snipers_update(&snipers, &map, (Vec2){ POST_X + 64.0f, STREET_Y }, NO_BODY);
    CHECK(sniper->facing == 1);                                         /* and the other way round on the other side */
    /* Out of range beyond, above and below: it holds fire and starts afresh. */
    const Vec2 outside[] = { { POST_X + SNIPER_RANGE_PX + 8.0f, STREET_Y }, { POST_X, POST_Y - SNIPER_RANGE_UP_PX - 8.0f },
                             { POST_X, POST_Y + SNIPER_RANGE_DOWN_PX + 8.0f } };
    for (size_t i = 0; i < sizeof outside / sizeof outside[0]; i++) {
        sniper->countdown = 0.0f;
        (void)snipers_update(&snipers, &map, outside[i], NO_BODY);
        CHECK(!(sniper->events & SNIPER_EVENT_FIRE) && sniper->countdown == SNIPER_FIRST_DELAY);
    }
    tilemap_free(&map);
}

static void test_a_blob_is_a_slow_arc_that_lands_where_he_stood_and_leaves_a_patch(void)
{
    TileMap map = { 0 };
    SniperField snipers;
    Sniper *sniper = one_sniper(&snipers, &map);
    const Vec2 target = { POST_X + 7.0f * (float)TILE_SIZE, STREET_Y };
    sniper->countdown = 0.0f;
    (void)snipers_update(&snipers, &map, target, NO_BODY);
    CHECK((sniper->events & SNIPER_EVENT_FIRE) && snipers_blobs_flying(&snipers) == 1);
    const IcingBlob *blob = &snipers.blobs[0];
    CHECK(blob->vel.x > 0.0f && blob->vel.x <= ICING_BLOB_SPEED_X * 1.5f);          /* slow: he can see it come */
    CHECK(blob->vel.y < 0.0f);                                                       /* lobbed up */
    sniper->countdown = 99.0f;
    float highest = blob->pos.y;
    int ticks = 0;
    int splats = 0;
    while (ticks < 4 * TICKS_PER_SECOND && !blob->dead) {
        (void)snipers_update(&snipers, &map, target, NO_BODY);
        highest = blob->pos.y < highest ? blob->pos.y : highest;
        splats += (blob->events & BLOB_EVENT_SPLAT) ? 1 : 0;
        ticks++;
    }
    CHECK(splats == 1 && blob->dead && snipers_blobs_flying(&snipers) == 0);
    CHECK(fabsf(blob->pos.x - target.x) < 8.0f);                                    /* it lands where he stood */
    CHECK(highest < POST_Y - 8.0f);                                       /* up and over: an arc */
    CHECK((float)ticks / (float)TICKS_PER_SECOND >= ICING_BLOB_FLIGHT_MIN - 0.1f);
    CHECK(snipers.patches[0].active && fabsf(snipers.patches[0].x - target.x) < 8.0f && snipers.patches[0].y == STREET_Y);
    const Rect standing = { target.x - 6.0f, target.y - 22.0f, 12.0f, 22.0f };
    CHECK(snipers_patch_touching(&snipers, standing));
    CHECK(!snipers_patch_touching(&snipers, (Rect){ target.x + 80.0f, target.y - 22.0f, 12.0f, 22.0f }));
    CHECK(!snipers_patch_touching(&snipers, (Rect){ target.x - 6.0f, target.y - 70.0f, 12.0f, 22.0f }));   /* above it: no */
    (void)snipers_update(&snipers, &map, target, NO_BODY);
    CHECK(!blob->active);                                                            /* reported once, then gone */
    for (int i = 0; i < (int)(STICKY_PATCH_SECONDS * (float)TICKS_PER_SECOND) + 4; i++) {
        (void)snipers_update(&snipers, &map, OUT_OF_RANGE, NO_BODY);
    }
    CHECK(!snipers.patches[0].active && !snipers_patch_touching(&snipers, standing));
    tilemap_free(&map);
}

static void test_a_blob_that_lands_on_him_sticks_and_one_that_hits_a_wall_or_a_roof_only_splats(void)
{
    TileMap map = { 0 };
    SniperField snipers;
    (void)one_sniper(&snipers, &map);
    const Rect body = { 296.0f, 140.0f, 12.0f, 22.0f };
    snipers.blobs[0] = (IcingBlob){ .active = true, .pos = { 300.0f, 150.0f } };
    CHECK(snipers_update(&snipers, &map, OUT_OF_RANGE, body) == 1);
    CHECK((snipers.blobs[0].events & BLOB_EVENT_STUCK) && snipers.blobs[0].dead && !snipers.patches[0].active);
    /* Against a wall: it splats and leaves no patch. */
    house(&map, 40, 44, 3);
    snipers_clear(&snipers);
    snipers.blobs[0] = (IcingBlob){ .active = true, .pos = { 40.0f * (float)TILE_SIZE - 6.0f, 10.5f * (float)TILE_SIZE }, .vel = { 120.0f, -20.0f } };
    for (int i = 0; i < 20 && !snipers.blobs[0].dead; i++) {
        (void)snipers_update(&snipers, &map, OUT_OF_RANGE, NO_BODY);
    }
    CHECK((snipers.blobs[0].events & BLOB_EVENT_SPLAT) && snipers.blobs[0].dead);
    CHECK(!snipers.patches[0].active);
    /* Up into a roof, the same. */
    snipers_clear(&snipers);
    snipers.blobs[0] = (IcingBlob){ .active = true, .pos = { 42.0f * (float)TILE_SIZE, 11.0f * (float)TILE_SIZE + 12.0f }, .vel = { 0.0f, -200.0f } };
    for (int i = 0; i < 20 && !snipers.blobs[0].dead; i++) {
        (void)snipers_update(&snipers, &map, OUT_OF_RANGE, NO_BODY);
    }
    CHECK(snipers.blobs[0].dead || snipers.blobs[0].events == 0);
    /* Too long in the air, or lost in a pit: gone without a sound. */
    snipers_clear(&snipers);
    snipers.blobs[0] = (IcingBlob){ .active = true, .pos = { 60.0f * (float)TILE_SIZE, 20.0f }, .vel = { 0.0f, -300.0f }, .age = ICING_BLOB_LIFE };
    (void)snipers_update(&snipers, &map, OUT_OF_RANGE, NO_BODY);
    CHECK(!snipers.blobs[0].active && snipers.blobs[0].events == 0);
    snipers.blobs[1] = (IcingBlob){ .active = true, .pos = { 70.0f * (float)TILE_SIZE, tilemap_pixel_height(&map) - 1.0f }, .vel = { 0.0f, 300.0f } };
    tilemap_set(&map, 70, 12, TILE_EMPTY);
    tilemap_set(&map, 70, 13, TILE_EMPTY);
    (void)snipers_update(&snipers, &map, OUT_OF_RANGE, NO_BODY);
    CHECK(!snipers.blobs[1].active && snipers.blobs[1].events == 0);
    tilemap_free(&map);
}

static void test_the_oldest_patch_makes_room_for_a_new_one(void)
{
    TileMap map = { 0 };
    SniperField snipers;
    (void)one_sniper(&snipers, &map);
    for (int i = 0; i < MAX_STICKY_PATCHES; i++) {
        snipers.patches[i] = (StickyPatch){ true, 100.0f + (float)i * 30.0f, STREET_Y, 3.0f + (float)(MAX_STICKY_PATCHES - i) };   /* the last has least life */
    }
    snipers.blobs[0] = (IcingBlob){ .active = true, .pos = { 600.0f, STREET_Y - 8.0f }, .vel = { 0.0f, 120.0f } };
    for (int i = 0; i < 30 && !snipers.blobs[0].dead; i++) {
        (void)snipers_update(&snipers, &map, OUT_OF_RANGE, NO_BODY);
    }
    CHECK(snipers.blobs[0].dead);
    CHECK(fabsf(snipers.patches[MAX_STICKY_PATCHES - 1].x - 600.0f) < 8.0f);                /* the one with least life left was taken */
    tilemap_free(&map);
}

static void test_a_blow_throws_a_sniper_away_and_the_ice_stops_it_firing(void)
{
    TileMap map = { 0 };
    SniperField snipers;
    Sniper *sniper = one_sniper(&snipers, &map);
    const Rect box = sniper_rect(sniper);
    CHECK(snipers_strike(&snipers, (Rect){ 0.0f, 0.0f, 4.0f, 4.0f }) == 0);
    CHECK(snipers_freeze(&snipers, (Rect){ 0.0f, 0.0f, 4.0f, 4.0f }) == 0);
    /* Frozen: it holds, does not fire, shoves no one. */
    sniper->countdown = 0.0f;
    CHECK(snipers_freeze(&snipers, box) == 1 && (sniper->events & SNIPER_EVENT_FROZEN) && snipers_freeze(&snipers, box) == 0);
    CHECK(snipers_touching(&snipers, box) < 0 && sniper_pose(sniper).frozen > 0.9f);
    for (int i = 0; i < (int)(FREEZE_SECONDS * (float)TICKS_PER_SECOND) - 3; i++) {
        (void)snipers_update(&snipers, &map, (Vec2){ POST_X - 64.0f, STREET_Y }, NO_BODY);
        CHECK(snipers_blobs_flying(&snipers) == 0 && sniper->countdown == 0.0f);
    }
    bool thawed = false;
    for (int i = 0; i < 12 && !thawed; i++) {
        (void)snipers_update(&snipers, &map, OUT_OF_RANGE, NO_BODY);
        thawed = (sniper->events & SNIPER_EVENT_THAWED) != 0;
    }
    CHECK(thawed && snipers_touching(&snipers, box) == 0);
    /* A blow: it is thrown away from it at that instant (harmless, once), and gone once it is out of sight. */
    CHECK(snipers_strike(&snipers, box) == 1 && sniper->state == SNIPER_FLUNG && (sniper->events & SNIPER_EVENT_STRUCK));
    CHECK(sniper->fly.vel.y < 0.0f && sniper->fly.vel.x != 0.0f);                       /* in flight from the instant of the blow: no lying about */
    CHECK(snipers_strike(&snipers, box) == 0 && snipers_freeze(&snipers, box) == 0 && snipers_touching(&snipers, box) < 0);
    const float fly_from = sniper->feet.y;
    (void)snipers_update(&snipers, &map, (Vec2){ POST_X - 64.0f, STREET_Y }, NO_BODY);
    CHECK(sniper->active && sniper->feet.y < fly_from - 2.0f && snipers_blobs_flying(&snipers) == 0);
    for (int i = 0; i < 400 && sniper->active; i++) {
        (void)snipers_update(&snipers, &map, OUT_OF_RANGE, NO_BODY);
    }
    CHECK(!sniper->active && snipers_count(&snipers) == 0);
    /* A frozen one that is struck is thrown at once. */
    sniper = one_sniper(&snipers, &map);
    CHECK(snipers_freeze(&snipers, sniper_rect(sniper)) == 1);
    sniper->frozen = 0.0f;
    CHECK(snipers_strike(&snipers, sniper_rect(sniper)) == 1 && sniper->frozen == 0.0f);
    tilemap_free(&map);
}


/* ---- The Candy Cane Crushers -------------------------------------------------------------------------- */

/* A bank: street from column 0 to `pit` - 1, syrup from `pit` for four columns, street again. */
static void bank(TileMap *map, int cols, int pit)
{
    street(map, cols);
    for (int col = pit; col < pit + 4; col++) {
        tilemap_set(map, col, 12, TILE_EMPTY);
        tilemap_set(map, col, 13, TILE_EMPTY);
    }
}

static void test_crushers_guard_the_banks_of_the_syrup(void)
{
    TileMap map = { 0 };
    bank(&map, 300, 150);
    for (int pit = 60; pit < 290; pit += 60) {
        for (int col = pit; col < pit + 4; col++) {
            tilemap_set(&map, col, 12, TILE_EMPTY);
            tilemap_set(&map, col, 13, TILE_EMPTY);
        }
    }
    CrusherField crushers;
    const int placed = crushers_place(&crushers, &map, 9u, 10, 290, 100);
    CHECK(placed >= 3 && placed == crushers_count(&crushers));
    for (int i = 0; i < MAX_CRUSHERS; i++) {
        const Crusher *c = &crushers.items[i];
        if (!c->active) {
            continue;
        }
        const int col = (int)((c->body.pos.x + CRUSHER_WIDTH / 2.0f) / (float)TILE_SIZE);
        bool pit_near = false;
        for (int dc = -CRUSHER_BANK_COLS; dc <= CRUSHER_BANK_COLS; dc++) {
            pit_near = pit_near || !tilemap_is_solid(&map, col + dc, 12);
        }
        CHECK(pit_near);                                                         /* it stands guard at a pit */
        CHECK(c->body.pos.y + c->body.size.y == 12.0f * (float)TILE_SIZE && c->hp == CRUSHER_HP);
    }
    CrusherField again;
    CHECK(crushers_place(&again, &map, 9u, 10, 290, 100) == placed);
    CHECK(crushers_place(&again, &map, 9u, 10, 290, 50) >= placed);
    /* A street with no pit, a ragged one, and one under a low roof: none. */
    street(&map, 100);
    CHECK(crushers_place(&again, &map, 9u, 3, 90, 100) == 0);
    bank(&map, 100, 50);
    tilemap_set(&map, 47, 11, TILE_BRICK);                                       /* a bump in the street */
    tilemap_set(&map, 45, 11, TILE_BRICK);
    tilemap_set(&map, 44, 11, TILE_BRICK);
    for (int col = 36; col <= 49; col++) {
        tilemap_set(&map, col, 11, col % 2 == 0 ? TILE_BRICK : TILE_EMPTY);
    }
    for (int col = 0; col < 100; col++) {
        tilemap_set(&map, col, 8, TILE_BRICK);                                   /* a roof: only two rows of air over the whole street */
    }
    CHECK(crushers_place(&again, &map, 9u, 3, 90, 100) == 0);
    tilemap_free(&map);
}

static void test_a_full_field_takes_no_more_crushers(void)
{
    CrusherField crushers;
    crushers_clear(&crushers);
    for (int i = 0; i < MAX_CRUSHERS; i++) {
        CHECK(crushers_add(&crushers, (Vec2){ 100.0f + (float)i, 100.0f }, FACING_RIGHT));
    }
    CHECK(!crushers_add(&crushers, (Vec2){ 5.0f, 5.0f }, FACING_LEFT));
}

static Crusher *one_crusher(CrusherField *crushers, TileMap *map)
{
    bank(map, 100, 70);
    crushers_clear(crushers);
    CHECK(crushers_add(crushers, (Vec2){ 50.0f * (float)TILE_SIZE, STREET_Y }, FACING_RIGHT));
    return &crushers->items[0];
}

static void test_a_crusher_hops_on_its_point_and_every_landing_sends_a_shockwave_each_way(void)
{
    TileMap map = { 0 };
    CrusherField crushers;
    Crusher *crusher = one_crusher(&crushers, &map);
    const float far_x = 5.0f * (float)TILE_SIZE;
    int hops = 0;
    int lands = 0;
    float highest = crusher->body.pos.y;
    int crouch_ticks = 0;
    int longest_crouch = 0;
    for (int i = 0; i < 6 * TICKS_PER_SECOND; i++) {
        crushers_update(&crushers, &map, far_x);
        hops += (crusher->events & CRUSHER_EVENT_HOP) ? 1 : 0;
        if (crusher->events & CRUSHER_EVENT_LAND) {
            lands++;
            CHECK(crushers_shocks_running(&crushers) >= 2 && crusher->body.pos.y + crusher->body.size.y == STREET_Y);
        }
        highest = crusher->body.pos.y < highest ? crusher->body.pos.y : highest;
        crouch_ticks = crusher->state == CRUSHER_CROUCHING ? crouch_ticks + 1 : 0;
        longest_crouch = crouch_ticks > longest_crouch ? crouch_ticks : longest_crouch;
    }
    CHECK(hops >= 5 && lands >= 4);
    CHECK(highest < STREET_Y - CRUSHER_HEIGHT - 20.0f);                         /* it springs about 28 px */
    CHECK(longest_crouch >= (int)(CRUSHER_CROUCH_TIME * (float)TICKS_PER_SECOND) - 1);   /* it gathers for the crouch every time */
    CHECK(crusher_pose(crusher).stretch >= -1.0f && crusher_pose(crusher).stretch <= 1.0f);
    tilemap_free(&map);
}

static void test_a_crusher_drifts_toward_him_stays_near_its_patch_and_never_hops_off_a_bank(void)
{
    TileMap map = { 0 };
    CrusherField crushers;
    Crusher *crusher = one_crusher(&crushers, &map);
    const float home = crusher->home_x;
    /* He is to the right, in sight: it drifts that way. */
    for (int i = 0; i < 4 * TICKS_PER_SECOND; i++) {
        crushers_update(&crushers, &map, home + 100.0f);
    }
    CHECK(crusher->facing == 1 && crusher->body.pos.x + CRUSHER_WIDTH / 2.0f > home + 20.0f);
    /* Out of sight: it patrols about its patch, turning at the radius. */
    crushers_clear(&crushers);
    CHECK(crushers_add(&crushers, (Vec2){ home, STREET_Y }, FACING_RIGHT));
    crusher = &crushers.items[0];
    bool left = false;
    bool right = false;
    for (int i = 0; i < 30 * TICKS_PER_SECOND; i++) {
        crushers_update(&crushers, &map, home + 5000.0f);
        left = left || crusher->facing < 0;
        right = right || crusher->facing > 0;
        CHECK(fabsf(crusher->body.pos.x + CRUSHER_WIDTH / 2.0f - home) <= CRUSHER_PATROL_RADIUS_PX + 20.0f);
    }
    CHECK(left && right);
    /* On the brink of the syrup it stays: it will not hop over the edge. */
    crushers_clear(&crushers);
    CHECK(crushers_add(&crushers, (Vec2){ 69.5f * (float)TILE_SIZE, STREET_Y }, FACING_RIGHT));
    crusher = &crushers.items[0];
    for (int i = 0; i < 8 * TICKS_PER_SECOND; i++) {
        crushers_update(&crushers, &map, 90.0f * (float)TILE_SIZE);
        CHECK(crusher->body.pos.x + CRUSHER_WIDTH / 2.0f < 70.0f * (float)TILE_SIZE + 4.0f && crusher->active);
    }
    /* A wall in its way stops its drift. */
    street(&map, 100);
    tilemap_set(&map, 51, 11, TILE_BRICK);
    tilemap_set(&map, 51, 10, TILE_BRICK);
    tilemap_set(&map, 51, 9, TILE_BRICK);
    tilemap_set(&map, 51, 8, TILE_BRICK);
    tilemap_set(&map, 51, 7, TILE_BRICK);
    crushers_clear(&crushers);
    CHECK(crushers_add(&crushers, (Vec2){ 50.0f * (float)TILE_SIZE + 4.0f, STREET_Y }, FACING_RIGHT));
    crusher = &crushers.items[0];
    for (int i = 0; i < 6 * TICKS_PER_SECOND; i++) {
        crushers_update(&crushers, &map, 90.0f * (float)TILE_SIZE);
        CHECK(crusher->body.pos.x + CRUSHER_WIDTH <= 51.0f * (float)TILE_SIZE + 0.5f);
    }
    tilemap_free(&map);
}

static void test_a_shockwave_runs_along_the_street_and_stops_at_a_wall_or_its_range(void)
{
    TileMap map = { 0 };
    CrusherField crushers;
    (void)one_crusher(&crushers, &map);
    crushers.shocks[0] = (Shockwave){ true, 600.0f, STREET_Y, 1, 0.0f };
    crushers.shocks[1] = (Shockwave){ true, 600.0f, STREET_Y, -1, 0.0f };
    const Rect low = { 640.0f, STREET_Y - 6.0f, 12.0f, 6.0f };                    /* a body down at the street: it is caught... */
    const Rect high = { 640.0f, STREET_Y - 30.0f, 12.0f, 22.0f };                 /* ...one that has jumped is not */
    int caught = 0;
    int cleared = 0;
    for (int i = 0; i < 2 * TICKS_PER_SECOND; i++) {
        crushers.items[0].active = false;
        crushers_update(&crushers, &map, 0.0f);
        caught += crushers_shock_touching(&crushers, low) == 0 ? 1 : 0;
        cleared += crushers_shock_touching(&crushers, high) < 0 ? 1 : 0;
    }
    CHECK(caught > 0 && cleared == 2 * TICKS_PER_SECOND);
    CHECK(crushers_shocks_running(&crushers) == 0);                                 /* they ran their range and are gone */
    /* A wall stops one before its range. */
    tilemap_set(&map, 40, 11, TILE_BRICK);
    crushers.shocks[0] = (Shockwave){ true, 40.0f * (float)TILE_SIZE - 20.0f, STREET_Y, 1, 0.0f };
    for (int i = 0; i < 40 && crushers.shocks[0].active; i++) {
        crushers_update(&crushers, &map, 0.0f);
    }
    CHECK(!crushers.shocks[0].active && crushers.shocks[0].travelled < CRUSHER_SHOCK_RANGE_PX);
    CHECK(crushers_shock_touching(&crushers, low) < 0);
    /* A full field of shockwaves drops the newest quietly. */
    CrusherField full;
    crushers_clear(&full);
    for (int i = 0; i < MAX_SHOCKWAVES; i++) {
        full.shocks[i] = (Shockwave){ true, 100.0f, STREET_Y, 1, 0.0f };
    }
    CHECK(crushers_add(&full, (Vec2){ 50.0f * (float)TILE_SIZE, STREET_Y }, FACING_RIGHT));
    full.items[0].state = CRUSHER_HOPPING;
    full.items[0].body.pos.y -= 2.0f;
    full.items[0].body.vel.y = 100.0f;
    for (int i = 0; i < 10; i++) {
        crushers_update(&full, &map, 0.0f);
    }
    CHECK(crushers_shocks_running(&full) <= MAX_SHOCKWAVES);
    tilemap_free(&map);
}

static void test_a_crusher_is_tough_two_hits_break_it_one_at_a_time(void)
{
    TileMap map = { 0 };
    CrusherField crushers;
    Crusher *crusher = one_crusher(&crushers, &map);
    const Rect box = crusher_rect(crusher);
    CHECK(crushers_hit(&crushers, (Rect){ 0.0f, 0.0f, 4.0f, 4.0f }, 1) == 0 && crushers_freeze(&crushers, (Rect){ 0.0f, 0.0f, 4.0f, 4.0f }) == 0);
    CHECK(crushers_hit(&crushers, box, 1) == 1 && crusher->hp == CRUSHER_HP - 1 && (crusher->events & CRUSHER_EVENT_HIT) && crusher->state != CRUSHER_FLUNG);
    CHECK(crushers_hit(&crushers, box, 1) == 0 && crusher->hp == CRUSHER_HP - 1);       /* the same blow, the same flash: once */
    CHECK(crusher_pose(crusher).flash > 0.9f);
    for (int i = 0; i < (int)(CRUSHER_HIT_FLASH * (float)TICKS_PER_SECOND) + 2; i++) {
        crushers_update(&crushers, &map, 0.0f);
        crusher->body.pos.x = box.x;                                                    /* (hold it where it was struck) */
    }
    CHECK(crusher_pose(crusher).flash == 0.0f);
    crusher->body.pos = (Vec2){ box.x, box.y };
    crusher->state = CRUSHER_CROUCHING;
    CHECK(crushers_hit(&crushers, crusher_rect(crusher), -1) == 1 && crusher->state == CRUSHER_FLUNG && (crusher->events & CRUSHER_EVENT_BROKEN));
    CHECK(crusher->body.vel.x < 0.0f && crusher_pose(crusher).stretch == 1.0f);
    CHECK(crushers_touching(&crushers, crusher_rect(crusher)) < 0 && crushers_hit(&crushers, crusher_rect(crusher), 1) == 0 && crushers_freeze(&crushers, crusher_rect(crusher)) == 0);
    for (int i = 0; i < 400 && crusher->active; i++) {
        crushers_update(&crushers, &map, 0.0f);
    }
    CHECK(!crusher->active && crushers_count(&crushers) == 0);
    /* Broken to the right as well. */
    crusher = one_crusher(&crushers, &map);
    crusher->hp = 1;
    CHECK(crushers_hit(&crushers, crusher_rect(crusher), 1) == 1 && crusher->body.vel.x > 0.0f);
    tilemap_free(&map);
}

static void test_the_ice_holds_a_crusher_still_and_harmless_then_lets_it_go(void)
{
    TileMap map = { 0 };
    CrusherField crushers;
    Crusher *crusher = one_crusher(&crushers, &map);
    crusher->timer = CRUSHER_CROUCH_TIME - 0.05f;
    CHECK(crushers_freeze(&crushers, crusher_rect(crusher)) == 1 && (crusher->events & CRUSHER_EVENT_FROZEN) && crushers_freeze(&crushers, crusher_rect(crusher)) == 0);
    CHECK(crushers_touching(&crushers, crusher_rect(crusher)) < 0 && crusher_pose(crusher).frozen > 0.9f);
    const Vec2 held = crusher->body.pos;
    for (int i = 0; i < (int)(FREEZE_SECONDS * (float)TICKS_PER_SECOND) - 3; i++) {
        crushers_update(&crushers, &map, 0.0f);
        CHECK(crusher->body.pos.y == held.y && crusher->state == CRUSHER_CROUCHING);
    }
    bool thawed = false;
    for (int i = 0; i < 12 && !thawed; i++) {
        crushers_update(&crushers, &map, 0.0f);
        thawed = (crusher->events & CRUSHER_EVENT_THAWED) != 0;
    }
    CHECK(thawed && crushers_touching(&crushers, crusher_rect(crusher)) == 0);
    /* A blow on a frozen one breaks the ice and counts. */
    CHECK(crushers_freeze(&crushers, crusher_rect(crusher)) == 1);
    CHECK(crushers_hit(&crushers, crusher_rect(crusher), 1) == 1 && crusher->frozen == 0.0f);
    tilemap_free(&map);
}

static Crusher *put_crusher(Game *game, Vec2 feet)
{
    crushers_clear(&game->crushers);
    CHECK(crushers_add(&game->crushers, feet, FACING_RIGHT));
    game->crushers.items[0].home_x = feet.x;
    return &game->crushers.items[0];
}

static void test_every_blow_is_a_hit_on_a_crusher_and_it_and_its_shockwave_shove_him(void)
{
    Game game;
    village_game(&game);
    flatten(&game);
    crushers_clear(&game.crushers);
    run_for(&game, 0u, 4);
    const Rect now = body_rect(&game.player.body);
    /* The fist. */
    Crusher *crusher = put_crusher(&game, (Vec2){ now.x + now.w + 10.0f, now.y + now.h });
    game.player.punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
    game.player.facing = FACING_RIGHT;
    game_update_crushers(&game);
    CHECK(crusher->hp == CRUSHER_HP - 1);
    /* The somersault: the body and the box it falls with. */
    game.player.punch_timer = 0.0f;
    crusher = put_crusher(&game, (Vec2){ now.x + 6.0f, now.y + now.h });
    game.player.somersaulting = true;
    game.player.body.vel.x = -20.0f;
    game_update_crushers(&game);
    CHECK(crusher->hp == CRUSHER_HP - 1);
    game.player.body.pos.y -= 60.0f;
    game.player.body.vel = (Vec2){ 0.0f, 200.0f };
    Rect stomp;
    CHECK(player_stomp_rect(&game.player, &stomp));
    crusher = put_crusher(&game, (Vec2){ stomp.x + stomp.w / 2.0f, stomp.y + stomp.h + 24.0f });
    game_update_crushers(&game);
    CHECK(crusher->hp == CRUSHER_HP - 1);
    game.player.somersaulting = false;
    game.player.body.pos.y += 60.0f;
    /* The boomerang and a fireball. */
    crusher = put_crusher(&game, (Vec2){ 200.0f, STREET_Y });
    game.player.has_boomerang = true;
    game.player.boomerang = (Boomerang){ .flying = true, .dir = 1, .pos = { 200.0f, STREET_Y - 10.0f } };
    game_update_crushers(&game);
    CHECK(crusher->hp == CRUSHER_HP - 1);
    game.player.boomerang.flying = false;
    crusher = put_crusher(&game, (Vec2){ 300.0f, STREET_Y });
    CHECK(fireball_launch(&game.fireball, (Vec2){ 296.0f, STREET_Y - 10.0f }, 1));
    game_update_crushers(&game);
    CHECK(crusher->hp == CRUSHER_HP - 1 && (game.fireball.events & FIREBALL_EVENT_STRUCK));
    /* The Icy Sword freezes it instead. */
    crusher = put_crusher(&game, (Vec2){ now.x + now.w + 10.0f, now.y + now.h });
    game.player.punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
    game.player.facing = FACING_RIGHT;
    game.player.sword_hits = ICY_SWORD_HITS;
    game_update_icy_sword(&game);
    game_update_crushers(&game);
    CHECK(crusher->frozen > 0.0f && crusher->hp == CRUSHER_HP);
    game_free(&game);
    /* Walking into one shoves him; so does a shockwave running under him. */
    village_game(&game);
    flatten(&game);
    crushers_clear(&game.crushers);
    run_for(&game, 0u, 4);
    const Rect body = body_rect(&game.player.body);
    (void)put_crusher(&game, (Vec2){ body.x + body.w / 2.0f - 4.0f, body.y + body.h });
    game_update(&game, &(Input){ 0 });
    CHECK(game.player.stagger_timer > 0.0f);
    game_free(&game);
    village_game(&game);
    flatten(&game);
    crushers_clear(&game.crushers);
    run_for(&game, 0u, 20);
    const Rect standing = body_rect(&game.player.body);
    game.crushers.shocks[0] = (Shockwave){ true, standing.x + standing.w / 2.0f - 6.0f, standing.y + standing.h, 1, 20.0f };
    game_update(&game, &(Input){ 0 });
    CHECK(game.player.stagger_timer > 0.0f && game.player.body.vel.x > 0.0f);                 /* carried the way it runs */
    game_free(&game);
}

/* ---- In the game -------------------------------------------------------------------------------------- */

static void village_game(Game *game)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_VILLAGE, 0.5f);
    CHECK(game_init(game, VIEW_W, 21u, &params));
    grunts_clear(&game->grunts);
}

/* The first hundred columns are a plain street, so that what he runs into is what the test wants. */
static void flatten(Game *game)
{
    for (int col = 0; col < 100; col++) {
        for (int row = 0; row < 12; row++) {
            tilemap_set(&game->map, col, row, TILE_EMPTY);
        }
        tilemap_set(&game->map, col, 12, TILE_GROUND);
        tilemap_set(&game->map, col, 13, TILE_GROUND);
    }
}

static void run_for(Game *game, uint32_t buttons, int ticks)
{
    Input input = { 0 };
    for (int i = 0; i < ticks; i++) {
        input_update(&input, buttons);
        game_update(game, &input);
    }
}

static Grunt *put_grunt(Game *game, Vec2 at)
{
    grunts_clear(&game->grunts);
    CHECK(grunts_add(&game->grunts, at, FACING_RIGHT, 5u));
    game->grunts.items[0].home_x = at.x;
    return &game->grunts.items[0];
}

static void test_walking_into_a_grunt_shoves_him_and_a_fist_flings_it(void)
{
    Game game;
    village_game(&game);
    run_for(&game, 0u, 4);
    const Rect body = body_rect(&game.player.body);
    (void)put_grunt(&game, (Vec2){ body.x + body.w / 2.0f - 6.0f, body.y + body.h });
    game_update(&game, &(Input){ 0 });
    CHECK(game.player.stagger_timer > 0.0f);                                                    /* shoved like by a penguin */
    /* A punch in reach flings it. */
    run_for(&game, 0u, 60);
    const Rect now = body_rect(&game.player.body);
    (void)put_grunt(&game, (Vec2){ now.x + now.w + 10.0f, now.y + now.h });
    game.player.punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
    game.player.facing = FACING_RIGHT;
    game_update_grunts(&game);
    CHECK(game.grunts.items[0].state == GRUNT_FLUNG);
    game_free(&game);
}

static void test_a_somersault_stomp_flattens_a_grunt_and_he_bounces(void)
{
    Game game;
    village_game(&game);
    run_for(&game, 0u, 4);
    Player *player = &game.player;
    player->somersaulting = true;
    player->body.pos.y -= 60.0f;                                                                /* up in the air... */
    player->body.vel = (Vec2){ 0.0f, 200.0f };                                                  /* ...falling */
    Rect stomp;
    CHECK(player_stomp_rect(player, &stomp));
    (void)put_grunt(&game, (Vec2){ stomp.x + stomp.w / 2.0f, stomp.y + stomp.h + 4.0f });      /* its top just inside the box */
    game_update_grunts(&game);
    CHECK(game.grunts.items[0].state == GRUNT_FLUNG && player->body.vel.y == -GRUNT_STOMP_BOUNCE);
    /* The spinning body alone (not on the way down) flings it, toward where he goes, or where he faces when still. */
    player->body.vel = (Vec2){ -30.0f, -50.0f };
    (void)put_grunt(&game, (Vec2){ player->body.pos.x + 6.0f, player->body.pos.y + 12.0f });
    game_update_grunts(&game);
    CHECK(game.grunts.items[0].state == GRUNT_FLUNG && game.grunts.items[0].body.vel.x < 0.0f);
    player->body.vel = (Vec2){ 0.0f, -50.0f };
    (void)put_grunt(&game, (Vec2){ player->body.pos.x + 6.0f, player->body.pos.y + 12.0f });
    game_update_grunts(&game);
    CHECK(game.grunts.items[0].state == GRUNT_FLUNG);
    player->body.vel = (Vec2){ 30.0f, -50.0f };
    (void)put_grunt(&game, (Vec2){ player->body.pos.x + 6.0f, player->body.pos.y + 12.0f });
    game_update_grunts(&game);
    CHECK(game.grunts.items[0].state == GRUNT_FLUNG && game.grunts.items[0].body.vel.x > 0.0f);
    game_free(&game);
}

static void test_a_boomerang_or_a_fireball_flings_a_grunt(void)
{
    Game game;
    village_game(&game);
    run_for(&game, 0u, 4);
    (void)put_grunt(&game, (Vec2){ 200.0f, 12.0f * (float)TILE_SIZE });
    game.player.has_boomerang = true;
    game.player.boomerang = (Boomerang){ .flying = true, .dir = 1, .pos = { 200.0f, 12.0f * (float)TILE_SIZE - 6.0f } };
    game_update_grunts(&game);
    CHECK(game.grunts.items[0].state == GRUNT_FLUNG);
    game.player.boomerang.flying = false;
    (void)put_grunt(&game, (Vec2){ 300.0f, 12.0f * (float)TILE_SIZE });
    CHECK(fireball_launch(&game.fireball, (Vec2){ 296.0f, 12.0f * (float)TILE_SIZE - 6.0f }, 1));
    game_update_grunts(&game);
    CHECK(game.grunts.items[0].state == GRUNT_FLUNG && (game.fireball.events & FIREBALL_EVENT_STRUCK));
    game_free(&game);
}


static void test_icing_on_him_halves_his_pace_for_two_seconds(void)
{
    Game game;
    village_game(&game);
    snipers_clear(&game.snipers);
    flatten(&game);
    run_for(&game, 0u, 30);
    const float start = game.player.body.pos.x;
    run_for(&game, BUTTON_RIGHT, 60);
    const float free_run = game.player.body.pos.x - start;
    CHECK(free_run > 40.0f);
    /* A blob lands on him: for STICKY_SECONDS he moves at half pace, then he is himself again. */
    run_for(&game, 0u, 60);
    const Rect body = body_rect(&game.player.body);
    game.snipers.blobs[0] = (IcingBlob){ .active = true, .pos = { body.x + body.w / 2.0f, body.y + body.h / 2.0f } };
    game_update(&game, &(Input){ 0 });
    CHECK(game.player.sticky_timer > STICKY_SECONDS - 0.1f);
    run_for(&game, 0u, 60);
    const float from = game.player.body.pos.x;
    CHECK(game.player.sticky_timer > 0.0f);
    run_for(&game, BUTTON_RIGHT, 60);                                 /* a second of it (the timer has a second left) */
    const float slow_run = game.player.body.pos.x - from;
    CHECK(slow_run < free_run * (float)STICKY_SPEED_PERCENT / 100.0f * 1.15f && slow_run > 5.0f);
    run_for(&game, 0u, 90);
    CHECK(game.player.sticky_timer == 0.0f);
    const float again_from = game.player.body.pos.x;
    run_for(&game, BUTTON_RIGHT, 60);
    CHECK(game.player.body.pos.x - again_from > free_run * 0.85f);
    /* In the air it is the same: his top speed is halved while the icing is on him. */
    game.player.sticky_timer = STICKY_SECONDS;
    game.player.body.vel.x = 0.0f;
    game.player.body.pos.y -= 60.0f;
    game.player.on_ground = false;
    for (int i = 0; i < 20; i++) {
        game.player.sticky_timer = STICKY_SECONDS;
        game.player.on_ground = false;
        game.player.body.vel.y = 0.0f;
        Input steer = { 0 };
        input_update(&steer, BUTTON_RIGHT);
        game_update(&game, &steer);
    }
    CHECK(game.player.body.vel.x <= PLAYER_MAX_SPEED * (float)STICKY_SPEED_PERCENT / 100.0f + 1.0f);
    game_free(&game);
}

static void test_standing_in_a_patch_keeps_him_stuck(void)
{
    Game game;
    village_game(&game);
    snipers_clear(&game.snipers);
    run_for(&game, 0u, 30);
    const Rect body = body_rect(&game.player.body);
    game.snipers.patches[0] = (StickyPatch){ true, body.x + body.w / 2.0f, body.y + body.h, STICKY_PATCH_SECONDS };
    run_for(&game, 0u, 10);
    CHECK(game.player.sticky_timer > STICKY_SECONDS - 0.1f);
    game_free(&game);
}

static Sniper *put_sniper(Game *game, Vec2 feet)
{
    snipers_clear(&game->snipers);
    CHECK(snipers_add(&game->snipers, feet, FACING_RIGHT, 5u));
    game->snipers.items[0].countdown = 99.0f;
    return &game->snipers.items[0];
}

static void test_every_blow_throws_a_sniper_away_and_walking_into_one_shoves_him(void)
{
    Game game;
    village_game(&game);
    run_for(&game, 0u, 4);
    const Rect now = body_rect(&game.player.body);
    /* The fist. */
    (void)put_sniper(&game, (Vec2){ now.x + now.w + 8.0f, now.y + now.h });
    game.player.punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
    game.player.facing = FACING_RIGHT;
    game_update_snipers(&game);
    CHECK(game.snipers.items[0].state == SNIPER_FLUNG);
    /* The somersault: the body, and the box it falls with. */
    game.player.punch_timer = 0.0f;
    (void)put_sniper(&game, (Vec2){ now.x + 6.0f, now.y + now.h });
    game.player.somersaulting = true;
    game.player.body.vel.y = -40.0f;
    game_update_snipers(&game);
    CHECK(game.snipers.items[0].state == SNIPER_FLUNG);
    game.player.body.pos.y -= 60.0f;
    game.player.body.vel.y = 200.0f;
    Rect stomp;
    CHECK(player_stomp_rect(&game.player, &stomp));
    (void)put_sniper(&game, (Vec2){ stomp.x + stomp.w / 2.0f, stomp.y + stomp.h + 4.0f });
    game_update_snipers(&game);
    CHECK(game.snipers.items[0].state == SNIPER_FLUNG);
    game.player.somersaulting = false;
    game.player.body.pos.y += 60.0f;
    /* The boomerang and a fireball. */
    (void)put_sniper(&game, (Vec2){ 200.0f, STREET_Y });
    game.player.has_boomerang = true;
    game.player.boomerang = (Boomerang){ .flying = true, .dir = 1, .pos = { 200.0f, STREET_Y - 10.0f } };
    game_update_snipers(&game);
    CHECK(game.snipers.items[0].state == SNIPER_FLUNG);
    game.player.boomerang.flying = false;
    (void)put_sniper(&game, (Vec2){ 300.0f, STREET_Y });
    CHECK(fireball_launch(&game.fireball, (Vec2){ 296.0f, STREET_Y - 10.0f }, 1));
    game_update_snipers(&game);
    CHECK(game.snipers.items[0].state == SNIPER_FLUNG && (game.fireball.events & FIREBALL_EVENT_STRUCK));
    /* The Icy Sword freezes it instead of crumbling it. */
    (void)put_sniper(&game, (Vec2){ now.x + now.w + 8.0f, now.y + now.h });
    game.player.punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
    game.player.facing = FACING_RIGHT;
    game.player.sword_hits = ICY_SWORD_HITS;
    game_update_icy_sword(&game);
    game_update_snipers(&game);
    CHECK(game.snipers.items[0].frozen > 0.0f && game.snipers.items[0].state == SNIPER_WATCHING);
    game_free(&game);
    /* Walking into a soldier shoves him. */
    village_game(&game);
    run_for(&game, 0u, 4);
    const Rect body = body_rect(&game.player.body);
    (void)put_sniper(&game, (Vec2){ body.x + body.w / 2.0f - 5.0f, body.y + body.h });
    game_update(&game, &(Input){ 0 });
    CHECK(game.player.stagger_timer > 0.0f);
    game_free(&game);
}

/* A soldier fires at him in the game and the icing finds him. */
static void test_a_sniper_in_the_game_fires_at_him_and_the_icing_finds_him(void)
{
    Game game;
    village_game(&game);
    run_for(&game, 0u, 30);
    const Rect body = body_rect(&game.player.body);
    const Vec2 feet = { body.x + body.w / 2.0f + 90.0f, body.y + body.h - 32.0f };
    (void)put_sniper(&game, feet);
    game.snipers.items[0].countdown = 0.0f;
    bool stuck = false;
    for (int i = 0; i < 4 * TICKS_PER_SECOND && !stuck; i++) {
        game_update(&game, &(Input){ 0 });
        stuck = game.player.sticky_timer > 0.0f;
    }
    CHECK(stuck);                                                      /* he stood still: the lob came down on him */
    game_free(&game);
}

/* ---- The syrup ---------------------------------------------------------------------------------------- */

static void test_falling_into_the_syrup_counts_and_starts_the_fall(void)
{
    Game game;
    village_game(&game);
    run_for(&game, 0u, 4);
    TileMap *map = &game.map;
    const int col = 20;
    CHECK(!syrup_in_column(map, -1) && !syrup_in_column(map, map->cols) && !syrup_in_column(map, col));
    for (int row = 0; row < map->rows; row++) {
        tilemap_set(map, col, row, TILE_EMPTY);
    }
    CHECK(syrup_in_column(map, col));
    game.player.body.pos = (Vec2){ (float)(col * TILE_SIZE) + 2.0f, SYRUP_SURFACE_Y - 40.0f };
    CHECK(!game_in_syrup(&game) && !game_fall_into_syrup(&game));                               /* not yet down in it */
    game.player.body.pos.y = SYRUP_SURFACE_Y + SYRUP_SINK_MARGIN_PX + 4.0f;
    CHECK(game_in_syrup(&game));
    CHECK(game_fall_into_syrup(&game) && game.syrup_falls == 1 && fabsf(game.syrup_x - ((float)(col * TILE_SIZE) + 8.0f)) < 1.0f);
    game_free(&game);
    /* Only the village has syrup. */
    const LevelParams forest = level_params_for_theme(LEVEL_THEME_FOREST, 0.5f);
    CHECK(game_init(&game, VIEW_W, 21u, &forest));
    game.player.body.pos.y = SYRUP_SURFACE_Y + 20.0f;
    CHECK(!game_in_syrup(&game));
    game_free(&game);
}

/* The way in (the user, 2026-12-11: "make sure the new level is hooked to the previous stage so i can play it"): on the real map the village is the node right of
 * Aurora Ridge; its path opens when Aurora Ridge is cleared, and from there it can be chosen and entered. */
static void walk_right_and_choose(WorldMap *map, bool *entered)
{
    Input input = { 0, 0, 0 };
    input_update(&input, BUTTON_RIGHT);
    worldmap_update(map, &input, false);
    for (int i = 0; i < 600 && !worldmap_standing(map); i++) {
        input_update(&input, 0);
        worldmap_update(map, &input, false);
    }
    input_update(&input, 0);
    worldmap_update(map, &input, false);
    input_update(&input, BUTTON_CONFIRM);
    worldmap_update(map, &input, false);
    for (int i = 0; i < 200 && map->outcome == WORLDMAP_OUTCOME_NONE; i++) {
        input_update(&input, 0);
        worldmap_update(map, &input, false);
    }
    *entered = map->outcome == WORLDMAP_OUTCOME_ENTER;
}

static void test_the_village_is_the_stage_after_aurora_ridge_on_the_real_map_and_can_be_entered_once_it_is_cleared(void)
{
    const StageList stages = stage_list();
    const WorldDef *world = world_get(0);
    const int aurora = stage_find(&stages, "aurora-ridge");
    const int village = stage_find(&stages, "gingerbread-village");
    CHECK(aurora >= 0 && village == aurora + 1 && !stages.stages[village].coming_soon && stages.stages[village].theme == LEVEL_THEME_VILLAGE);
    CHECK(world_node_of_stage(world, village) == world_node_of_stage(world, aurora) + 1);
    /* Before Aurora Ridge is cleared the village is closed. */
    Progress progress;
    progress_init(&progress);
    for (int i = 0; i < aurora; i++) {
        progress_clear_stage(&progress, i);
    }
    progress.last_stage = aurora;
    bool open[MAP_MAX_NODES];
    (void)world_open_nodes(world, &progress, open);
    CHECK(open[world_node_of_stage(world, aurora)] && !open[world_node_of_stage(world, village)]);
    WorldMap map;
    CHECK(worldmap_init(&map, world, &stages, &progress, 480));
    bool entered = true;
    walk_right_and_choose(&map, &entered);
    CHECK(map.node == world_node_of_stage(world, aurora) && (!entered || worldmap_stage(&map) == aurora));      /* the path is shut: he stays, and Enter chooses Aurora Ridge itself */
    map.outcome = WORLDMAP_OUTCOME_NONE;
    /* Cleared: the path opens, he walks to it and chooses it. */
    worldmap_stage_cleared(&map, aurora);
    for (int i = 0; i < 400; i++) {
        Input idle = { 0, 0, 0 };
        input_update(&idle, 0);
        worldmap_update(&map, &idle, false);
    }
    walk_right_and_choose(&map, &entered);
    CHECK(entered && worldmap_stage(&map) == village);
    CHECK(progress_cleared(worldmap_progress(&map), aurora));
    worldmap_free(&map);
}

void test_village(void)
{
    test_the_village_is_the_stage_after_aurora_ridge_on_the_real_map_and_can_be_entered_once_it_is_cleared();
    test_the_village_stage_is_built_and_has_no_pole();
    test_the_zones_run_in_order_along_the_level();
    test_every_village_level_has_its_underpass_gate_and_arena();
    test_grunts_are_placed_on_the_street_a_few_tiles_apart();
    test_a_full_field_takes_no_more_grunts();
    test_a_grunt_ambles_about_its_start_and_turns_round();
    test_a_grunt_never_walks_off_a_ledge_and_turns_at_a_wall();
    test_a_stomp_flattens_a_grunt_and_a_blow_flings_it();
    test_the_ice_holds_a_grunt_still_and_harmless_then_lets_it_go();
    test_walking_into_a_grunt_shoves_him_and_a_fist_flings_it();
    test_a_somersault_stomp_flattens_a_grunt_and_he_bounces();
    test_a_boomerang_or_a_fireball_flings_a_grunt();
    test_snipers_stand_on_rooftops_and_never_on_the_street();
    test_a_full_field_takes_no_more_snipers();
    test_a_sniper_watches_fires_on_its_own_rhythm_and_has_no_warning();
    test_a_blob_is_a_slow_arc_that_lands_where_he_stood_and_leaves_a_patch();
    test_a_blob_that_lands_on_him_sticks_and_one_that_hits_a_wall_or_a_roof_only_splats();
    test_the_oldest_patch_makes_room_for_a_new_one();
    test_a_blow_throws_a_sniper_away_and_the_ice_stops_it_firing();
    test_icing_on_him_halves_his_pace_for_two_seconds();
    test_standing_in_a_patch_keeps_him_stuck();
    test_every_blow_throws_a_sniper_away_and_walking_into_one_shoves_him();
    test_a_sniper_in_the_game_fires_at_him_and_the_icing_finds_him();
    test_crushers_guard_the_banks_of_the_syrup();
    test_a_full_field_takes_no_more_crushers();
    test_a_crusher_hops_on_its_point_and_every_landing_sends_a_shockwave_each_way();
    test_a_crusher_drifts_toward_him_stays_near_its_patch_and_never_hops_off_a_bank();
    test_a_shockwave_runs_along_the_street_and_stops_at_a_wall_or_its_range();
    test_a_crusher_is_tough_two_hits_break_it_one_at_a_time();
    test_the_ice_holds_a_crusher_still_and_harmless_then_lets_it_go();
    test_every_blow_is_a_hit_on_a_crusher_and_it_and_its_shockwave_shove_him();
    test_falling_into_the_syrup_counts_and_starts_the_fall();
}

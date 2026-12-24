/*
 * test_gap_creatures.c - The corners of the creatures' behaviour no other suite reaches: full fields, the thaw, every state's picture, a wall or a ledge in the way, a roof or a ceiling
 * that spoils a place to stand.
 */
#include <string.h>

#include "test.h"

#include "core/config.h"
#include "npc/archer.h"
#include "npc/brute.h"
#include "npc/cannoneer.h"
#include "npc/courtier.h"
#include "npc/glass_sentinel.h"
#include "npc/golem.h"
#include "npc/gremlin.h"
#include "npc/ice_knight.h"
#include "npc/kite_scout.h"
#include "npc/parrot.h"
#include "npc/piranha.h"
#include "npc/prism_sprite.h"
#include "npc/scarecrow.h"
#include "npc/scuttler.h"
#include "npc/snowling.h"
#include "npc/swooper.h"
#include "npc/trooper.h"
#include "npc/walrus.h"
#include "npc/wanderer.h"

#define ROWS_ 14
#define FLOOR_ROW 12
#define FLOOR_Y_ ((float)(FLOOR_ROW * TILE_SIZE))

static TileMap map;
static const Rect k_far = { 900.0f, 0.0f, 12.0f, 22.0f };      /* Bernie, out of everyone's sight */

static void flat(void)
{
    tilemap_free(&map);
    CHECK(tilemap_init(&map, 80, ROWS_));
    for (int col = 0; col < map.cols; col++) {
        tilemap_set(&map, col, FLOOR_ROW, TILE_GROUND);
        tilemap_set(&map, col, FLOOR_ROW + 1, TILE_GROUND);
    }
}

static void wall(int col)
{
    for (int row = FLOOR_ROW - 4; row < FLOOR_ROW; row++) {
        tilemap_set(&map, col, row, TILE_ROCK);
    }
}

/* `add` until the field says no: it does, and only after taking at least one. */
#define FILLS(add) do { int n_ = 0; while (n_ < 1000 && (add)) { n_++; } CHECK(n_ > 0 && n_ < 1000); } while (0)
/* In the ice it holds still; the tick the ice goes, it says so. */
#define THAWS(update, one, bit) do { (one).frozen = 1.0f; const float x_ = (one).body.pos.x; update; CHECK((one).body.pos.x == x_ && !((one).events & (bit))); \
                                     (one).frozen = TICK_DT / 2.0f; update; CHECK((one).events & (bit)); } while (0)

static void test_a_full_field_takes_no_more(void)
{
    static CannoneerField gunners; static CourtierField courtiers; static GlassSentinelField sentinels; static KiteScoutField kites; static ParrotField parrots;
    static PiranhaField fish; static PrismSpriteField prisms; static ScuttlerField crabs; static TrooperField troopers; static WalrusField walruses;
    cannoneers_clear(&gunners); courtiers_clear(&courtiers); glass_sentinels_clear(&sentinels); kite_scouts_clear(&kites); parrots_clear(&parrots);
    piranhas_clear(&fish); prism_sprites_clear(&prisms); scuttlers_clear(&crabs); troopers_clear(&troopers); walruses_clear(&walruses);
    FILLS(cannoneers_add(&gunners, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_LEFT, 1u));
    FILLS(courtiers_add(&courtiers, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_LEFT, 1u));
    FILLS(glass_sentinels_add(&sentinels, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_LEFT));
    FILLS(kite_scouts_add(&kites, 200.0f, FLOOR_Y_, 1u));
    FILLS(parrots_add(&parrots, (Vec2){ 200.0f, 60.0f }, FACING_LEFT));
    FILLS(piranhas_add(&fish, 200.0f, FLOOR_Y_, 0.0f));
    FILLS(prism_sprites_add(&prisms, (Vec2){ 200.0f, 90.0f }, FACING_LEFT));
    FILLS(scuttlers_add(&crabs, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_LEFT, 1u));
    FILLS(troopers_add(&troopers, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_LEFT, 1u));
    FILLS(walruses_add(&walruses, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_LEFT, 1u));
    CHECK(!courtiers_add(NULL, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_LEFT, 1u) && !glass_sentinels_add(NULL, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_LEFT) && !prism_sprites_add(NULL, (Vec2){ 0.0f, 0.0f }, FACING_LEFT));
}

static void test_the_ice_holds_them_and_they_thaw(void)
{
    static CannoneerField gunners; static CourtierField courtiers; static GlassSentinelField sentinels; static ParrotField parrots;
    static PiranhaField fish; static PrismSpriteField prisms; static ScuttlerField crabs; static WalrusField walruses;
    static Listing listing;
    flat();
    cannoneers_clear(&gunners); courtiers_clear(&courtiers); glass_sentinels_clear(&sentinels); parrots_clear(&parrots);
    piranhas_clear(&fish); prism_sprites_clear(&prisms); scuttlers_clear(&crabs); walruses_clear(&walruses);
    memset(&listing, 0, sizeof listing);
    CHECK(cannoneers_add(&gunners, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_LEFT, 1u) && courtiers_add(&courtiers, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_LEFT, 1u) && glass_sentinels_add(&sentinels, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_LEFT));
    CHECK(parrots_add(&parrots, (Vec2){ 200.0f, 60.0f }, FACING_LEFT) && piranhas_add(&fish, 200.0f, FLOOR_Y_, 0.0f) && prism_sprites_add(&prisms, (Vec2){ 200.0f, 90.0f }, FACING_LEFT));
    CHECK(scuttlers_add(&crabs, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_LEFT, 1u) && walruses_add(&walruses, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_LEFT, 1u));
    THAWS((void)cannoneers_update(&gunners, &map, (Vec2){ 900.0f, 0.0f }, k_far, &listing), gunners.items[0], CANNONEER_EVENT_THAWED);
    THAWS(courtiers_update(&courtiers, &map, k_far), courtiers.items[0], COURTIER_EVENT_THAWED);
    THAWS(glass_sentinels_update(&sentinels, &map, k_far), sentinels.items[0], SENTINEL_EVENT_THAWED);
    THAWS(parrots_update(&parrots, (Vec2){ 900.0f, 0.0f }), parrots.items[0], PARROT_EVENT_THAWED);
    THAWS(piranhas_update(&fish, k_far), fish.items[0], PIRANHA_EVENT_THAWED);
    THAWS(prism_sprites_update(&prisms, k_far), prisms.items[0], PRISM_EVENT_THAWED);
    THAWS(scuttlers_update(&crabs, &map, &listing, k_far), crabs.items[0], SCUTTLER_EVENT_THAWED);
    THAWS(walruses_update(&walruses, &map, k_far), walruses.items[0], WALRUS_EVENT_THAWED);
}

static void test_every_state_has_its_pose(void)
{
    Cannoneer gunner = { .state = CANNONEER_STAGGERED };
    CHECK_NEAR(cannoneer_pose(&gunner).stagger, 1.0f, 0.001f);
    gunner.state = CANNONEER_FLUNG;
    CHECK_NEAR(cannoneer_pose(&gunner).stagger, 1.0f, 0.001f);
    IceKnight knight = { .state = KNIGHT_FLUNG };
    CHECK_NEAR(knight_pose(&knight).legs, 1.0f, 0.001f);
    knight.state = KNIGHT_GUARD;
    CHECK_NEAR(knight_pose(&knight).mist, 0.25f, 0.001f);
    Parrot parrot = { .state = PARROT_SQUAWKING, .timer = PARROT_SQUAWK_TIME };
    CHECK_NEAR(parrot_pose(&parrot).wing, -0.3f, 0.001f);
    parrot.state = PARROT_DIVING;
    parrot.timer = PARROT_DIVE_TIME / 2.0f;
    CHECK_NEAR(parrot_pose(&parrot).lean, 38.0f, 0.01f);
    parrot.state = PARROT_RETURNING;
    parrot.timer = PARROT_RETURN_TIME / 2.0f;
    CHECK_NEAR(parrot_pose(&parrot).lean, -22.0f, 0.01f);
    parrot.state = PARROT_FLUNG;
    CHECK_NEAR(parrot_pose(&parrot).squawk, 1.0f, 0.001f);
    Piranha fish = { .state = PIRANHA_RIPPLING, .timer = 100.0f };
    CHECK_NEAR(piranha_pose(&fish).ripple, 1.0f, 0.001f);
    Scuttler crab = { .state = SCUTTLER_FLUNG };
    CHECK_NEAR(scuttler_pose(&crab).legs, 1.0f, 0.001f);
    crab.state = SCUTTLER_TUCKED;
    crab.timer = SCUTTLER_TUCK_TIME;
    CHECK_NEAR(scuttler_pose(&crab).tuck, 1.0f, 0.001f);
    Snowling imp = { .state = SNOWLING_PAUSED, .timer = 0.02f };
    CHECK(snowling_pose(&imp).rattle != 0.0f);
    imp.state = SNOWLING_FLUNG;
    CHECK_NEAR(snowling_pose(&imp).legs, 1.0f, 0.001f);
    imp.state = SNOWLING_MARCHING;
    imp.events = SNOWLING_EVENT_STEP;
    CHECK_NEAR(snowling_pose(&imp).rattle, 1.0f, 0.001f);
    Trooper trooper = { .state = TROOPER_LEANING, .timer = TROOPER_LEAN_TIME };
    CHECK_NEAR(trooper_pose(&trooper).lean, 1.0f, 0.001f);
    trooper.state = TROOPER_FLUNG;
    CHECK_NEAR(trooper_pose(&trooper).legs, 1.0f, 0.001f);
    trooper.state = TROOPER_MARCHING;
    trooper.walk_distance = TROOPER_STEP_PX / 2.0f;
    CHECK_NEAR(trooper_pose(&trooper).legs, 1.0f, 0.001f);
    Walrus walrus = { .state = WALRUS_FLUNG };
    CHECK_NEAR(walrus_pose(&walrus).legs, 1.0f, 0.001f);
    Wanderer skeleton;
    memset(&skeleton, 0, sizeof skeleton);
    skeleton.state = WANDERER_WALKING;
    skeleton.walk_distance = WANDERER_STEP_PX / 2.0f;
    CHECK_NEAR(wanderer_pose(&skeleton).lean, 1.0f, 0.001f);
}

static void test_every_state_has_its_frame(void)
{
    Courtier c = { .state = COURTIER_BOWING };
    CHECK(courtier_frame(&c) == COURTIER_FRAME_BOW);
    c.curtain = true;
    c.timer = 60.0f;
    CHECK(courtier_frame(&c) == COURTIER_FRAME_BOW + COURTIER_BOW_FRAMES - 1);     /* the stage is won: it stays down */
    c.curtain = false;
    CHECK(courtier_frame(&c) == COURTIER_FRAME_BOW);                               /* otherwise it comes up again */
    c.state = COURTIER_HURT;
    c.timer = 0.0f;
    CHECK(courtier_frame(&c) == COURTIER_FRAME_HIT);
    GlassSentinel g = { .state = SENTINEL_PLANTING };
    CHECK(glass_sentinel_frame(&g) == SENTINEL_FRAME_PLANT);
    g.state = SENTINEL_STAMPING;
    g.timer = 60.0f;
    CHECK(glass_sentinel_frame(&g) == SENTINEL_FRAME_STAMP + SENTINEL_STAMP_FRAMES - 1);
    g.timer = -1.0f;
    CHECK(glass_sentinel_frame(&g) == SENTINEL_FRAME_STAMP);
    g.timer = 0.0f;
    g.state = SENTINEL_RECOVERING;
    CHECK(glass_sentinel_frame(&g) == SENTINEL_FRAME_RECOVER);
    g.state = SENTINEL_IDLE;
    CHECK(glass_sentinel_frame(&g) == SENTINEL_FRAME_IDLE);
    g.state = SENTINEL_HURT;
    CHECK(glass_sentinel_frame(&g) == SENTINEL_FRAME_HIT);
    PrismSprite s = { .state = PRISM_CHIMING };
    CHECK(prism_sprite_frame(&s) == PRISM_FRAME_CHIME);
    s.state = PRISM_FIRING;
    s.timer = 60.0f;
    CHECK(prism_sprite_frame(&s) == PRISM_FRAME_FIRE + PRISM_FIRE_FRAMES - 1);
    s.timer = -1.0f;
    CHECK(prism_sprite_frame(&s) == PRISM_FRAME_FIRE);
    s.timer = 0.0f;
    s.state = PRISM_HURT;
    CHECK(prism_sprite_frame(&s) == PRISM_FRAME_HIT);
    s.state = PRISM_ORBITING;
    CHECK(prism_sprite_frame(&s) == PRISM_FRAME_ORBIT);
    g.state = SENTINEL_MARCHING;
    CHECK(glass_sentinel_frame(&g) == SENTINEL_FRAME_MARCH && glass_sentinel_glow(&g) == 1);
    g.state = SENTINEL_PLANTING;
    CHECK(glass_sentinel_glow(&g) == 1);
    g.state = SENTINEL_STAMPING;
    CHECK(glass_sentinel_glow(&g) == 3);
    g.state = SENTINEL_RECOVERING;
    CHECK(glass_sentinel_glow(&g) == 0);
}

static void test_a_wall_or_a_missing_floor_is_minded(void)
{
    static BruteField brutes; static IceKnightField knights; static SnowlingField snowlings; static CourtierField courtiers; static GlassSentinelField sentinels;
    brutes_clear(&brutes); ice_knights_clear(&knights); snowlings_clear(&snowlings); courtiers_clear(&courtiers); glass_sentinels_clear(&sentinels);
    CHECK(brutes_add(&brutes, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_RIGHT) && ice_knights_add(&knights, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_RIGHT) && snowlings_add(&snowlings, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_RIGHT, 1u));
    flat();
    wall(16);
    Brute *brute = &brutes.items[0];
    brute->body.pos.x = 16.0f * TILE_SIZE - brute->body.size.x;
    brute->home_x = brute->body.pos.x;
    brute->body.vel.x = BRUTE_SPEED;
    brutes_update(&brutes, &map, k_far);
    CHECK(brute->facing == -1);
    IceKnight *knight = &knights.items[0];
    knight->body.pos.x = 16.0f * TILE_SIZE - knight->body.size.x;
    knight->home_x = knight->body.pos.x;
    knight->body.vel.x = KNIGHT_MARCH_SPEED;
    ice_knights_update(&knights, &map, k_far);
    CHECK(knight->facing == -1);
    Snowling *imp = &snowlings.items[0];
    imp->state = SNOWLING_MARCHING;
    imp->body.pos.x = 16.0f * TILE_SIZE - imp->body.size.x;
    imp->body.vel.x = 40.0f;
    snowlings_update(&snowlings, &map, k_far);
    CHECK(imp->state == SNOWLING_PAUSED);
    imp->state = SNOWLING_THRUST;
    imp->facing = FACING_RIGHT;
    CHECK_NEAR(snowling_hurt_rect(imp).w, snowling_rect(imp).w + SNOWLING_JAB_REACH_PX, 0.001f);
    tilemap_free(&map);
    CHECK(tilemap_init(&map, 80, ROWS_));                  /* no floor at all: nothing slides off an edge */
    CHECK(courtiers_add(&courtiers, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_RIGHT, 1u) && glass_sentinels_add(&sentinels, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_RIGHT));
    courtiers.items[0].state = COURTIER_PIROUETTE;
    const float from = courtiers.items[0].body.pos.x;
    courtiers_update(&courtiers, &map, k_far);
    CHECK(courtiers.items[0].body.pos.x == from);
    sentinels.items[0].state = SENTINEL_HURT;
    sentinels.items[0].body.vel.x = 80.0f;
    const float stood = sentinels.items[0].body.pos.x;
    glass_sentinels_update(&sentinels, &map, k_far);
    CHECK(sentinels.items[0].body.pos.x == stood);
    flat();                                                /* it sees him: its idle stops counting */
    sentinels.items[0].state = SENTINEL_IDLE;
    sentinels.items[0].timer = 0.0f;
    sentinels.items[0].rest = 0.0f;
    const Rect near_him = { sentinels.items[0].body.pos.x + 30.0f, FLOOR_Y_ - 22.0f, 12.0f, 22.0f };
    glass_sentinels_update(&sentinels, &map, near_him);
    CHECK(sentinels.items[0].timer == 0.0f);
    static ScarecrowField crows;
    scarecrows_clear(&crows);
    tilemap_free(&map);
    CHECK(tilemap_init(&map, 80, ROWS_));
    CHECK(scarecrows_add(&crows, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_RIGHT, 1u));
    crows.items[0].state = SCARECROW_LUNGING;
    const float perch = crows.items[0].body.pos.x;
    scarecrows_update(&crows, &map, k_far);
    CHECK(crows.items[0].body.pos.x == perch);
}

static void test_a_bad_spot_takes_nobody(void)
{
    static GolemField golems; static GremlinField gremlins; static SwooperField swoopers;
    flat();
    for (int col = 0; col < map.cols; col++) {
        tilemap_set(&map, col, FLOOR_ROW - 2, TILE_SHELF);       /* a shelf over every head: no room to stand */
    }
    golems_clear(&golems);
    gremlins_clear(&gremlins);
    CHECK(golems_place(&golems, &map, 3u, 4, 70, 100, 4, 70) == 0);
    CHECK(gremlins_place(&gremlins, &map, 3u, 4, 70, 100, 4, 70) == 0);
    flat();                                                      /* no roof at all: nothing to hang from */
    swoopers_clear(&swoopers);
    CHECK(swoopers_place(&swoopers, &map, 3u, 4, 70, 100, 4, 70) == 0);
}

static void test_shots_find_a_free_place_and_the_thrown_leave(void)
{
    static ArcherField archers; static CannoneerField gunners; static Listing listing;
    flat();
    archers_clear(&archers);
    CHECK(archers_add(&archers, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_RIGHT, 1u));
    archers.arrows[0].active = true;                              /* the first place in the air is taken */
    archers.arrows[0].pos = (Vec2){ 20.0f, 20.0f };
    const Vec2 him = { 260.0f, FLOOR_Y_ };
    for (int t = 0; t < 600 && !archers.arrows[1].active; t++) {
        (void)archers_update(&archers, &map, him, k_far, NULL);
    }
    CHECK(archers.arrows[1].active);
    cannoneers_clear(&gunners);
    memset(&listing, 0, sizeof listing);
    CHECK(cannoneers_add(&gunners, (Vec2){ 200.0f, FLOOR_Y_ }, FACING_RIGHT, 1u));
    gunners.balls[0].active = true;
    gunners.balls[0].pos = (Vec2){ 20.0f, 20.0f };
    for (int t = 0; t < 900 && !gunners.balls[1].active; t++) {
        gunners.balls[0].active = true;
        gunners.balls[0].pos = (Vec2){ 20.0f, 20.0f };
        gunners.balls[0].vel = (Vec2){ 0.0f, 0.0f };
        (void)cannoneers_update(&gunners, &map, him, k_far, &listing);
    }
    CHECK(gunners.balls[1].active);
    gunners.items[0].state = CANNONEER_FLUNG;
    gunners.items[0].timer = FLING_MAX_TIME;                      /* it has flown long enough */
    (void)cannoneers_update(&gunners, &map, him, k_far, &listing);
    CHECK(!gunners.items[0].active);
    static SwooperField swoopers;
    tilemap_free(&map);
    CHECK(tilemap_init(&map, 80, ROWS_));                        /* a bat over a drop dives for him and finds no floor */
    swoopers_clear(&swoopers);
    CHECK(swoopers_add(&swoopers, 200.0f, 32.0f, FACING_LEFT));
    for (int t = 0; t < 240; t++) {
        swoopers_update(&swoopers, &map, (Vec2){ 210.0f, 150.0f }, true);
    }
    CHECK(swoopers.items[0].active);
}

void test_gap_creatures(void)
{
    test_a_full_field_takes_no_more();
    test_the_ice_holds_them_and_they_thaw();
    test_every_state_has_its_pose();
    test_every_state_has_its_frame();
    test_a_wall_or_a_missing_floor_is_minded();
    test_a_bad_spot_takes_nobody();
    test_shots_find_a_free_place_and_the_thrown_leave();
    tilemap_free(&map);
}

/*
 * test_wreck_game.c - The Icebound Wreck in play (world/game_wreck.h and what it calls): the list on him and on her, the Ghost Bow in his hand (thrown, latched, reeled in, let go of, carried,
 * put back), the creatures against him, the cargo against him, and the music and sounds of it.
 */
#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "items/fireball.h"
#include "presentation/fx.h"
#include "presentation/fx_icicles.h"
#include "player/player_hands.h"
#include "player/projectile.h"
#include "presentation/fx.h"
#include "sound/sfx.h"
#include "world/carry.h"
#include "world/game.h"
#include "world/game_fall.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480
#define FLOOR_ROW (SCREEN_H / TILE_SIZE - 2)
#define FLOOR_Y ((float)(FLOOR_ROW * TILE_SIZE))

typedef struct Rig {
    Game game;
    Sfx sfx;
    Input input;
    int heard[SOUND_COUNT];
} Rig;

static const Stage *wreck_stage(void)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, "icebound-wreck"));
}

static void rig_tick(Rig *rig, uint32_t buttons)
{
    input_update(&rig->input, buttons);
    game_update(&rig->game, &rig->input);
    sfx_update(&rig->sfx, &rig->game);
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

/* The generated wreck with a flat, empty ice floor under him and none of its creatures or cargo: the rule under test is what happens. */
static void rig_init(Rig *rig)
{
    memset(rig, 0, sizeof *rig);
    CHECK(game_init_stage(&rig->game, VIEW_W, wreck_stage(), 21u));
    Game *game = &rig->game;
    sfx_init(&rig->sfx, 1);
    for (int col = 0; col < game->map.cols; col++) {
        for (int row = 0; row < game->map.rows; row++) {
            tilemap_set(&game->map, col, row, row == FLOOR_ROW ? TILE_ICE : (row > FLOOR_ROW ? TILE_GROUND : TILE_EMPTY));
        }
    }
    scuttlers_clear(&game->wreck.scuttlers);
    parrots_clear(&game->wreck.parrots);
    cannoneers_clear(&game->wreck.cannoneers);
    wreck_props_clear(&game->wreck.props);
    listing_init(&game->wreck.listing, 1u);
    memset(game->wreck.barrels.items, 0, sizeof game->wreck.barrels.items);
    game->wreck.barrels.zone_count = 0;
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

static void test_the_list_does_not_push_him_and_there_is_no_snow_to_throw(void)
{
    Rig rig;
    rig_init(&rig);
    CHECK(listing_add_zone(&rig.game.wreck.listing, 0, 80));                    /* he stands inside the list... */
    const float x = rig.game.player.body.pos.x;
    rig_ticks(&rig, 0, 120);
    CHECK_NEAR(rig.game.player.wind_push, 0.0f, 0.001f);                        /* ...and nothing pushes him (the user took it out) */
    CHECK_NEAR(rig.game.player.body.pos.x, x, 0.5f);
    CHECK(listing_in_zone(&rig.game.wreck.listing, rig.game.player.body.pos.x));
    CHECK(rig.game.player.snowless);                                            /* no snow on the wreck: Shift scoops and throws nothing */
    bool scooped = false;
    for (int i = 0; i < 90; i++) {
        rig_tick(&rig, BUTTON_SNOW);
        scooped = scooped || rig.game.player.snow_active || projectile_pool_flying_count(&rig.game.projectiles) > 0;
    }
    CHECK(!scooped);
    game_free(&rig.game);
}

static void give_the_bow(Rig *rig)
{
    rig->game.player.has_lantern = true;
    rig->game.player.lantern_is_bow = true;
}

static void test_the_bow_is_taken_looses_one_arrow_through_every_crab_and_sticks_in_a_wall(void)
{
    Rig rig;
    rig_init(&rig);
    Player *p = &rig.game.player;
    /* The pickup stands just ahead of him: walking into it takes the bow, with its own sound. */
    fire_lantern_pickup_set(&rig.game.lantern_item, (Vec2){ p->body.pos.x + 14.0f, FLOOR_Y });
    rig.game.lantern_item.bow = true;
    rig_ticks(&rig, BUTTON_RIGHT, 14);
    rig_ticks(&rig, BUTTON_DOWN, 12);                                           /* he ducks in front of it, as for every item */
    CHECK(!rig.game.lantern_item.active && p->has_lantern && p->lantern_is_bow && rig.heard[SOUND_BOW_PICKUP] >= 1);
    /* Two crabs in its line and a wall past them. */
    const float x = p->body.pos.x;
    CHECK(scuttlers_add(&rig.game.wreck.scuttlers, (Vec2){ x + 90.0f, FLOOR_Y }, FACING_LEFT, 1u));
    CHECK(scuttlers_add(&rig.game.wreck.scuttlers, (Vec2){ x + 150.0f, FLOOR_Y }, FACING_RIGHT, 2u));
    for (int row = FLOOR_ROW - 4; row < FLOOR_ROW; row++) {
        tilemap_set(&rig.game.map, (int)((x + 260.0f) / (float)TILE_SIZE), row, TILE_GROUND);
    }
    rig.game.camera.x = x - 100.0f;
    p->facing = FACING_RIGHT;
    rig_tick(&rig, BUTTON_FIRE);
    rig_ticks(&rig, 0, 12);
    CHECK(fireball_present(&rig.game.fireball) && rig.game.fireball.kind == FIREBALL_ARROW);
    CHECK(rig.heard[SOUND_BOW_LOOSE] >= 1);
    rig_tick(&rig, BUTTON_FIRE);                                                /* a second press while it flies looses nothing more */
    CHECK(rig.heard[SOUND_BOW_LOOSE] == 1);
    rig_ticks(&rig, 0, 60);
    int flung = 0;
    for (int i = 0; i < MAX_SCUTTLERS; i++) {
        flung += rig.game.wreck.scuttlers.items[i].state == SCUTTLER_FLUNG ? 1 : 0;
    }
    CHECK(flung == 2);                                                          /* through every crab on its line */
    CHECK(rig.heard[SOUND_BOW_HIT] >= 1 && rig.heard[SOUND_BOW_THUNK] >= 1);    /* the hit, then the thunk in the wall */
    rig_ticks(&rig, 0, 40);
    CHECK(!fireball_present(&rig.game.fireball));
    game_free(&rig.game);
}

static void test_the_bow_is_carried_to_the_next_stage_and_put_back_where_he_fell(void)
{
    Rig rig;
    rig_init(&rig);
    give_the_bow(&rig);
    const Carry carry = carry_of(&rig.game);
    CHECK(carry.has_lantern && carry.lantern_is_bow);
    Rig next;
    rig_init(&next);
    carry_apply(&next.game, &carry);
    CHECK(next.game.player.has_lantern && next.game.player.lantern_is_bow);
    game_free(&next.game);
    /* He falls with it: it stands again on the floor near where he fell, as the bow, not as a lantern. */
    game_begin_fall(&rig.game);
    CHECK(!rig.game.player.lantern_is_bow);
    CHECK(rig.game.lantern_item.active && rig.game.lantern_item.bow);
    game_free(&rig.game);
}

/* How many live particles of a kind and tint there are. */
static int particles_of(const Fx *fx, ParticleKind kind, Tint tint)
{
    int n = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        n += fx->particles[i].active && fx->particles[i].kind == kind && fx->particles[i].tint == tint ? 1 : 0;
    }
    return n;
}

static void test_the_bow_lets_go_a_presents_green_smoke_on_its_plank_in_his_hand_and_behind_its_arrow(void)
{
    Rig rig;
    rig_init(&rig);
    Fx fx;
    fx_init(&fx, VIEW_W, 3u);
    Player *p = &rig.game.player;
    fire_lantern_pickup_set(&rig.game.lantern_item, (Vec2){ p->body.pos.x + 80.0f, FLOOR_Y });
    rig.game.lantern_item.bow = true;
    for (int i = 0; i < 150; i++) {                                             /* on its plank: a wisp every 0.7 s from two places */
        rig_tick(&rig, 0);
        fx_update(&fx, &rig.game);
    }
    const int on_plank = particles_of(&fx, PARTICLE_SMOKE, TINT_MAGIC_GREEN);
    CHECK(on_plank >= 3);
    rig.game.lantern_item.active = false;
    give_the_bow(&rig);
    fx_init(&fx, VIEW_W, 3u);
    for (int i = 0; i < 150; i++) {                                             /* in his hand */
        rig_tick(&rig, 0);
        fx_update(&fx, &rig.game);
    }
    CHECK(particles_of(&fx, PARTICLE_SMOKE, TINT_MAGIC_GREEN) >= 1);
    fx_init(&fx, VIEW_W, 3u);
    CHECK(fireball_launch_kind(&rig.game.fireball, (Vec2){ p->body.pos.x + 20.0f, p->body.pos.y + 8.0f }, 1, FIREBALL_ARROW));
    for (int i = 0; i < 12; i++) {                                              /* the arrow leaves wisps hanging where it has been, and ghost embers */
        rig_tick(&rig, 0);
        fx_update(&fx, &rig.game);
    }
    CHECK(particles_of(&fx, PARTICLE_SMOKE, TINT_MAGIC_GREEN) >= 2);
    CHECK(particles_of(&fx, PARTICLE_EMBER, TINT_MAGIC_GREEN) + particles_of(&fx, PARTICLE_EMBER, TINT_MINT) + particles_of(&fx, PARTICLE_EMBER, TINT_CREAM) > 0);
    game_free(&rig.game);
}

static void test_a_buried_crab_heaves_and_bursts_out_with_chips_and_its_own_two_sounds(void)
{
    Rig rig;
    rig_init(&rig);
    Fx fx;
    fx_init(&fx, VIEW_W, 5u);
    const Player *p = &rig.game.player;
    CHECK(scuttlers_add(&rig.game.wreck.scuttlers, (Vec2){ p->body.pos.x + 30.0f, FLOOR_Y }, FACING_LEFT, 4u));
    Scuttler *crab = &rig.game.wreck.scuttlers.items[0];
    crab->state = SCUTTLER_BURIED;
    int flecks = 0;
    for (int i = 0; i < 90; i++) {
        rig_tick(&rig, 0);
        fx_update(&fx, &rig.game);
        for (int k = 0; k < FX_MAX_PARTICLES; k++) {
            flecks += fx.particles[k].active && fx.particles[k].kind == PARTICLE_FLECK && fx.particles[k].age < TICK_DT * 1.5f ? 1 : 0;
        }
    }
    CHECK(rig.heard[SOUND_SCUTTLER_TREMBLE] == 1 && rig.heard[SOUND_SCUTTLER_BURST] == 1);
    CHECK(flecks > 20);                                                         /* snow and splinters over it, then the burst */
    CHECK(crab->state == SCUTTLER_SCUTTLING || crab->state == SCUTTLER_TUCKED || crab->state == SCUTTLER_FLUNG || crab->state == SCUTTLER_RISING);
    game_free(&rig.game);
}

static void test_a_scuttler_a_cannonball_and_a_barrel_shove_him(void)
{
    Rig rig;
    rig_init(&rig);
    CHECK(scuttlers_add(&rig.game.wreck.scuttlers, (Vec2){ rig.game.player.body.pos.x + 6.0f, FLOOR_Y }, FACING_LEFT, 1u));
    rig_ticks(&rig, 0, 3);
    CHECK(rig.game.player.invulnerable_timer > 0.0f || rig.game.player.stagger_timer > 0.0f);
    game_free(&rig.game);

    rig_init(&rig);
    rig.game.wreck.cannoneers.balls[0] = (Cannonball){ .active = true, .pos = { rig.game.player.body.pos.x + 6.0f, rig.game.player.body.pos.y + 10.0f }, .vel = { -50.0f, 0.0f } };
    rig_ticks(&rig, 0, 3);
    CHECK(rig.game.player.invulnerable_timer > 0.0f || rig.game.player.stagger_timer > 0.0f);
    game_free(&rig.game);

    rig_init(&rig);
    rig.game.wreck.barrels.items[0] = (Barrel){ .active = true, .state = BARREL_ROLLING, .kind = BARREL_CASK,
        .body = { .pos = { rig.game.player.body.pos.x + 4.0f, FLOOR_Y - BARREL_SIZE_PX }, .size = { BARREL_SIZE_PX, BARREL_SIZE_PX }, .vel = { -BARREL_SPEED, 0.0f } } };
    rig_ticks(&rig, 0, 3);
    CHECK(rig.game.player.invulnerable_timer > 0.0f || rig.game.player.stagger_timer > 0.0f);
    game_free(&rig.game);
}

/* An icicle on the wreck's own field, let to fall on the ice: it is heard shaking, letting go and bursting, and it BLOWS UP IN PIECES: a fan of splinters thrown up from where its tip struck. */
static void test_a_yardarm_icicle_that_falls_blows_up_in_pieces_and_is_heard(void)
{
    Rig rig;
    rig_init(&rig);
    Fx fx;
    fx_init(&fx, VIEW_W, 9u);
    const float x = rig.game.player.body.pos.x + rig.game.player.body.size.x / 2.0f + 20.0f;
    icicles_clear(&rig.game.wreck.icicles);                                      /* (the generated level's own clusters are not under test) */
    CHECK(icicles_add(&rig.game.wreck.icicles, x, 4.0f * TILE_SIZE, true, 1));
    int shards_at_burst = 0;
    bool all_thrown_up = true;
    bool near_the_floor = true;
    int slot = -1;
    float vy_at_burst = 0.0f;
    float vy_later = 0.0f;
    int ticks_since = -1;
    for (int i = 0; i < 150; i++) {
        rig_tick(&rig, 0);
        fx_update(&fx, &rig.game);
        ticks_since = ticks_since >= 0 ? ticks_since + 1 : -1;
        if (ticks_since == 5) {
            vy_later = fx.particles[slot].vel.y;
        }
        if (rig.game.wreck.icicles.items[0].events & ICICLE_EVENT_SHATTER) {
            ticks_since = 0;
            for (int k = 0; k < FX_MAX_PARTICLES; k++) {
                const Particle *p = &fx.particles[k];
                if (p->active && p->kind == PARTICLE_SHARD) {
                    shards_at_burst++;
                    slot = slot < 0 ? k : slot;
                    vy_at_burst = slot == k ? p->vel.y : vy_at_burst;
                    all_thrown_up = all_thrown_up && p->vel.y < 0.0f;
                    near_the_floor = near_the_floor && fabsf(p->pos.x - x) < 9.0f && p->pos.y > FLOOR_Y - 14.0f && p->pos.y < FLOOR_Y + 8.0f;
                }
            }
        }
    }
    CHECK(rig.heard[SOUND_ICICLE_SHAKE] == 1 && rig.heard[SOUND_ICICLE_DROP] == 1 && rig.heard[SOUND_ICICLE_SHATTER] == 1);
    CHECK(shards_at_burst == FX_ICICLE_SHARDS);
    CHECK(all_thrown_up && near_the_floor);
    CHECK(vy_later > vy_at_burst + 30.0f);                                      /* and they fall hard: gravity pulls the thrown-up piece down */
    CHECK(particles_of(&fx, PARTICLE_SHARD, TINT_ICE) + particles_of(&fx, PARTICLE_SHARD, TINT_SNOW) == 0);        /* a shard lasts under a second */

    rig.game.pass.icicles.items[0] = (Icicle){ .active = true, .state = ICICLE_SHATTERED, .x = x, .top = 100.0f, .events = ICICLE_EVENT_SHATTER };
    fx_update(&fx, &rig.game);
    CHECK(particles_of(&fx, PARTICLE_SHARD, TINT_ICE) + particles_of(&fx, PARTICLE_SHARD, TINT_SNOW) == FX_ICICLE_SHARDS);       /* the pass's clusters burst the same way */
    game_free(&rig.game);
}

void test_wreck_game(void)
{
    test_the_list_does_not_push_him_and_there_is_no_snow_to_throw();
    test_the_bow_is_taken_looses_one_arrow_through_every_crab_and_sticks_in_a_wall();
    test_the_bow_is_carried_to_the_next_stage_and_put_back_where_he_fell();
    test_the_bow_lets_go_a_presents_green_smoke_on_its_plank_in_his_hand_and_behind_its_arrow();
    test_a_buried_crab_heaves_and_bursts_out_with_chips_and_its_own_two_sounds();
    test_a_scuttler_a_cannonball_and_a_barrel_shove_him();
    test_a_yardarm_icicle_that_falls_blows_up_in_pieces_and_is_heard();
}

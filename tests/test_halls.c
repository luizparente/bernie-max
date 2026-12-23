/*
 * test_halls.c - The Snow Queen's Halls: the three creatures, the Sunlight Hand Mirror's beam, the palace's machines (chandeliers, sliding panels, prism sockets, beams, hazards, coins, sculptures,
 * the hidden room), the end at the throne-room doors, and the generated stage as a whole.
 */
#include <math.h>
#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "items/fireball.h"
#include "items/fire_lantern.h"
#include "items/sunbeam.h"
#include "npc/courtier.h"
#include "npc/glass_sentinel.h"
#include "npc/prism_sprite.h"
#include "presentation/fx.h"
#include "sound/music_tracks.h"
#include "sound/sfx.h"
#include "world/carry.h"
#include "world/game.h"
#include "world/game_halls.h"
#include "world/game_halls_beams.h"
#include "world/game_halls_chandeliers.h"
#include "world/game_halls_snowballs.h"
#include "world/game_halls_sockets.h"
#include "world/game_halls_things.h"
#include "world/halls_supports.h"
#include "world/game_warps.h"
#include "world/levelgen.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W   480
#define FLOOR_Y  (12.0f * (float)TILE_SIZE)
#define FAR_AWAY ((Rect){ -5000.0f, 0.0f, 12.0f, 22.0f })

static void shelf(TileMap *map)
{
    CHECK(tilemap_init(map, 160, 14));
    for (int col = 0; col < 160; col++) {
        tilemap_set(map, col, 12, TILE_ICE);
        tilemap_set(map, col, 13, TILE_GROUND);
    }
}

static Rect him_at(float x)
{
    return (Rect){ x - 6.0f, FLOOR_Y - 22.0f, 12.0f, 22.0f };
}

/* A game on a flat polished floor, in the halls, with nothing in it: he stands at column 10. */
static void hall(Game *game)
{
    TileMap map;
    shelf(&map);
    game_init_blank(game, VIEW_W, &map, (Vec2){ 10.0f * TILE_SIZE, FLOOR_Y });
    game->params.theme = LEVEL_THEME_HALLS;
    game->halls.present = true;
    game->goal_col = 150;
    game->goal_row = 12;
    game->claire.present = false;
}

static void run(Game *game, int ticks)
{
    for (int i = 0; i < ticks; i++) {
        game_update(game, &(Input){ 0 });
    }
}

static HallsProp *put(Game *game, HallsPropKind kind, float x, float y)
{
    HallsProp *prop = halls_props_add(&game->halls.props, kind, x, y);
    CHECK(prop != NULL);
    return prop;
}

static int happened(const Game *game, HallsEventKind what)
{
    int n = 0;
    for (int i = 0; i < game->halls.event_count; i++) {
        n += game->halls.events[i].what == what ? 1 : 0;
    }
    return n;
}

/* ---- the Frost Courtier ---- */

static void test_a_courtier_glides_bows_and_turns_at_a_ledge(void)
{
    TileMap map;
    shelf(&map);
    for (int col = 30; col < 160; col++) {
        tilemap_set(&map, col, 12, TILE_EMPTY);
        tilemap_set(&map, col, 13, TILE_EMPTY);
    }
    CourtierField field;
    memset(&field, 0, sizeof field);
    courtiers_clear(&field);
    CHECK(courtiers_add(&field, (Vec2){ 28.0f * TILE_SIZE, FLOOR_Y }, FACING_RIGHT, 5u));
    Courtier *c = &field.items[0];
    int glides = 0, bows = 0;
    bool turned = false;
    for (int i = 0; i < 1500; i++) {
        courtiers_update(&field, &map, FAR_AWAY);
        glides += (c->events & COURTIER_EVENT_GLIDE) ? 1 : 0;
        bows += (c->events & COURTIER_EVENT_BOW) ? 1 : 0;
        turned = turned || c->facing < 0;
        CHECK(c->body.pos.x + c->body.size.x <= 30.0f * TILE_SIZE + 1.0f);      /* it never walks off */
    }
    CHECK(glides > 3 && bows > 1 && turned);
    CHECK(courtier_frame(c) >= 0 && courtier_frame(c) < COURTIER_FRAME_COUNT);
    tilemap_free(&map);
}

static void test_a_courtier_raises_its_arm_then_pirouettes_at_him(void)
{
    TileMap map;
    shelf(&map);
    CourtierField field;
    memset(&field, 0, sizeof field);
    CHECK(courtiers_add(&field, (Vec2){ 40.0f * TILE_SIZE, FLOOR_Y }, FACING_LEFT, 5u));
    Courtier *c = &field.items[0];
    const Rect him = him_at(40.0f * TILE_SIZE - 40.0f);
    bool raised = false, spun = false;
    int raise_ticks = 0;
    float from = 0.0f;
    for (int i = 0; i < 200 && !(spun && c->state == COURTIER_GLIDING); i++) {
        courtiers_update(&field, &map, him);
        raised = raised || (c->events & COURTIER_EVENT_RAISE);
        raise_ticks += c->state == COURTIER_RAISING ? 1 : 0;
        if (c->events & COURTIER_EVENT_SPIN) {
            spun = true;
            from = c->body.pos.x;
        }
        CHECK(courtier_frame(c) >= 0 && courtier_frame(c) < COURTIER_FRAME_COUNT);
    }
    CHECK(raised && spun);
    CHECK_NEAR((float)raise_ticks * TICK_DT, COURTIER_RAISE_TIME, 0.05f);
    CHECK(c->body.pos.x < from - 20.0f);                                        /* a short slide at him */
    CHECK(c->rest > 0.0f);
    tilemap_free(&map);
}

static void test_a_blow_flings_a_courtier_ice_holds_one_and_the_finale_bows_them(void)
{
    TileMap map;
    shelf(&map);
    CourtierField field;
    memset(&field, 0, sizeof field);
    CHECK(courtiers_add(&field, (Vec2){ 20.0f * TILE_SIZE, FLOOR_Y }, FACING_LEFT, 1u));
    CHECK(courtiers_add(&field, (Vec2){ 60.0f * TILE_SIZE, FLOOR_Y }, FACING_LEFT, 2u));
    CHECK(courtiers_count(&field) == 2);
    const Rect first = courtier_rect(&field.items[0]);
    CHECK(courtiers_touching(&field, first) == 0);
    CHECK(courtiers_freeze(&field, first) == 1);
    courtiers_update(&field, &map, FAR_AWAY);
    CHECK(field.items[0].frozen > 0.0f && courtiers_touching(&field, first) < 0);
    CHECK(courtiers_strike(&field, first, 1) == 1);
    CHECK(field.items[0].state == COURTIER_FLUNG && (field.items[0].events & COURTIER_EVENT_STRUCK));
    CHECK(courtiers_strike(&field, first, 1) == 0);
    for (int i = 0; i < 600; i++) {
        courtiers_update(&field, &map, FAR_AWAY);
    }
    CHECK(courtiers_count(&field) == 1);                                        /* gone once off the screen */
    courtiers_curtain(&field);
    for (int i = 0; i < 300; i++) {
        courtiers_update(&field, &map, him_at(60.0f * TILE_SIZE - 40.0f));
        CHECK(!(field.items[1].events & COURTIER_EVENT_RAISE));
    }
    CHECK(field.items[1].state == COURTIER_BOWING);
    courtiers_clear(&field);
    CHECK(courtiers_count(&field) == 0);
    for (int i = 0; i < MAX_COURTIERS; i++) {
        CHECK(courtiers_add(&field, (Vec2){ 100.0f, FLOOR_Y }, FACING_LEFT, 1u));
    }
    CHECK(!courtiers_add(&field, (Vec2){ 100.0f, FLOOR_Y }, FACING_LEFT, 1u));
    CHECK(courtiers_place(&field, &map, 7u, 10, 150, 100) == 0);                /* a full field takes no more */
    courtiers_clear(&field);
    CHECK(courtiers_place(&field, &map, 7u, 10, 150, 100) > 2);
    tilemap_free(&map);
}

/* ---- the Prism Sprite ---- */

static void test_a_prism_sprite_orbits_chimes_and_fires_a_beam_that_stops_at_the_floor(void)
{
    TileMap map;
    shelf(&map);
    PrismSpriteField field;
    memset(&field, 0, sizeof field);
    const Vec2 home = { 40.0f * TILE_SIZE, FLOOR_Y - PRISM_HOVER_UP_PX };
    CHECK(prism_sprites_add(&field, home, FACING_LEFT));
    PrismSprite *s = &field.items[0];
    int tinkles = 0;
    for (int i = 0; i < 400; i++) {
        prism_sprites_update(&field, FAR_AWAY);
        tinkles += (s->events & PRISM_EVENT_TINKLE) ? 1 : 0;
        const Rect r = prism_sprite_rect(s);
        CHECK(fabsf(r.x + r.w / 2.0f - home.x) <= PRISM_ORBIT_PX + PRISM_DRIFT_PX + 2.0f);
    }
    CHECK(tinkles > 0);
    Vec2 from;
    Vec2 way;
    CHECK(!prism_sprite_beam(s, &from, &way));
    const Rect him = him_at(40.0f * TILE_SIZE - 50.0f);
    bool chimed = false, fired = false;
    int push = 0;
    for (int i = 0; i < 300 && !fired; i++) {
        prism_sprites_update(&field, him);
        chimed = chimed || (s->events & PRISM_EVENT_CHIME);
        fired = (s->events & PRISM_EVENT_FIRE) != 0;
    }
    CHECK(chimed && fired);
    bool hit = false;
    while (s->state == PRISM_FIRING) {
        if (prism_sprite_beam(s, &from, &way)) {
            const float reach = (float)prism_beam_reach(&map, from.x, from.y, way);
            CHECK(reach > 0.0f && from.y + way.y * reach <= FLOOR_Y + 4.0f);
            hit = hit || prism_sprites_touching(&field, &map, him, &push) == 0;
        }
        prism_sprites_update(&field, him);
    }
    CHECK(hit && (push == 1 || push == -1));
    CHECK(s->rest > 0.0f);
    tilemap_free(&map);
}

static void test_a_blow_flings_a_prism_sprite_and_ice_stills_it(void)
{
    PrismSpriteField field;
    memset(&field, 0, sizeof field);
    CHECK(prism_sprites_add(&field, (Vec2){ 200.0f, 100.0f }, FACING_RIGHT));
    const Rect box = prism_sprite_rect(&field.items[0]);
    CHECK(prism_sprites_count(&field) == 1);
    CHECK(prism_sprites_freeze(&field, box) == 1);
    prism_sprites_update(&field, FAR_AWAY);
    CHECK(field.items[0].frozen > 0.0f);
    CHECK(prism_sprites_strike(&field, box, -1) == 1);
    CHECK(field.items[0].state == PRISM_FLUNG);
    for (int i = 0; i < 600; i++) {
        prism_sprites_update(&field, FAR_AWAY);
    }
    CHECK(prism_sprites_count(&field) == 0);
    for (int i = 0; i < MAX_PRISM_SPRITES; i++) {
        CHECK(prism_sprites_add(&field, (Vec2){ 100.0f, 80.0f }, FACING_LEFT));
    }
    CHECK(!prism_sprites_add(&field, (Vec2){ 100.0f, 80.0f }, FACING_LEFT));
    prism_sprites_clear(&field);
    CHECK(prism_sprites_count(&field) == 0);
}

/* ---- the Glass Sentinel ---- */

static void test_a_sentinel_marches_plants_and_stamps_a_ripple_across_the_floor(void)
{
    TileMap map;
    shelf(&map);
    GlassSentinelField field;
    memset(&field, 0, sizeof field);
    CHECK(glass_sentinels_add(&field, (Vec2){ 40.0f * TILE_SIZE, FLOOR_Y }, FACING_LEFT));
    GlassSentinel *g = &field.items[0];
    int steps = 0;
    for (int i = 0; i < 400; i++) {
        glass_sentinels_update(&field, &map, FAR_AWAY);
        steps += (g->events & SENTINEL_EVENT_STEP) ? 1 : 0;
    }
    CHECK(steps > 1);
    const Rect him = him_at(g->body.pos.x - 40.0f);
    int plant_ticks = 0, push = 0;
    bool planted = false, stamped = false, rippled = false;
    for (int i = 0; i < 400 && !(stamped && g->state == SENTINEL_MARCHING); i++) {
        glass_sentinels_update(&field, &map, him);
        planted = planted || (g->events & SENTINEL_EVENT_PLANT);
        stamped = stamped || (g->events & SENTINEL_EVENT_STAMP);
        plant_ticks += g->state == SENTINEL_PLANTING ? 1 : 0;
        if (g->ripple > 40.0f) {                                                /* the cracks reach him before it does */
            rippled = rippled || glass_sentinels_touching(&field, him, &push) == 0;
        }
    }
    CHECK(planted && stamped && rippled);
    CHECK_NEAR((float)plant_ticks * TICK_DT, SENTINEL_PLANT_TIME, 0.05f);
    tilemap_free(&map);
}

static void test_a_sentinel_takes_three_blows_and_ice_stills_it(void)
{
    TileMap map;
    shelf(&map);
    GlassSentinelField field;
    memset(&field, 0, sizeof field);
    CHECK(glass_sentinels_add(&field, (Vec2){ 40.0f * TILE_SIZE, FLOOR_Y }, FACING_LEFT));
    GlassSentinel *g = &field.items[0];
    CHECK(glass_sentinels_count(&field) == 1);
    CHECK(glass_sentinels_freeze(&field, glass_sentinel_rect(g)) == 1);
    glass_sentinels_update(&field, &map, FAR_AWAY);
    CHECK(g->frozen > 0.0f);
    for (int blow = 1; blow <= SENTINEL_HITS; blow++) {
        CHECK(glass_sentinels_strike(&field, glass_sentinel_rect(g), 1) == 1);
        CHECK(g->state == (blow < SENTINEL_HITS ? SENTINEL_HURT : SENTINEL_FLUNG));
        CHECK(glass_sentinels_strike(&field, glass_sentinel_rect(g), 1) == 0);       /* not twice for one blow */
        for (int i = 0; i < 60 && blow < SENTINEL_HITS; i++) {
            glass_sentinels_update(&field, &map, FAR_AWAY);
        }
    }
    for (int i = 0; i < 600; i++) {
        glass_sentinels_update(&field, &map, FAR_AWAY);
    }
    CHECK(glass_sentinels_count(&field) == 0);
    for (int i = 0; i < MAX_GLASS_SENTINELS; i++) {
        CHECK(glass_sentinels_add(&field, (Vec2){ 100.0f, FLOOR_Y }, FACING_LEFT));
    }
    CHECK(!glass_sentinels_add(&field, (Vec2){ 100.0f, FLOOR_Y }, FACING_LEFT));
    CHECK(glass_sentinels_place(&field, &map, 7u, 10, 150, 100) == 0);
    glass_sentinels_clear(&field);
    CHECK(glass_sentinels_place(&field, &map, 7u, 10, 150, 100) > 0);
    tilemap_free(&map);
}

/* ---- the Sunlight Hand Mirror ---- */

/* Casts a beam at (col 20, `y`) and flies it until it is over; how many glances, and how far right it got. */
static int cast(TileMap *map, FireballKind kind, float y, int up, const Rect *crystals, int count, float *far_x)
{
    Fireball ball;
    DebrisPool debris;
    memset(&debris, 0, sizeof debris);
    fireball_clear(&ball);
    CHECK(fireball_launch_kind(&ball, (Vec2){ 20.0f * TILE_SIZE, y }, 1, kind));
    CHECK(sunbeam_is(ball.kind));
    sunbeam_aim(&ball, up);
    float furthest = 0.0f;
    int ticks = 0;
    while (ball.state == FIREBALL_FLYING && ticks++ < 200) {
        sunbeam_fly(&ball, map, &debris, crystals, count, 0.0f, 100000.0f);
        furthest = fmaxf(furthest, ball.sun.point[ball.sun.count - 1].x);
    }
    CHECK(ball.state == FIREBALL_FLARE);
    if (far_x != NULL) {
        *far_x = furthest;
    }
    return ball.bounces;
}

static void test_the_mirrors_beam_reaches_glances_and_the_charged_one_goes_farther(void)
{
    TileMap map;
    shelf(&map);
    float thin = 0.0f, wide = 0.0f;
    CHECK(cast(&map, FIREBALL_SUNBEAM, FLOOR_Y - 20.0f, 0, NULL, 0, &thin) == 0);
    CHECK(cast(&map, FIREBALL_SUNBEAM_WIDE, FLOOR_Y - 20.0f, 0, NULL, 0, &wide) == 0);
    CHECK_NEAR(thin - 20.0f * TILE_SIZE, SUN_BEAM_RANGE_PX, 8.0f);
    CHECK_NEAR(wide - 20.0f * TILE_SIZE, SUN_BEAM_WIDE_RANGE_PX, 8.0f);
    CHECK(cast(&map, FIREBALL_SUNBEAM, FLOOR_Y - 20.0f, 1, NULL, 0, NULL) == 1);      /* aimed down: off the floor */
    for (int row = 6; row < 12; row++) {
        tilemap_set(&map, 24, row, TILE_ICE);
    }
    CHECK(cast(&map, FIREBALL_SUNBEAM, FLOOR_Y - 20.0f, 0, NULL, 0, &thin) >= 1);     /* back off a wall */
    CHECK(thin < 24.0f * TILE_SIZE + 2.0f);
    const Rect crystal = { 22.0f * TILE_SIZE, FLOOR_Y - 40.0f, 16.0f, 40.0f };
    CHECK(cast(&map, FIREBALL_SUNBEAM, FLOOR_Y - 20.0f, 0, &crystal, 1, &thin) >= 1);  /* ...and off a crystal */
    CHECK(thin < crystal.x + 2.0f);
    for (int row = 6; row < 12; row++) {
        tilemap_set(&map, 17, row, TILE_ICE);
    }
    CHECK(cast(&map, FIREBALL_SUNBEAM_WIDE, FLOOR_Y - 20.0f, 0, NULL, 0, NULL) == SUN_BEAM_BOUNCES);      /* between two walls: three glances and no more */
    CHECK(!sunbeam_is(FIREBALL_HARPOON));
    tilemap_free(&map);
}

static void test_fire_casts_the_beam_a_held_fire_the_wide_one_and_up_aims_it(void)
{
    Game game;
    hall(&game);
    game.player.has_lantern = true;
    game.player.lantern_is_mirror = true;
    run(&game, 10);
    Input input = { 0, 0, 0 };
    input_update(&input, BUTTON_FIRE | BUTTON_UP);
    game_update(&game, &input);
    for (int i = 0; i < 6; i++) {
        input_update(&input, BUTTON_UP);
        game_update(&game, &input);
    }
    CHECK(game.fireball.kind == FIREBALL_SUNBEAM && game.fireball.sun.way.y < 0.0f);
    run(&game, 120);
    input_update(&input, BUTTON_FIRE);
    game_update(&game, &input);
    for (int i = 0; i < (int)(MIRROR_CHARGE_TIME / TICK_DT) + 10; i++) {
        input_update(&input, BUTTON_FIRE);
        game_update(&game, &input);
    }
    bool wide = false;
    for (int i = 0; i < 12 && !wide; i++) {
        input_update(&input, 0u);
        game_update(&game, &input);
        wide = game.fireball.kind == FIREBALL_SUNBEAM_WIDE;
    }
    CHECK(wide);
    CHECK(game.player.mirror_cooldown > 0.0f);
    game_free(&game);
}

static void test_the_polished_floor_lets_him_slide_farther_than_any_ice(void)
{
    float slid[2];
    for (int polished = 0; polished < 2; polished++) {
        Game game;
        hall(&game);
        if (!polished) {
            game.halls.present = false;
            game.params.theme = LEVEL_THEME_LAKE;
        }
        run(&game, 10);
        Input input = { 0, 0, 0 };
        for (int i = 0; i < 180; i++) {
            input_update(&input, BUTTON_RIGHT);
            game_update(&game, &input);
        }
        const float from = game.player.body.pos.x;
        for (int i = 0; i < 1200; i++) {
            input_update(&input, 0u);
            game_update(&game, &input);
        }
        slid[polished] = game.player.body.pos.x - from;
        game_free(&game);
    }
    CHECK(slid[0] > 10.0f);
    CHECK(slid[1] > slid[0] * 1.3f);
}

static void test_the_mirror_is_carried_on_and_kept(void)
{
    Game game;
    hall(&game);
    game.player.has_lantern = true;
    game.player.lantern_is_mirror = true;
    const Carry carry = carry_of(&game);
    CHECK(carry.has_lantern && carry.lantern_is_mirror);
    game.player.has_lantern = false;
    game.player.lantern_is_mirror = false;
    carry_apply(&game, &carry);
    CHECK(game.player.has_lantern && game.player.lantern_is_mirror);
    game_free(&game);
}

/* ---- the palace's machines ---- */

static void test_a_lit_socket_lays_its_bridge_of_light(void)
{
    Game game;
    hall(&game);
    HallsProp *socket = put(&game, QPROP_SOCKET, 16.0f * TILE_SIZE, FLOOR_Y);
    HallsProp *span = put(&game, QPROP_BRIDGE, 22.0f * TILE_SIZE, 9.0f * TILE_SIZE);
    game.halls.sockets[0] = (HallsSocket){ .prop = (int)(socket - game.halls.props.items), .opens = HOPEN_BRIDGE, .col = 20, .row = 9, .cols = 4, .col2 = 26, .row2 = 7, .cols2 = 2,
                                           .bridge = (int)(span - game.halls.props.items), .bridge2 = -1, .panel = -1 };
    game.halls.socket_count = 1;
    CHECK(rect_overlaps(game_halls_socket_rect(socket), (Rect){ socket->x - 2.0f, socket->y - 12.0f, 4.0f, 4.0f }));
    run(&game, 5);
    CHECK(tilemap_get(&game.map, 20, 9) == TILE_EMPTY);
    game.player.has_lantern = true;
    game.player.lantern_is_mirror = true;
    Input input = { 0, 0, 0 };
    input_update(&input, BUTTON_FIRE);
    bool rang = false, bridged = false;
    for (int i = 0; i < 60; i++) {
        game_update(&game, &input);
        rang = rang || happened(&game, HEV_SOCKET) > 0;
        bridged = bridged || happened(&game, HEV_BRIDGE) > 0;
        input_update(&input, 0u);
    }
    CHECK(rang && bridged && game.halls.sockets[0].lit);
    CHECK(tilemap_get(&game.map, 20, 9) == TILE_HARPOON_STEP && tilemap_get(&game.map, 27, 7) == TILE_HARPOON_STEP);
    CHECK(span->state == 1 && socket->state == 1);                  /* the burst is over: it burns steady */
    game_free(&game);
}

static void test_a_sliding_panel_slams_back_and_a_lever_or_a_socket_holds_it(void)
{
    Game game;
    hall(&game);
    CHECK(portcullises_add(&game.halls.bars, 30, 7, 5, 0.0f));
    game.halls.bars.items[0].cols = 2;
    const Rect box = portcullis_lever_rect(&game.halls.bars.items[0]);
    HallsProp *panel = put(&game, QPROP_SLIDING_PANEL, 31.0f * TILE_SIZE, FLOOR_Y);
    HallsProp *lever = put(&game, QPROP_LEVER, box.x + box.w / 2.0f, box.y + box.h);
    game.halls.panels[0] = (HallsPanel){ (int)(panel - game.halls.props.items), (int)(lever - game.halls.props.items) };
    game.halls.panel_count = 1;
    int warns = 0, slams = 0, opens = 0;
    bool both = false;
    for (int i = 0; i < 900; i++) {
        game_update(&game, &(Input){ 0 });
        warns += happened(&game, HEV_PANEL_WARN);
        slams += happened(&game, HEV_PANEL_SLAM);
        opens += happened(&game, HEV_PANEL_OPEN);
        both = both || (tilemap_get(&game.map, 30, 9) == TILE_GATE && tilemap_get(&game.map, 31, 9) == TILE_GATE);
        CHECK(panel->age >= 0.0f && panel->age <= 1.0f);
    }
    CHECK(warns > 0 && slams > 0 && opens > 0 && both);
    game.player.body.pos = (Vec2){ box.x - 14.0f, FLOOR_Y - game.player.body.size.y };
    game.player.facing = FACING_RIGHT;
    game.player.punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
    game_update(&game, &(Input){ 0 });
    CHECK(happened(&game, HEV_LEVER) == 1 && game.halls.bars.items[0].held);
    for (int i = 0; i < 900; i++) {
        game_update(&game, &(Input){ 0 });
        CHECK(tilemap_get(&game.map, 30, 9) == TILE_EMPTY);
    }
    CHECK(lever->state == 1 && panel->state == 2);
    game_free(&game);
}

static void test_a_socket_may_hold_a_panel_aside(void)
{
    Game game;
    hall(&game);
    CHECK(portcullises_add(&game.halls.bars, 30, 7, 5, 0.0f));
    HallsProp *socket = put(&game, QPROP_SOCKET, 16.0f * TILE_SIZE, FLOOR_Y);
    game.halls.sockets[0] = (HallsSocket){ .prop = (int)(socket - game.halls.props.items), .opens = HOPEN_GATE, .bridge = -1, .bridge2 = -1, .panel = 0 };
    game.halls.socket_count = 1;
    game.player.has_lantern = true;
    game.player.lantern_is_mirror = true;
    run(&game, 5);
    Input input = { 0, 0, 0 };
    input_update(&input, BUTTON_FIRE);
    for (int i = 0; i < 40; i++) {
        game_update(&game, &input);
        input_update(&input, 0u);
    }
    CHECK(game.halls.sockets[0].lit && game.halls.bars.items[0].held);
    game_free(&game);
}

static void test_the_pulsing_beams_flash_and_shove_and_the_steady_ones_only_shine(void)
{
    const HallsBeam pulsing = { 0.0f, 0.0f, 1.5707963f, 100, true, 0.0f };
    const HallsBeam steady = { 0.0f, 0.0f, 1.5707963f, 100, false, 0.0f };
    CHECK(game_halls_beam_state(&pulsing, 0.1f) == HALLS_BEAM_LIT);
    CHECK(game_halls_beam_state(&pulsing, HALLS_BEAM_ON_TIME + 0.1f) == HALLS_BEAM_DARK);
    CHECK(game_halls_beam_state(&pulsing, HALLS_BEAM_ON_TIME + HALLS_BEAM_OFF_TIME - 0.1f) == HALLS_BEAM_WARNING);
    CHECK(game_halls_beam_state(&steady, HALLS_BEAM_ON_TIME + 0.1f) == HALLS_BEAM_LIT);
    for (int kind = 0; kind < 2; kind++) {
        Game game;
        hall(&game);
        const float x = 10.0f * TILE_SIZE;
        game.halls.beams[0] = (HallsBeam){ x, FLOOR_Y - 90.0f, 1.5707963f, 90, kind == 1, HALLS_BEAM_ON_TIME + 0.1f };
        game.halls.beam_count = 1;
        int on = 0;
        bool shoved = false;
        for (int i = 0; i < 400; i++) {
            game_update(&game, &(Input){ 0 });
            on += happened(&game, HEV_BEAM_ON);
            shoved = shoved || game.player.invulnerable_timer > 0.0f;
        }
        CHECK(shoved == (kind == 1));
        CHECK((on > 0) == (kind == 1));
        game_free(&game);
    }
}

static void test_spikes_and_icicles_prick_coins_are_taken_and_sculptures_break(void)
{
    const HallsPropKind hazards[2] = { QPROP_SPIKES, QPROP_ICICLES };
    for (int i = 0; i < 2; i++) {
        Game game;
        hall(&game);
        put(&game, hazards[i], 10.0f * TILE_SIZE + 6.0f, FLOOR_Y);
        bool rang = false;
        for (int t = 0; t < 30; t++) {
            game_update(&game, &(Input){ 0 });
            rang = rang || happened(&game, i == 0 ? HEV_SPIKES : HEV_ICICLE) > 0;
        }
        CHECK(rang && game.player.invulnerable_timer > 0.0f);
        game_free(&game);
    }
    Game game;
    hall(&game);
    HallsProp *coin = put(&game, QPROP_COIN, 10.0f * TILE_SIZE + 6.0f, FLOOR_Y);
    const int money = game.money;
    game_update(&game, &(Input){ 0 });
    CHECK(!coin->active && game.money == money + COIN_VALUE && happened(&game, HEV_COIN) == 1);
    HallsProp *swan = put(&game, QPROP_SWAN, game.player.body.pos.x + 24.0f, FLOOR_Y);
    CHECK(game_halls_thing_rect(swan).h > 0.0f);
    game.player.facing = FACING_RIGHT;
    game.player.punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
    game_update(&game, &(Input){ 0 });
    CHECK(swan->kind == QPROP_SHARDS && happened(&game, HEV_SHATTER) == 1);
    CHECK(game_halls_thing_rect(swan).w == 0.0f);
    game_free(&game);
}

static void test_a_thrown_cane_strikes_the_court_and_the_sculptures(void)
{
    for (int kind = 0; kind < 4; kind++) {
        Game game;
        hall(&game);
        const float x = 20.0f * TILE_SIZE;
        Rect box = { 0.0f, 0.0f, 0.0f, 0.0f };
        HallsProp *angel = NULL;
        if (kind == 0) {
            CHECK(courtiers_add(&game.halls.courtiers, (Vec2){ x, FLOOR_Y }, FACING_LEFT, 1u));
            box = courtier_rect(&game.halls.courtiers.items[0]);
        } else if (kind == 1) {
            CHECK(prism_sprites_add(&game.halls.prisms, (Vec2){ x, 100.0f }, FACING_LEFT));
            box = prism_sprite_rect(&game.halls.prisms.items[0]);
        } else if (kind == 2) {
            CHECK(glass_sentinels_add(&game.halls.sentinels, (Vec2){ x, FLOOR_Y }, FACING_LEFT));
            box = glass_sentinel_rect(&game.halls.sentinels.items[0]);
        } else {
            angel = put(&game, QPROP_ANGEL, x, FLOOR_Y);
            box = game_halls_thing_rect(angel);
        }
        Projectile *p = &game.projectiles.items[0];
        memset(p, 0, sizeof *p);
        p->state = PROJECTILE_FLYING;
        p->body.pos = (Vec2){ box.x + 2.0f, box.y + 2.0f };
        p->body.size = (Vec2){ 4.0f, 4.0f };
        p->body.vel = (Vec2){ kind % 2 ? -100.0f : 100.0f, 0.0f };
        game_strike_halls_with_projectiles(&game);
        CHECK(p->state != PROJECTILE_FLYING);
        game.halls.present = false;
        game_strike_halls_with_projectiles(&game);                  /* (elsewhere it does nothing) */
        game_free(&game);
    }
}

/* ---- the generated stage ---- */

static void test_the_stage_is_built_in_the_briefs_order_with_every_construct(void)
{
    const StageList list = stage_list();
    const Stage *stage = stage_at(&list, stage_find(&list, "snow-queens-halls"));
    CHECK(stage != NULL && stage->theme == LEVEL_THEME_HALLS && !stage->coming_soon);
    static const HallsPartKind k_order[] = { HPART_STAIRS, HPART_PANEL, HPART_COIN_ROOM, HPART_PANEL, HPART_ALCOVE, HPART_CHASM, HPART_CHASM, HPART_CONSERVATORY, HPART_CHASM,
                                             HPART_COIN_ROOM, HPART_CLIMB, HPART_LIFT, HPART_CLIMB, HPART_PLATFORMS, HPART_PANEL, HPART_CRUMBLE, HPART_CLIMB, HPART_DOORS };
    for (int d = 0; d < 3; d++) {
        for (uint32_t seed = 1; seed <= 6; seed++) {
            const LevelParams params = level_params_for_theme(LEVEL_THEME_HALLS, (float)d * 0.5f);
            Level level;
            CHECK(level_generate(&level, &params, seed * 7919u));
            const Halls *halls = &level.halls;
            CHECK(halls->present);
            CHECK(halls->layout.part_count == (int)(sizeof k_order / sizeof k_order[0]));
            for (int i = 0; i < halls->layout.part_count; i++) {
                CHECK(halls->layout.parts[i].kind == k_order[i]);
            }
            int fairies = 0, kinds[QPROP_KIND_COUNT] = { 0 };
            for (int i = 0; i < MAX_VILLAGERS; i++) {
                fairies += level.villagers.items[i].active ? 1 : 0;
            }
            for (int i = 0; i < MAX_HALLS_PROPS; i++) {
                kinds[halls->props.items[i].kind] += halls->props.items[i].active ? 1 : 0;
            }
            CHECK(fairies == HALLS_FAIRIES);
            CHECK(level.lantern.mirror);
            CHECK(kinds[QPROP_MIRROR] > 8 && kinds[QPROP_MIRROR_DOOR] + kinds[QPROP_MIRROR_LEDGE] > 0);
            CHECK(kinds[QPROP_THRONE_DOORS] == 1 && kinds[QPROP_SLIDING_PANEL] == 3 && kinds[QPROP_LEVER] == 3);
            CHECK(kinds[QPROP_SOCKET] == 3 && kinds[QPROP_BRIDGE] == 4);
            CHECK(kinds[QPROP_CHANDELIER] >= 3 && kinds[QPROP_LIFT] == 1 && kinds[QPROP_PLATFORM] == 2);
            CHECK(kinds[QPROP_SWAN] > 0 && kinds[QPROP_ANGEL] > 0 && kinds[QPROP_ROSES] > 0 && kinds[QPROP_SPIKES] > 0 && kinds[QPROP_ICICLES] > 0 && kinds[QPROP_COIN] > 20);
            CHECK(halls->beam_count > 4 && halls->loft_in.x > 0.0f);
            CHECK(courtiers_count(&halls->courtiers) > 5 && prism_sprites_count(&halls->prisms) > 2 && glass_sentinels_count(&halls->sentinels) > 0);
            CHECK(movers_count(&level.workshop.movers) == 6);
            level_free(&level);
        }
    }
}

static void test_the_chandeliers_carry_and_sweep(void)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_HALLS, 0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 12007u, &params));
    CHECK(game.halls.link_count > 0 && game.halls.sweep_count > 0);
    float moved = 0.0f, swung = 0.0f;
    int sweeps = 0;
    const HallsProp *rider = &game.halls.props.items[game.halls.links[0].prop];
    const HallsProp *low = &game.halls.props.items[game.halls.sweeps[0].prop];
    const float from = rider->x;
    for (int i = 0; i < 400; i++) {
        game_update(&game, &(Input){ 0 });
        const Mover *mover = &game.workshop.movers.items[game.halls.links[0].mover];
        CHECK_NEAR(rider->x, mover->pos.x + mover->width / 2.0f, 0.01f);
        CHECK_NEAR(rider->y, mover->pos.y, 0.01f);
        moved = fmaxf(moved, fabsf(rider->x - from));
        swung = fmaxf(swung, fabsf(low->x - low->anchor));
        sweeps += happened(&game, HEV_SWEEP);
    }
    CHECK(moved > 20.0f && sweeps > 1);
    CHECK_NEAR(swung, HALLS_SWEEP_PX, 1.0f);
    const Rect box = game_halls_sweep_rect(low);
    game.player.body.pos = (Vec2){ box.x, box.y };
    game.player.invulnerable_timer = 0.0f;
    game_shove_player_from_halls_chandeliers(&game);
    CHECK(game.player.invulnerable_timer > 0.0f);
    game_free(&game);
}

static void test_freeing_every_fairy_opens_the_hidden_room(void)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_HALLS, 0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 12007u, &params));
    game_update(&game, &(Input){ 0 });
    CHECK(!game.halls.loft_open);
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (game.villagers.items[i].active) {
            const Vec2 feet = game.villagers.items[i].feet;
            (void)villagers_swirl(&game.villagers, (Rect){ feet.x - 4.0f, feet.y - 12.0f, 8.0f, 8.0f });
        }
    }
    bool opened = false;
    for (int i = 0; i < 600 && !opened; i++) {
        game_update(&game, &(Input){ 0 });
        opened = happened(&game, HEV_LOFT) == 1;
    }
    CHECK(opened && game.halls.loft_open);
    game.player.body.pos = (Vec2){ game.halls.loft_in.x - game.player.body.size.x / 2.0f, game.halls.loft_in.y - game.player.body.size.y };
    game.player.body.vel = (Vec2){ 0.0f, 0.0f };
    bool went = false, came = false;
    Input input = { 0, 0, 0 };
    for (int i = 0; i < 240; i++) {
        input_update(&input, i > 10 && i < 40 ? BUTTON_DOWN : 0u);
        game_update(&game, &input);
        went = went || happened(&game, HEV_WARP) > 0;
        (void)game_warp_arrive(&game);                  /* (the app does this behind the one fade: housewalk.c) */
        came = came || game.player.body.pos.y < 7.0f * TILE_SIZE;
    }
    CHECK(went && came);
    game_free(&game);
}

static void test_the_doors_end_it_with_bows_and_broken_mirrors(void)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_HALLS, 0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 12007u, &params));
    game.single_stage = true;
    game.claire.present = false;
    game.player.body.pos = (Vec2){ (float)(game.goal_col * TILE_SIZE - 20), (float)(game.goal_row * TILE_SIZE) - game.player.body.size.y };
    game.camera.x = (float)(game.goal_col * TILE_SIZE - VIEW_W + 60);
    Input input = { 0, 0, 0 };
    int broke = 0, finales = 0;
    for (int i = 0; i < 180; i++) {
        input_update(&input, BUTTON_RIGHT);
        game_update(&game, &input);
        broke += happened(&game, HEV_MIRROR_BREAK);
        finales += happened(&game, HEV_FINALE);
    }
    CHECK(game.halls.finale && finales == 1);
    CHECK(broke >= 2);
    bool bowing = false;
    for (int i = 0; i < MAX_COURTIERS; i++) {
        bowing = bowing || (game.halls.courtiers.items[i].active && game.halls.courtiers.items[i].state == COURTIER_BOWING);
    }
    CHECK(bowing);
    game_free(&game);
}

/* ---- the ways across and up, walked for real ---- */

static const HallsPart *part_of(const Game *game, HallsPartKind kind)
{
    for (int i = 0; i < game->halls.layout.part_count; i++) {
        if (game->halls.layout.parts[i].kind == kind) {
            return &game->halls.layout.parts[i];
        }
    }
    CHECK(false);
    return &game->halls.layout.parts[0];
}

/* The stage with nothing in it that shoves, and him standing with his feet at (x, y). */
static void walk_start(Game *game, uint32_t seed)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_HALLS, 0.5f);
    CHECK(game_init(game, VIEW_W, seed, &params));
    courtiers_clear(&game->halls.courtiers);
    prism_sprites_clear(&game->halls.prisms);
    glass_sentinels_clear(&game->halls.sentinels);
    game->halls.beam_count = 0;
    game->halls.sweep_count = 0;
    for (int i = 0; i < MAX_HALLS_PROPS; i++) {
        HallsProp *p = &game->halls.props.items[i];
        p->active = p->active && p->kind != QPROP_SPIKES && p->kind != QPROP_ICICLES;
    }
    game->claire.present = false;
}

static void stand(Game *game, float x, float y)
{
    game->player.body.pos = (Vec2){ x - game->player.body.size.x / 2.0f, y - game->player.body.size.y };
    game->player.body.vel = (Vec2){ 0.0f, 0.0f };
    game->player.on_ground = true;
    game->camera.x = fmaxf(0.0f, x - (float)VIEW_W / 2.0f);
}

static float feet_of(const Game *game)
{
    return game->player.body.pos.y + game->player.body.size.y;
}

static float mid_of(const Game *game)
{
    return game->player.body.pos.x + game->player.body.size.x / 2.0f;
}

static void press(Game *game, Input *input, uint32_t held)
{
    input_update(input, held);
    game_update(game, input);
}

/* Jumps toward `x`, steering, until he is down again; true when he stands within 10 px of it with his feet at `feet`. */
static bool hop_to(Game *game, Input *input, float x, float feet)
{
    press(game, input, 0u);
    bool left_ground = false;
    for (int i = 0; i < 180; i++) {
        const float ahead = x - mid_of(game);
        const float coast = game->player.body.vel.x * 0.18f;
        uint32_t held = ahead - coast > 3.0f ? BUTTON_RIGHT : (ahead - coast < -3.0f ? BUTTON_LEFT : 0u);
        held |= i < 30 ? BUTTON_JUMP : 0u;
        press(game, input, held);
        left_ground = left_ground || !game->player.on_ground;
        if (left_ground && game->player.on_ground) {
            break;
        }
    }
    return game->player.on_ground && fabsf(mid_of(game) - x) <= 12.0f && fabsf(feet_of(game) - feet) <= 1.0f;
}

static void test_a_chandelier_carries_him_over_its_chasm(void)
{
    Game game;
    walk_start(&game, 12007u);
    const HallsPart *part = part_of(&game, HPART_CHASM);
    const float left = (float)(part->col * TILE_SIZE), right = (float)((part->col + part->cols) * TILE_SIZE), floor = (float)(part->row * TILE_SIZE);
    const Mover *deck = NULL;
    for (int i = 0; i < game.halls.link_count; i++) {
        const Mover *m = &game.workshop.movers.items[game.halls.links[i].mover];
        if (m->pos.x > left && m->pos.x < right) {
            deck = m;
        }
    }
    CHECK(deck != NULL);
    if (deck != NULL) {
        Input input = { 0, 0, 0 };
        stand(&game, left - 8.0f, floor);
        for (int i = 0; i < 900 && deck->pos.x > left + 10.0f; i++) {
            press(&game, &input, 0u);
        }
        CHECK(hop_to(&game, &input, deck->pos.x + deck->width / 2.0f, deck->pos.y));
        for (int i = 0; i < 900 && deck->pos.x + deck->width < right - 10.0f; i++) {
            press(&game, &input, 0u);
        }
        CHECK(fabsf(feet_of(&game) - deck->pos.y) <= 1.0f);                      /* he rode it over */
        CHECK(hop_to(&game, &input, right + 20.0f, floor));
        CHECK(game.deaths == 0);
    }
    game_free(&game);
}

/* The two rising crystals: there is a moment from which three hops take him over. */
static void test_the_floating_crystals_can_be_crossed(void)
{
    bool crossed = false;
    for (int wait = 0; wait < 360 && !crossed; wait += 12) {
        Game game;
        walk_start(&game, 12007u);
        const HallsPart *part = part_of(&game, HPART_PLATFORMS);
        const float left = (float)(part->col * TILE_SIZE), floor = (float)(part->row * TILE_SIZE);
        const float right = (float)((part->col + part->cols) * TILE_SIZE);
        Input input = { 0, 0, 0 };
        stand(&game, left - 6.0f, floor);
        for (int i = 0; i < wait; i++) {
            press(&game, &input, 0u);
        }
        bool ok = true;
        for (int step = 0; step < 2 && ok; step++) {
            const float x = left + (float)(2 + 3 * step) * TILE_SIZE;
            const float before = mid_of(&game);
            press(&game, &input, 0u);
            bool left_ground = false;
            for (int i = 0; i < 180 && !(left_ground && game.player.on_ground); i++) {
                const float ahead = x - mid_of(&game) - game.player.body.vel.x * 0.18f;
                press(&game, &input, (ahead > 3.0f ? BUTTON_RIGHT : (ahead < -3.0f ? BUTTON_LEFT : 0u)) | (i < 24 ? BUTTON_JUMP : 0u));
                left_ground = left_ground || !game.player.on_ground;
            }
            ok = game.player.on_ground && game.deaths == 0 && mid_of(&game) > before + 16.0f && fabsf(mid_of(&game) - x) <= 16.0f;
        }
        if (ok) {
            crossed = hop_to(&game, &input, right + 16.0f, floor) && game.deaths == 0;
        }
        game_free(&game);
    }
    CHECK(crossed);
}

static void fire_at(Game *game, Input *input)
{
    press(game, input, BUTTON_RIGHT | BUTTON_FIRE);
    for (int i = 0; i < 60; i++) {
        press(game, input, 0u);
    }
}

static void test_the_hidden_socket_opens_the_way_up_to_the_conservatory(void)
{
    for (uint32_t seed = 1; seed <= 4; seed++) {
        Game game;
        walk_start(&game, seed * 12007u);
        const HallsPart *part = part_of(&game, HPART_CONSERVATORY);
        const float col = (float)(part->col * TILE_SIZE), floor = (float)(part->row * TILE_SIZE);
        game.player.has_lantern = true;
        game.player.lantern_is_mirror = true;
        game.lantern_item.active = false;
        Input input = { 0, 0, 0 };
        stand(&game, col - 10.0f, floor);
        for (int i = 0; i < 10; i++) {
            press(&game, &input, 0u);
        }
        CHECK(hop_to(&game, &input, col + 6.0f, floor - 3.0f * TILE_SIZE));      /* up on the little shelf */
        fire_at(&game, &input);
        CHECK(tilemap_get(&game.map, part->col + 3, part->row - 2) == TILE_HARPOON_STEP);
        CHECK(hop_to(&game, &input, col + 4.0f * TILE_SIZE, floor - 2.0f * TILE_SIZE));
        CHECK(hop_to(&game, &input, col + 7.0f * TILE_SIZE, floor - 4.0f * TILE_SIZE));
        CHECK(hop_to(&game, &input, col + 10.5f * TILE_SIZE, floor - 6.0f * TILE_SIZE));
        CHECK(game.deaths == 0);
        game_free(&game);
    }
}

static void test_the_alcoves_bridge_and_the_lift_reach_their_coins(void)
{
    Game game;
    walk_start(&game, 12007u);
    const HallsPart *part = part_of(&game, HPART_ALCOVE);
    const float col = (float)(part->col * TILE_SIZE), floor = (float)(part->row * TILE_SIZE);
    game.player.has_lantern = true;
    game.player.lantern_is_mirror = true;
    game.lantern_item.active = false;
    Input input = { 0, 0, 0 };
    stand(&game, col + 8.0f * TILE_SIZE, floor);
    for (int i = 0; i < 10; i++) {
        press(&game, &input, 0u);
    }
    fire_at(&game, &input);
    const int money = game.money;
    stand(&game, col + 11.0f * TILE_SIZE, floor);
    for (int i = 0; i < 10; i++) {
        press(&game, &input, 0u);
    }
    CHECK(hop_to(&game, &input, col + 13.0f * TILE_SIZE, floor - 2.0f * TILE_SIZE));
    CHECK(hop_to(&game, &input, col + 15.0f * TILE_SIZE, floor - 4.0f * TILE_SIZE));
    CHECK(game.money > money);
    const HallsPart *lift = part_of(&game, HPART_LIFT);
    const float x = (float)(lift->col * TILE_SIZE), ground = (float)(lift->row * TILE_SIZE);
    const Mover *cage = NULL;
    for (int i = 0; i < game.halls.link_count; i++) {
        const Mover *m = &game.workshop.movers.items[game.halls.links[i].mover];
        if (m->kind == MOVER_LIFT && fabsf(m->pos.x - (x + 4.0f * TILE_SIZE)) < 1.0f) {
            cage = m;
        }
    }
    CHECK(cage != NULL);
    if (cage != NULL) {
        stand(&game, x + 3.0f * TILE_SIZE, ground);
        for (int i = 0; i < 900 && !(cage->pos.y > ground - MOVER_THICK - 2.0f); i++) {
            press(&game, &input, 0u);
        }
        CHECK(hop_to(&game, &input, x + 5.0f * TILE_SIZE, cage->pos.y));
        for (int i = 0; i < 900 && cage->pos.y > ground - 4.0f * TILE_SIZE + 2.0f; i++) {
            press(&game, &input, 0u);
        }
        CHECK(hop_to(&game, &input, x + 7.5f * TILE_SIZE, ground - 4.0f * TILE_SIZE));
    }
    game_free(&game);
}

static void test_the_court_shoves_him_when_they_touch(void)
{
    for (int kind = 0; kind < 3; kind++) {
        Game game;
        hall(&game);
        const float x = 10.0f * TILE_SIZE;
        if (kind == 0) {
            CHECK(courtiers_add(&game.halls.courtiers, (Vec2){ x + 8.0f, FLOOR_Y }, FACING_LEFT, 1u));
        } else if (kind == 1) {
            CHECK(prism_sprites_add(&game.halls.prisms, (Vec2){ x, FLOOR_Y - 10.0f }, FACING_LEFT));
        } else {
            CHECK(glass_sentinels_add(&game.halls.sentinels, (Vec2){ x + 8.0f, FLOOR_Y }, FACING_LEFT));
        }
        bool shoved = false;
        for (int i = 0; i < 90 && !shoved; i++) {
            game_update(&game, &(Input){ 0 });
            shoved = game.player.invulnerable_timer > 0.0f;
        }
        CHECK(shoved);
        game_free(&game);
    }
}

static void test_a_beam_in_open_air_runs_its_length_opens_presents_and_turns_at_a_corner(void)
{
    TileMap map;
    shelf(&map);
    CHECK(prism_beam_reach(&map, 400.0f, 100.0f, (Vec2){ 1.0f, 0.0f }) == (int)PRISM_BEAM_LENGTH);
    Fireball ball;
    DebrisPool debris;
    memset(&debris, 0, sizeof debris);
    fireball_clear(&ball);
    tilemap_set(&map, 23, 10, TILE_PRESENT);
    CHECK(fireball_launch_kind(&ball, (Vec2){ 20.0f * TILE_SIZE, 10.0f * TILE_SIZE + 4.0f }, 1, FIREBALL_SUNBEAM));
    sunbeam_aim(&ball, 0);
    bool broke = false;
    for (int i = 0; i < 60 && ball.state == FIREBALL_FLYING; i++) {
        fireball_update(&ball, &map, &debris, 0.0f, 100000.0f);
        broke = broke || (ball.events & FIREBALL_EVENT_BURNED);
    }
    CHECK(broke && tilemap_get(&map, 23, 10) == TILE_EMPTY);
    fireball_clear(&ball);
    CHECK(fireball_launch_kind(&ball, (Vec2){ 100.0f, 30.0f }, 1, FIREBALL_SUNBEAM));
    sunbeam_aim(&ball, -1);                                                     /* up and out of the screen */
    for (int i = 0; i < 90 && ball.state == FIREBALL_FLYING; i++) {
        fireball_update(&ball, &map, &debris, 0.0f, 100000.0f);
    }
    CHECK(ball.state != FIREBALL_FLYING);
    fireball_clear(&ball);                                                      /* dead on a corner: straight back */
    const Rect corner = { 164.0f, 164.0f, 16.0f, 16.0f };
    CHECK(fireball_launch_kind(&ball, (Vec2){ 147.0f, 147.0f }, 1, FIREBALL_SUNBEAM));
    sunbeam_aim(&ball, 1);
    for (int i = 0; i < 4 && ball.bounces == 0; i++) {
        sunbeam_fly(&ball, &map, &debris, &corner, 1, 0.0f, 100000.0f);
    }
    CHECK(ball.bounces == 1 && ball.sun.way.x < 0.0f && ball.sun.way.y < 0.0f && ball.dir == -1);
    tilemap_free(&map);
}

static void heard(Sfx *sfx, const Game *game, bool got[SOUND_COUNT])
{
    sfx_update(sfx, game);
    for (int i = 0; i < sfx->count; i++) {
        got[sfx->events[i].sound] = true;
    }
}

static void test_the_mirror_is_heard_from_its_pickup_to_its_strike(void)
{
    static bool got[SOUND_COUNT];
    memset(got, 0, sizeof got);
    Game game;
    hall(&game);
    fire_lantern_pickup_set(&game.lantern_item, (Vec2){ 12.0f * TILE_SIZE, FLOOR_Y });
    game.lantern_item.mirror = true;
    Sfx sfx;
    sfx_init(&sfx, 1u);
    Fx fx;
    fx_init(&fx, VIEW_W, 1u);
    Input input = { 0, 0, 0 };
    heard(&sfx, &game, got);
    stand(&game, 12.0f * TILE_SIZE, FLOOR_Y);                                   /* over it: down takes it up */
    for (int i = 0; i < 30 && !game.player.has_lantern; i++) {
        press(&game, &input, i > 5 ? BUTTON_DOWN : 0u);
        heard(&sfx, &game, got);
    }
    CHECK(game.player.has_lantern && game.player.lantern_is_mirror && got[SOUND_MIRROR_PICKUP]);
    for (int row = 6; row < 12; row++) {
        tilemap_set(&game.map, 18, row, TILE_ICE);                              /* a wall to glance off */
    }
    for (int i = 0; i < 90; i++) {
        press(&game, &input, i == 30 ? BUTTON_RIGHT | BUTTON_FIRE : 0u);
        heard(&sfx, &game, got);
        fx_update(&fx, &game);
    }
    CHECK(got[SOUND_MIRROR_FLASH] && got[SOUND_MIRROR_BOUNCE]);
    for (int row = 6; row < 12; row++) {
        tilemap_set(&game.map, 18, row, TILE_EMPTY);
    }
    CHECK(courtiers_add(&game.halls.courtiers, (Vec2){ 26.0f * TILE_SIZE, FLOOR_Y }, FACING_LEFT, 1u));       /* out of its sight: it does not come at him while he charges */
    for (int i = 0; i < (int)(MIRROR_CHARGE_TIME / TICK_DT) + 90; i++) {
        press(&game, &input, i < (int)(MIRROR_CHARGE_TIME / TICK_DT) + 10 ? BUTTON_FIRE : 0u);
        heard(&sfx, &game, got);
        fx_update(&fx, &game);
    }
    CHECK(got[SOUND_MIRROR_CHARGED]);
    CHECK(got[SOUND_MIRROR_WIDE]);
    CHECK(got[SOUND_MIRROR_HIT]);
    game_free(&game);
}

/* A short stage leaves out what does not fit, and still ends at the doors. */
static void test_a_short_palace_leaves_parts_out(void)
{
    LevelParams params = level_params_for_theme(LEVEL_THEME_HALLS, 0.5f);
    params.length_cols = 320;
    Level level;
    CHECK(level_generate(&level, &params, 7919u));
    CHECK(level.halls.layout.part_count < 18);
    CHECK(level.halls.layout.parts[level.halls.layout.part_count - 1].kind == HPART_DOORS);
    level_free(&level);
}

static void test_claire_walks_the_same_polished_floor(void)
{
    Game game;
    walk_start(&game, 12007u);
    game.claire.present = true;
    game_update(&game, &(Input){ 0 });
    CHECK(game.claire.player.polished);
    game_free(&game);
}

/* Every fixed beam's lamp hangs clear under the top (room for the lamp and its chain) and its light comes down to a floor. */
static void test_every_beam_hangs_from_a_lamp_and_falls_on_a_floor(void)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_HALLS, 0.5f);
    for (uint32_t seed = 1; seed <= 6; seed++) {
        Level level;
        CHECK(level_generate(&level, &params, seed * 7919u));
        for (int i = 0; i < level.halls.beam_count; i++) {
            const HallsBeam *beam = &level.halls.beams[i];
            const float end_x = beam->x + cosf(beam->angle) * (float)beam->length, end_y = beam->y + sinf(beam->angle) * (float)beam->length;
            CHECK(beam->y >= HALLS_BEAM_LOFT_HANG_PX);
            CHECK(tilemap_is_solid(&level.map, (int)(end_x / TILE_SIZE), (int)((end_y + 3.0f) / TILE_SIZE)));
        }
        level_free(&level);
    }
}

static void test_a_broken_casket_scatters_white_and_blue(void)
{
    Game game;
    hall(&game);
    game.params.theme = LEVEL_THEME_HALLS;
    Fx fx;
    fx_init(&fx, VIEW_W, 1u);
    debris_burst_tile(&game.debris, 10, 10, TILE_PRESENT);
    const int before = fx_particle_count(&fx);
    fx_update(&fx, &game);
    CHECK(fx_particle_count(&fx) > before);
    game_free(&game);
}

/* ---- nothing hangs in the air ---- */

static bool stood_on(const TileMap *map, int col, int row)
{
    const TileType t = tilemap_get(map, col, row);
    return t == TILE_GROUND || t == TILE_ICE || t == TILE_BRICK || t == TILE_SHELF || t == TILE_THIN_ICE || t == TILE_PRESENT;
}

static bool may_hang(TileType t)
{
    return t == TILE_BRICK || t == TILE_SHELF || t == TILE_THIN_ICE;
}

/* Is there a pillar under, or a chain over, the run a..b of `row`? */
static bool has_support(const HallsSupport *s, int n, int a, int b, int row)
{
    for (int i = 0; i < n; i++) {
        if (s[i].x >= a * TILE_SIZE && s[i].x <= (b + 1) * TILE_SIZE && (s[i].chain ? s[i].foot == row * TILE_SIZE : s[i].top == (row + 1) * TILE_SIZE)) {
            return true;
        }
    }
    return false;
}

static void test_no_ledge_of_the_palace_hangs_in_the_air(void)
{
    static HallsSupport s[4096];
    int columns = 0, chains = 0, hung_mirrors = 0, floating = 0, bad = 0;
    for (uint32_t seed = 1; seed <= 200; seed++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_HALLS, (float)(seed % 3u) * 0.5f);
        Level level;
        CHECK(level_generate(&level, &params, seed * 7919u));
        const TileMap *map = &level.map;
        const int n = halls_supports(map, &level.halls.layout, &level.halls.props, 0, map->cols - 1, s, 4096);
        CHECK(n > 0 && n < 4096);
        for (int i = 0; i < n; i++) {
            const int col = s[i].x / TILE_SIZE;
            const bool mirror = s[i].chain && s[i].foot % TILE_SIZE != 0;
            if (s[i].chain) {
                chains++;
                hung_mirrors += mirror;
                bad += !(s[i].foot > s[i].top && (s[i].top == 0 || tilemap_is_solid(map, col, s[i].top / TILE_SIZE - 1)));
                for (int r = s[i].foot / TILE_SIZE + 1; !mirror && r < map->rows; r++) {
                    bad += stood_on(map, col, r);                       /* a chain only over a drop */
                }
            } else {
                columns++;
                bad += !(s[i].foot > s[i].top && stood_on(map, col, s[i].foot / TILE_SIZE));
                for (int r = s[i].top / TILE_SIZE; r < s[i].foot / TILE_SIZE; r++) {
                    bad += stood_on(map, col, r) && tilemap_get(map, col, r) != TILE_PRESENT;        /* never through a floor */
                }
            }
        }
        for (int row = 1; row < map->rows - 1; row++) {
            for (int a = 0; a < map->cols; a++) {
                if (!may_hang(tilemap_get(map, a, row))) {
                    continue;
                }
                int b = a;
                bool rests = false;
                for (; may_hang(tilemap_get(map, b, row)) || tilemap_get(map, b, row) == TILE_PRESENT; b++) {
                    int up = row - 1;
                    while (up >= 0 && tilemap_is_solid(map, b, up)) {
                        up--;
                    }
                    rests = rests || stood_on(map, b, row + 1) || up < 0;
                }
                b--;
                const HallsPart *glass = NULL;
                for (int i = 0; i < level.halls.layout.part_count; i++) {
                    const HallsPart *part = &level.halls.layout.parts[i];
                    glass = part->kind == HPART_CONSERVATORY && row == HALLS_LOFT_ROOF_ROW && a >= part->col && b < part->col + HALLS_GLASS_TO_COL ? part : glass;
                }
                if (!rests && glass == NULL) {
                    floating++;
                    bad += !has_support(s, n, a, b, row);
                }
                a = b;
            }
        }
        for (int i = 0; i < MAX_HALLS_PROPS; i++) {
            const HallsProp *p = &level.halls.props.items[i];
            if (p->active && p->kind == QPROP_MIRROR_LEDGE && !stood_on(map, (int)p->x / TILE_SIZE, (int)p->y / TILE_SIZE)) {
                bool left = false, right = false;
                for (int k = 0; k < n; k++) {
                    left = left || (s[k].chain && s[k].x == (int)p->x - HALLS_MIRROR_CHAIN_PX);
                    right = right || (s[k].chain && s[k].x == (int)p->x + HALLS_MIRROR_CHAIN_PX);
                }
                bad += !(left && right);
            }
        }
        level_free(&level);
    }
    CHECK(bad == 0);
    CHECK(floating > 1000 && columns > 1000 && chains > 200 && hung_mirrors > 0);
}

/* A two-block ledge stands on one pillar in its middle (on the side with a floor when the floors differ), a present in a run is never stood under, and nothing is worked out of nothing. */
static void test_how_a_ledge_is_held(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 40, 14));
    for (int col = 0; col < 40; col++) {
        if (col < 20 || col > 23) {
            tilemap_set(&map, col, 12, TILE_GROUND);
        }
    }
    static HallsLayout layout;
    static HallsPropField props;
    HallsSupport s[16];
    tilemap_set(&map, 5, 8, TILE_SHELF);
    tilemap_set(&map, 6, 8, TILE_SHELF);
    CHECK(halls_supports(&map, &layout, &props, 0, 39, s, 16) == 1);
    CHECK(s[0].x == 6 * TILE_SIZE && s[0].top == 9 * TILE_SIZE && s[0].foot == 12 * TILE_SIZE && !s[0].chain);
    CHECK(halls_supports(&map, &layout, &props, 6, 6, s, 16) == 1);                     /* seen from its middle: the same */
    tilemap_set(&map, 6, 10, TILE_BRICK);                                              /* one side stands higher */
    tilemap_set(&map, 6, 11, TILE_BRICK);
    CHECK(halls_supports(&map, &layout, &props, 0, 9, s, 16) == 1);
    CHECK(s[0].foot == 10 * TILE_SIZE || s[0].foot == 12 * TILE_SIZE);
    tilemap_set(&map, 10, 7, TILE_PRESENT);
    tilemap_set(&map, 11, 7, TILE_BRICK);
    tilemap_set(&map, 12, 7, TILE_PRESENT);
    const int with = halls_supports(&map, &layout, &props, 10, 12, s, 16);
    CHECK(with > 0);
    for (int i = 0; i < with; i++) {
        CHECK(s[i].x == 11 * TILE_SIZE + TILE_SIZE / 2);
    }
    tilemap_set(&map, 14, 7, TILE_PRESENT);                                            /* a present on its own floats, as presents do */
    CHECK(halls_supports(&map, &layout, &props, 14, 14, s, 16) == 0);
    tilemap_set(&map, 17, 9, TILE_PRESENT);                                            /* a ledge on a stack of presents that stands on the floor rests on it */
    tilemap_set(&map, 17, 10, TILE_PRESENT);
    tilemap_set(&map, 17, 11, TILE_PRESENT);
    tilemap_set(&map, 17, 8, TILE_BRICK);
    CHECK(halls_supports(&map, &layout, &props, 17, 17, s, 16) == 0);
    tilemap_set(&map, 21, 8, TILE_THIN_ICE);                                           /* over the drop: a chain */
    CHECK(halls_supports(&map, &layout, &props, 21, 21, s, 16) == 1);
    CHECK(s[0].chain && s[0].top == 0 && s[0].foot == 8 * TILE_SIZE);
    CHECK(halls_supports(&map, &layout, &props, 0, 39, s, 1) == 1);                     /* no more than asked for */
    CHECK(halls_supports(&map, &layout, &props, -5, 99, NULL, 16) == 0);
    CHECK(halls_supports(NULL, &layout, &props, 0, 39, s, 16) == 0);
    tilemap_free(&map);
}

/* ---- what is heard and seen ---- */

static void test_every_event_of_the_stage_is_heard_and_seen(void)
{
    Game game;
    hall(&game);
    run(&game, 2);
    const float x = game.player.body.pos.x;
    for (int what = 0; what < HEV_COUNT; what++) {
        game.halls.event_count = 0;
        halls_event(&game.halls, (HallsEventKind)what, (Vec2){ x, FLOOR_Y });
        Sfx sfx;
        sfx_init(&sfx, 1u);
        sfx_update(&sfx, &game);
        sfx.count = 0;
        sfx_update(&sfx, &game);
        CHECK(sfx.count >= 1);
    }
    game.halls.event_count = 0;
    CHECK(courtiers_add(&game.halls.courtiers, (Vec2){ x + 40.0f, FLOOR_Y }, FACING_LEFT, 1u));
    CHECK(prism_sprites_add(&game.halls.prisms, (Vec2){ x + 40.0f, 100.0f }, FACING_LEFT));
    CHECK(glass_sentinels_add(&game.halls.sentinels, (Vec2){ x + 80.0f, FLOOR_Y }, FACING_LEFT));
    Sfx sfx;
    sfx_init(&sfx, 1u);
    sfx_update(&sfx, &game);
    Fx fx;
    fx_init(&fx, VIEW_W, 1u);
    fx_update(&fx, &game);
    const int quiet = fx_particle_count(&fx);
    game.halls.courtiers.items[0].events = 0x1f;
    game.halls.prisms.items[0].events = 0x0f;
    game.halls.sentinels.items[0].events = 0x1f;
    sfx.count = 0;
    sfx_update(&sfx, &game);
    CHECK(sfx.count >= 14);
    halls_event(&game.halls, HEV_MIRROR_BREAK, (Vec2){ x, FLOOR_Y });
    game.halls.finale = true;
    fx_update(&fx, &game);
    CHECK(fx_particle_count(&fx) > quiet + 30);
    for (int frozen = 0; frozen < 2; frozen++) {
        game.halls.courtiers.items[0].events = frozen ? COURTIER_EVENT_THAWED : COURTIER_EVENT_FROZEN;
        game.halls.prisms.items[0].events = frozen ? PRISM_EVENT_THAWED : PRISM_EVENT_FROZEN;
        game.halls.sentinels.items[0].events = frozen ? SENTINEL_EVENT_THAWED : SENTINEL_EVENT_FROZEN;
        sfx.count = 0;
        sfx_update(&sfx, &game);
        CHECK(sfx.count >= 3);
    }
    game_free(&game);
}

static void test_the_waltz_turns_dark_in_the_atrium(void)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_HALLS, 0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 12007u, &params));
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_HALLS);
    game.player.body.pos.x = (float)((game.halls.atrium_col + 1) * TILE_SIZE);
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_THRONE);
    game_free(&game);
}

void test_halls(void)
{
    test_a_courtier_glides_bows_and_turns_at_a_ledge();
    test_a_courtier_raises_its_arm_then_pirouettes_at_him();
    test_a_blow_flings_a_courtier_ice_holds_one_and_the_finale_bows_them();
    test_a_prism_sprite_orbits_chimes_and_fires_a_beam_that_stops_at_the_floor();
    test_a_blow_flings_a_prism_sprite_and_ice_stills_it();
    test_a_sentinel_marches_plants_and_stamps_a_ripple_across_the_floor();
    test_a_sentinel_takes_three_blows_and_ice_stills_it();
    test_the_mirrors_beam_reaches_glances_and_the_charged_one_goes_farther();
    test_fire_casts_the_beam_a_held_fire_the_wide_one_and_up_aims_it();
    test_the_polished_floor_lets_him_slide_farther_than_any_ice();
    test_the_mirror_is_carried_on_and_kept();
    test_a_lit_socket_lays_its_bridge_of_light();
    test_a_sliding_panel_slams_back_and_a_lever_or_a_socket_holds_it();
    test_a_socket_may_hold_a_panel_aside();
    test_the_pulsing_beams_flash_and_shove_and_the_steady_ones_only_shine();
    test_spikes_and_icicles_prick_coins_are_taken_and_sculptures_break();
    test_a_thrown_cane_strikes_the_court_and_the_sculptures();
    test_the_court_shoves_him_when_they_touch();
    test_a_beam_in_open_air_runs_its_length_opens_presents_and_turns_at_a_corner();
    test_the_mirror_is_heard_from_its_pickup_to_its_strike();
    test_a_short_palace_leaves_parts_out();
    test_no_ledge_of_the_palace_hangs_in_the_air();
    test_how_a_ledge_is_held();
    test_every_beam_hangs_from_a_lamp_and_falls_on_a_floor();
    test_a_broken_casket_scatters_white_and_blue();
    test_claire_walks_the_same_polished_floor();
    test_the_stage_is_built_in_the_briefs_order_with_every_construct();
    test_the_chandeliers_carry_and_sweep();
    test_freeing_every_fairy_opens_the_hidden_room();
    test_the_doors_end_it_with_bows_and_broken_mirrors();
    test_a_chandelier_carries_him_over_its_chasm();
    test_the_floating_crystals_can_be_crossed();
    test_the_hidden_socket_opens_the_way_up_to_the_conservatory();
    test_the_alcoves_bridge_and_the_lift_reach_their_coins();
    test_every_event_of_the_stage_is_heard_and_seen();
    test_the_waltz_turns_dark_in_the_atrium();
}

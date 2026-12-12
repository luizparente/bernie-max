/*
 * test_constructs.c - The village's gumdrop springs (world/spring.h, game_springs) and rock-candy spikes (world/spikes.h, game_spikes): where they stand, the green and the
 * red throw, that a spring is only a spring from above, the squash, the spike's shove and that a jump clears it, and what is seen and heard.
 */
#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "presentation/fx.h"
#include "sound/sfx.h"
#include "world/game.h"
#include "world/game_spikes.h"
#include "world/game_springs.h"
#include "world/level_builder.h"
#include "world/levelgen.h"
#include "world/spikes.h"
#include "world/spring.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480

static void step(Game *game, Input *input, uint32_t buttons)
{
    input_update(input, buttons);
    game_update(game, input);
}

static void test_springs_and_spikes_stand_on_open_flat_street_apart_and_never_together(void)
{
    int tall = 0, low = 0, wide = 0;
    for (int d = 0; d < 3; d++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_VILLAGE, (float)d * 0.5f);
        for (uint32_t seed = 1; seed <= 20; seed++) {
            Level level;
            CHECK(level_generate(&level, &params, seed * 23u));
            CHECK(springs_count(&level.springs) >= 2 && spikes_count(&level.spikes) >= 2);
            for (int i = 0; i < MAX_SPRINGS; i++) {
                const Spring *s = &level.springs.items[i];
                if (!s->active) {
                    continue;
                }
                tall += s->tall;
                low += !s->tall;
                const int col = (int)(s->feet.x / (float)TILE_SIZE), row = (int)(s->feet.y / (float)TILE_SIZE);
                CHECK(tilemap_get(&level.map, col, row) == TILE_GROUND);
                for (int up = 1; up <= SPRING_AIR_ROWS; up++) {            /* open air over it, but for the one waffle ledge of its sky platform (he passes up through it) */
                    const TileType above = tilemap_get(&level.map, col, row - up);
                    CHECK(above == TILE_EMPTY || (above == TILE_SHELF && up == SKY_PLATFORM_ROWS_UP && s->tall));
                }
                for (int j = 0; j < MAX_SPRINGS; j++) {
                    CHECK(j == i || !level.springs.items[j].active || fabsf(level.springs.items[j].feet.x - s->feet.x) >= (float)(SKY_PLATFORM_APART_COLS * TILE_SIZE));
                }
                for (int j = 0; j < MAX_SPIKES; j++) {
                    const Spike *k = &level.spikes.items[j];
                    CHECK(!k->active || fabsf(k->feet.x + (float)(k->tiles * TILE_SIZE) / 2.0f - s->feet.x) >= 5.0f * (float)TILE_SIZE);
                }
            }
            for (int i = 0; i < MAX_SPIKES; i++) {
                const Spike *k = &level.spikes.items[i];
                if (!k->active) {
                    continue;
                }
                wide += k->tiles == 2;
                const int col = (int)(k->feet.x / (float)TILE_SIZE), row = (int)(k->feet.y / (float)TILE_SIZE);
                CHECK(k->tiles >= 1 && k->tiles <= SPIKE_WIDTH_TILES_MAX && k->variant >= 0 && k->variant < 3);
                for (int c = 0; c < k->tiles; c++) {
                    CHECK(tilemap_get(&level.map, col + c, row) == TILE_GROUND);
                    for (int up = 1; up <= SPIKE_AIR_ROWS; up++) {
                        CHECK(tilemap_get(&level.map, col + c, row - up) == TILE_EMPTY);
                    }
                }
            }
            level_free(&level);
        }
    }
    CHECK(tall > 20 && low > 20 && wide > 10);                           /* both colours and both widths turn up */
    Level forest;
    const LevelParams plain = level_params_for_theme(LEVEL_THEME_FOREST, 0.5f);
    CHECK(level_generate(&forest, &plain, 3u) && springs_count(&forest.springs) == 0 && spikes_count(&forest.spikes) == 0);
    level_free(&forest);
}

static void test_placement_needs_air_and_stops_at_a_full_field(void)
{
    TileMap map = { 0 };
    CHECK(tilemap_init(&map, 200, 14));
    SpringField springs;
    SpikeField spikes;
    CHECK(springs_place(&springs, &map, 1u, 5, 190) == 0 && spikes_place(&spikes, &map, 1u, 5, 190, NULL) == 0);    /* no ground */
    for (int col = 0; col < map.cols; col++) {
        tilemap_set(&map, col, 12, TILE_GROUND);
    }
    CHECK(springs_place(&springs, &map, 1u, 5, 190) >= 4 && spikes_place(&spikes, &map, 1u, 5, 190, NULL) >= 5);
    CHECK(spikes_place(&spikes, &map, 1u, 5, 190, &springs) >= 4);
    for (int col = 0; col < map.cols; col++) {
        tilemap_set(&map, col, 10, TILE_BRICK);                          /* a roof right over: no air */
    }
    CHECK(springs_place(&springs, &map, 1u, 5, 190) == 0 && spikes_place(&spikes, &map, 1u, 5, 190, NULL) == 0);
    for (int col = 0; col < map.cols; col++) {
        tilemap_set(&map, col, 10, TILE_EMPTY);
    }
    tilemap_set(&map, 50, 11, TILE_GROUND);                              /* a bump: not flat */
    CHECK(springs_place(&springs, &map, 1u, 5, 190) >= 4);
    springs_clear(&springs);
    for (int i = 0; i < MAX_SPRINGS; i++) {
        CHECK(springs_add(&springs, (Vec2){ 100.0f + (float)i, 100.0f }, i % 2));
    }
    CHECK(!springs_add(&springs, (Vec2){ 5.0f, 5.0f }, false) && springs_count(&springs) == MAX_SPRINGS);
    spikes_clear(&spikes);
    for (int i = 0; i < MAX_SPIKES; i++) {
        CHECK(spikes_add(&spikes, (Vec2){ 100.0f + (float)i, 100.0f }, 1, i));
    }
    CHECK(!spikes_add(&spikes, (Vec2){ 5.0f, 5.0f }, 1, 0) && spikes_count(&spikes) == MAX_SPIKES);
    /* A column with no ground at all, among the rest, stops no one. */
    tilemap_free(&map);
}

static void test_a_spring_throws_only_a_falling_body_landing_on_its_cap(void)
{
    SpringField field;
    springs_clear(&field);
    CHECK(springs_add(&field, (Vec2){ 100.0f, 192.0f }, false) && springs_add(&field, (Vec2){ 200.0f, 192.0f }, true));
    const Rect cap = spring_cap(&field.items[0]);
    CHECK(cap.w == SPRING_WIDTH && cap.y == 192.0f - SPRING_HEIGHT && spring_squash(&field.items[0]) == 0.0f);
    const Rect on_low = { 95.0f, 176.0f, 12.0f, 12.0f };
    CHECK(springs_bounce(&field, on_low, 0.0f) == 0.0f && springs_bounce(&field, on_low, -50.0f) == 0.0f);      /* not falling */
    CHECK(springs_bounce(&field, (Rect){ 0.0f, 0.0f, 12.0f, 12.0f }, 200.0f) == 0.0f);                          /* nowhere near */
    const float low = springs_bounce(&field, on_low, 200.0f);
    CHECK_NEAR(low, PLAYER_JUMP_SPEED * (float)SPRING_LOW_BOOST_PERCENT / 100.0f, 0.01f);
    CHECK(spring_squash(&field.items[0]) == 1.0f && (field.items[0].events & SPRING_EVENT_BOUNCE));
    const float high = springs_bounce(&field, (Rect){ 195.0f, 176.0f, 12.0f, 12.0f }, 200.0f);
    CHECK(high > low && high > 1.2f * low);
    /* The heights they reach: about 6.5 and about 11 tiles. */
    CHECK(low * low / (2.0f * GRAVITY) / (float)TILE_SIZE > 6.0f && high * high / (2.0f * GRAVITY) / (float)TILE_SIZE > 9.0f);
    float last = 1.1f;
    for (int i = 0; i < 30; i++) {
        springs_update(&field);
        CHECK(spring_squash(&field.items[0]) <= last);
        last = spring_squash(&field.items[0]);
    }
    CHECK(last == 0.0f && field.items[0].events == 0);                   /* sprung back */
}

static Game *village(Game *game)
{
    StageList list = stage_list();
    CHECK(game_init_stage(game, VIEW_W, stage_at(&list, stage_find(&list, "gingerbread-village")), 11u));
    grunts_clear(&game->grunts);
    snipers_clear(&game->snipers);
    crushers_clear(&game->crushers);
    villagers_clear(&game->villagers);
    springs_clear(&game->springs);
    spikes_clear(&game->spikes);
    for (int col = 0; col < game->map.cols; col++) {                    /* no pit to bubble: a quiet scene */
        for (int row = game->map.rows - 2; row < game->map.rows; row++) {
            tilemap_set(&game->map, col, row, TILE_GROUND);
        }
        for (int row = 0; row < game->map.rows - 2; row++) {
            tilemap_set(&game->map, col, row, TILE_EMPTY);
        }
    }
    return game;
}

static float apex_after_dropping_onto(Game *game, bool tall)
{
    game->player.body.pos = (Vec2){ 400.0f, 100.0f };
    game->player.body.vel = (Vec2){ 0.0f, 0.0f };
    game->player.on_ground = false;
    springs_clear(&game->springs);
    CHECK(springs_add(&game->springs, (Vec2){ 406.0f, 12.0f * (float)TILE_SIZE }, tall));
    Input in = { 0, 0, 0 };
    float top = 1000.0f;
    bool thrown = false;
    for (int t = 0; t < 200; t++) {
        step(game, &in, 0);
        thrown = thrown || (game->springs.items[0].events & SPRING_EVENT_BOUNCE);
        top = fminf(top, game->player.body.pos.y);
    }
    CHECK(thrown);
    return 12.0f * (float)TILE_SIZE - (top + game->player.body.size.y);
}

static void test_he_falls_onto_a_spring_and_is_flung_higher_by_the_red_one(void)
{
    Game game;
    village(&game);
    const float green = apex_after_dropping_onto(&game, false);
    const float red = apex_after_dropping_onto(&game, true);
    CHECK(green > 5.0f * (float)TILE_SIZE && green < 8.0f * (float)TILE_SIZE);
    CHECK(red > (float)(SKY_PLATFORM_ROWS_UP + 1) * (float)TILE_SIZE && red > green * 1.3f);
    /* In a somersault too: it ends, and he is let to somersault again. */
    game.player.body.pos = (Vec2){ 400.0f, 120.0f };
    game.player.body.vel = (Vec2){ 0.0f, 100.0f };
    game.player.somersaulting = true;
    game.player.somersault_used = true;
    game.player.on_ground = false;
    springs_clear(&game.springs);
    CHECK(springs_add(&game.springs, (Vec2){ 406.0f, 12.0f * (float)TILE_SIZE }, false));
    Input in = { 0, 0, 0 };
    for (int t = 0; t < 60 && !(game.springs.items[0].events & SPRING_EVENT_BOUNCE); t++) {
        step(&game, &in, 0);
    }
    CHECK((game.springs.items[0].events & SPRING_EVENT_BOUNCE) && !game.player.somersault_used && game.player.body.vel.y < -200.0f);
    /* Walking through one on the street does nothing. */
    game.player.body.pos = (Vec2){ 300.0f, 12.0f * (float)TILE_SIZE - game.player.body.size.y };
    game.player.body.vel = (Vec2){ 0.0f, 0.0f };
    game.player.on_ground = true;
    Input in2 = { 0, 0, 0 };
    float highest = 1000.0f;
    for (int t = 0; t < 120; t++) {
        step(&game, &in2, BUTTON_RIGHT);
        highest = fminf(highest, game.player.body.pos.y);
    }
    CHECK(game.player.body.pos.x > 420.0f && highest > 12.0f * (float)TILE_SIZE - game.player.body.size.y - 2.0f);
    game_free(&game);
}

static void test_a_spike_shoves_him_back_and_a_jump_clears_it(void)
{
    Game game;
    village(&game);
    const float ground = 12.0f * (float)TILE_SIZE;
    CHECK(spikes_add(&game.spikes, (Vec2){ 400.0f, ground }, 2, 0));
    const Rect cluster = spike_rect(&game.spikes.items[0]);
    CHECK(cluster.w == 28.0f && cluster.h == SPIKE_HEIGHT && spikes_touching(&game.spikes, (Rect){ 0.0f, 0.0f, 10.0f, 10.0f }) == -1);
    CHECK(game.spikes.items[0].events == 0);
    game.player.body.pos = (Vec2){ 340.0f, ground - game.player.body.size.y };
    game.player.on_ground = true;
    game.player.invulnerable_timer = 0.0f;
    Input in = { 0, 0, 0 };
    bool shoved = false;
    for (int t = 0; t < 120 && !shoved; t++) {
        step(&game, &in, BUTTON_RIGHT);
        shoved = game.player.stagger_timer > 0.0f;
    }
    CHECK(shoved && game.player.body.vel.x < 0.0f);                       /* thrown back, the way he came */
    /* From the other side, thrown the other way. */
    game.player.body.pos = (Vec2){ 440.0f, ground - game.player.body.size.y };
    game.player.stagger_timer = 0.0f;
    game.player.invulnerable_timer = 0.0f;
    shoved = false;
    for (int t = 0; t < 120 && !shoved; t++) {
        step(&game, &in, BUTTON_LEFT);
        shoved = game.player.stagger_timer > 0.0f;
    }
    CHECK(shoved && game.player.body.vel.x > 0.0f);
    /* A running jump clears the widest cluster. */
    game.player.body.pos = (Vec2){ 340.0f, ground - game.player.body.size.y };
    game.player.body.vel = (Vec2){ 0.0f, 0.0f };
    game.player.stagger_timer = 0.0f;
    game.player.invulnerable_timer = 0.0f;
    game.player.on_ground = true;
    bool cleared = false;
    for (int t = 0; t < 200 && !cleared; t++) {
        const Rect body = body_rect(&game.player.body);
        step(&game, &in, BUTTON_RIGHT | (body.x > 372.0f && body.x < 440.0f ? BUTTON_JUMP : 0u));
        cleared = game.player.body.pos.x > 450.0f;
    }
    CHECK(cleared && game.player.stagger_timer == 0.0f);
    game_free(&game);
}

static int live(const Fx *fx)
{
    int count = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        count += fx->particles[i].active;
    }
    return count;
}

static int heard(const Sfx *sfx, SoundId sound)
{
    int count = 0;
    for (int i = 0; i < sfx->count; i++) {
        count += sfx->events[i].sound == sound;
    }
    return count;
}

static void test_a_throw_and_a_prick_have_a_look_and_their_own_sound(void)
{
    Game game;
    Fx fx;
    Sfx sfx;
    village(&game);
    fx_init(&fx, VIEW_W, 3);
    sfx_init(&sfx, 1);
    CHECK(springs_add(&game.springs, (Vec2){ game.camera.x + 100.0f, 192.0f }, false) && spikes_add(&game.spikes, (Vec2){ game.camera.x + 160.0f, 192.0f }, 2, 1));
    memset(fx.particles, 0, sizeof fx.particles);
    fx_update(&fx, &game);
    sfx_update(&sfx, &game);
    CHECK(live(&fx) == 0 && sfx.count == 0);
    game.springs.items[0].events = SPRING_EVENT_BOUNCE;
    fx_update(&fx, &game);
    sfx_update(&sfx, &game);
    CHECK(live(&fx) > 0 && heard(&sfx, SOUND_SPRING_BOING) == 1 && heard(&sfx, SOUND_SPIKE_CLINK) == 0);
    game.springs.items[0].tall = true;
    game.springs.items[0].events = SPRING_EVENT_BOUNCE;
    const int before = live(&fx);
    fx_update(&fx, &game);
    CHECK(live(&fx) > before);
    game.springs.items[0].events = 0;
    game.spikes.items[0].events = SPIKE_EVENT_HIT;
    memset(fx.particles, 0, sizeof fx.particles);
    fx_update(&fx, &game);
    sfx_update(&sfx, &game);
    CHECK(live(&fx) > 0 && heard(&sfx, SOUND_SPIKE_CLINK) == 1);
    game_free(&game);
}

void test_constructs(void)
{
    test_springs_and_spikes_stand_on_open_flat_street_apart_and_never_together();
    test_placement_needs_air_and_stops_at_a_full_field();
    test_a_spring_throws_only_a_falling_body_landing_on_its_cap();
    test_he_falls_onto_a_spring_and_is_flung_higher_by_the_red_one();
    test_a_spike_shoves_him_back_and_a_jump_clears_it();
    test_a_throw_and_a_prick_have_a_look_and_their_own_sound();
}

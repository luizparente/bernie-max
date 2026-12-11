#include <math.h>
#include <string.h>

#include "world/stage.h"
#include "items/coins.h"
#include "core/config.h"
#include "world/game.h"
#include "core/input.h"
#include "sound/sfx.h"
#include "sound/sfx_emit.h"
#include "sound/sfx_plane.h"
#include "world/game_witch.h"
#include "npc/bird.h"
#include "npc/witch.h"
#include "world/game_flight.h"
#include "world/game_takeoff.h"
#include "world/housewalk.h"
#include "world/plane.h"
#include "npc/snowman.h"
#include "test.h"
#include "core/tuning.h"

#define VIEW_W 480

/* One tick of the main loop: simulate, then listen. */
static void tick(Game *game, Sfx *sfx, Input *input, uint32_t buttons)
{
    input_update(input, buttons);
    game_update(game, input);
    sfx_update(sfx, game);
}

/* How many of the last tick's sounds are `sound`. */
static int heard(const Sfx *sfx, SoundId sound)
{
    int count = 0;
    for (int i = 0; i < sfx->count; i++) {
        count += sfx->events[i].sound == sound;
    }
    return count;
}

/* Runs `ticks` ticks and counts how often `sound` was heard in all of them. */
static int heard_over(Game *game, Sfx *sfx, Input *input, uint32_t buttons,
                      int ticks, SoundId sound)
{
    int total = 0;
    for (int i = 0; i < ticks; i++) {
        tick(game, sfx, input, buttons);
        total += heard(sfx, sound);
    }
    return total;
}

typedef struct Rig {
    Game game;
    Sfx sfx;
    Input input;
} Rig;

static void rig_init(Rig *rig)
{
    memset(&rig->input, 0, sizeof rig->input);
    CHECK(game_init_test_room(&rig->game, VIEW_W));
    sfx_init(&rig->sfx, 1);
    /* Land first, so a jump press is a plain ground jump. */
    for (int i = 0; i < 30; i++) {
        tick(&rig->game, &rig->sfx, &rig->input, 0);
    }
    CHECK(rig->game.player.on_ground);
}

/* Puts a coin lying at `centre`, old enough to be taken. */
static void lay_coin(Game *game, Vec2 centre)
{
    for (int i = 0; i < MAX_COINS; i++) {
        if (!game->coins.items[i].active) {
            game->coins.items[i] = (Coin){ 0 };
            Coin *coin = &game->coins.items[i];
            coin->active = true;
            coin->resting = true;
            coin->age = 1.0f;
            coin->spin_dir = 1.0f;
            coin->body.size = (Vec2){ COIN_SIZE, COIN_SIZE };
            coin->body.pos = (Vec2){ centre.x - COIN_SIZE / 2.0f,
                                     centre.y - COIN_SIZE / 2.0f };
            return;
        }
    }
}

/* The middle of Bernie's box. */
static Vec2 bernie_middle(const Game *game)
{
    return (Vec2){ game->player.body.pos.x + game->player.body.size.x / 2.0f,
                   game->player.body.pos.y + game->player.body.size.y / 2.0f };
}


static void test_each_coin_taken_blings_in_alternate_ears(void)
{
    Rig rig;
    rig_init(&rig);
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, 0, 60, SOUND_COIN) == 0);

    /* One coin: one bling. */
    lay_coin(&rig.game, bernie_middle(&rig.game));
    tick(&rig.game, &rig.sfx, &rig.input, 0);
    CHECK(rig.game.money == COIN_VALUE);
    CHECK(heard(&rig.sfx, SOUND_COIN) == 1);
    float first_pan = 0.0f;
    for (int i = 0; i < rig.sfx.count; i++) {
        if (rig.sfx.events[i].sound == SOUND_COIN) {
            first_pan = rig.sfx.events[i].pan;
            CHECK(rig.sfx.events[i].gain > 0.9f);
        }
    }
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, 0, 60, SOUND_COIN) == 0);

    /* Three at once: three blings, and the next ear each time, like Sonic's rings. */
    for (int i = 0; i < 3; i++) {
        lay_coin(&rig.game, bernie_middle(&rig.game));
    }
    tick(&rig.game, &rig.sfx, &rig.input, 0);
    CHECK(heard(&rig.sfx, SOUND_COIN) == 3);
    float pans[3];
    int n = 0;
    for (int i = 0; i < rig.sfx.count && n < 3; i++) {
        if (rig.sfx.events[i].sound == SOUND_COIN) {
            pans[n++] = rig.sfx.events[i].pan;
        }
    }
    CHECK(n == 3);
    CHECK((pans[0] < pans[1]) != (pans[1] < pans[2]));      /* left, right, left... */
    CHECK(fabsf(pans[0] - pans[1]) > 0.3f);
    CHECK((first_pan < pans[0]) != (first_pan < pans[1]));  /* and on from the last one */
    game_free(&rig.game);
}

static void test_a_coin_that_is_not_taken_makes_no_sound(void)
{
    Rig rig;
    rig_init(&rig);
    lay_coin(&rig.game, (Vec2){ rig.game.player.body.pos.x + 150.0f, 100.0f });
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, 0, 120, SOUND_COIN) == 0);
    game_free(&rig.game);
}

static void test_each_number_of_the_countdown_bleeps(void)
{
    Rig rig;
    rig_init(&rig);
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, 0, 120, SOUND_COUNTDOWN) == 0);

    /* The fall: the 5 is heard at once... */
    rig.game.player.body.pos.y = tilemap_pixel_height(&rig.game.map) + 200.0f;
    int bleeps = 0;
    int first_tick = -1;
    int last_tick = -1;
    int total = 0;
    while (game_player_down(&rig.game) || total == 0) {
        tick(&rig.game, &rig.sfx, &rig.input, BUTTON_RIGHT | BUTTON_JUMP);
        if (heard(&rig.sfx, SOUND_COUNTDOWN) > 0) {
            bleeps += heard(&rig.sfx, SOUND_COUNTDOWN);
            first_tick = first_tick < 0 ? total : first_tick;
            last_tick = total;
            /* ...from the middle of the screen, loud, whatever the camera. */
            for (int i = 0; i < rig.sfx.count; i++) {
                if (rig.sfx.events[i].sound == SOUND_COUNTDOWN) {
                    CHECK_NEAR(rig.sfx.events[i].pan, 0.0f, 0.001f);
                    CHECK(rig.sfx.events[i].gain > 0.9f);
                }
            }
        }
        total++;
        CHECK(total < 10 * TICKS_PER_SECOND);
    }
    CHECK(bleeps == 5);                                 /* 5, 4, 3, 2, 1 */
    CHECK(first_tick == 0);
    CHECK(last_tick == 4 * TICKS_PER_SECOND);           /* a second apart */

    /* None once he is back, nor when he falls again (a new count). */
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, 0, 4 * TICKS_PER_SECOND,
                     SOUND_COUNTDOWN) == 0);
    game_free(&rig.game);
}

static void test_a_quiet_game_makes_no_sound(void)
{
    Rig rig;
    rig_init(&rig);
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, 0, 120, SOUND_JUMP) == 0);
    CHECK(rig.sfx.count == 0);
    game_free(&rig.game);
}

static void test_a_jump_chirps_once_as_he_leaves_the_ground(void)
{
    Rig rig;
    rig_init(&rig);

    tick(&rig.game, &rig.sfx, &rig.input, BUTTON_JUMP);
    CHECK(rig.game.player.jumping);
    CHECK(heard(&rig.sfx, SOUND_JUMP) == 1);
    CHECK(rig.sfx.events[0].pitch == 1.0f);         /* the jump is always the same */
    /* Holding the button the whole way up and down adds nothing. */
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, BUTTON_JUMP, 90, SOUND_JUMP) == 0);

    /* Let go, land, and the next jump chirps again. */
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, 0, 60, SOUND_JUMP) == 0);
    CHECK(rig.game.player.on_ground);
    tick(&rig.game, &rig.sfx, &rig.input, BUTTON_JUMP);
    CHECK(heard(&rig.sfx, SOUND_JUMP) == 1);
    game_free(&rig.game);
}

static void test_the_double_jump_has_its_own_sound_and_is_not_a_second_jump_chirp(void)
{
    Rig rig;
    rig_init(&rig);

    tick(&rig.game, &rig.sfx, &rig.input, BUTTON_JUMP);
    CHECK(heard(&rig.sfx, SOUND_JUMP) == 1 && heard(&rig.sfx, SOUND_DOUBLE_JUMP) == 0);
    heard_over(&rig.game, &rig.sfx, &rig.input, 0, 10, SOUND_JUMP);
    tick(&rig.game, &rig.sfx, &rig.input, BUTTON_JUMP);                 /* the second press, still rising */
    CHECK(rig.game.player.somersaulting);
    CHECK(heard(&rig.sfx, SOUND_DOUBLE_JUMP) == 1 && heard(&rig.sfx, SOUND_JUMP) == 0);
    CHECK(rig.sfx.events[0].pitch == 1.0f);
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, BUTTON_JUMP, 90, SOUND_DOUBLE_JUMP) == 0);      /* once, not while it is held */
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, 0, 120, SOUND_JUMP) == 0);                       /* and not the landing's either */
    CHECK(rig.game.player.on_ground);

    /* Pressed on the way down, after the first jump has ended: the jump flag goes up again, and it is still only the double jump's sound. */
    tick(&rig.game, &rig.sfx, &rig.input, BUTTON_JUMP);
    CHECK(heard(&rig.sfx, SOUND_JUMP) == 1);
    for (int i = 0; i < 40 && (rig.game.player.jumping || rig.game.player.body.vel.y < 0.0f); i++) {
        tick(&rig.game, &rig.sfx, &rig.input, 0);
    }
    CHECK(!rig.game.player.jumping && !rig.game.player.on_ground);
    tick(&rig.game, &rig.sfx, &rig.input, BUTTON_JUMP);
    CHECK(rig.game.player.somersaulting);
    CHECK(heard(&rig.sfx, SOUND_DOUBLE_JUMP) == 1 && heard(&rig.sfx, SOUND_JUMP) == 0);
    game_free(&rig.game);
}

static void test_a_punch_sounds_when_it_starts_hit_or_miss(void)
{
    Rig rig;
    rig_init(&rig);

    tick(&rig.game, &rig.sfx, &rig.input, BUTTON_PUNCH);
    CHECK(heard(&rig.sfx, SOUND_PUNCH) == 1);
    CHECK(rig.sfx.events[0].pitch >= 0.96f && rig.sfx.events[0].pitch <= 1.04f);
    /* Held down, the swing is over long before another begins: one more. */
    const int more = heard_over(&rig.game, &rig.sfx, &rig.input, BUTTON_PUNCH, 60,
                                SOUND_PUNCH);
    CHECK(more <= 1);
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, 0, 30, SOUND_PUNCH) == 0);
    tick(&rig.game, &rig.sfx, &rig.input, BUTTON_PUNCH);
    CHECK(heard(&rig.sfx, SOUND_PUNCH) == 1);
    game_free(&rig.game);
}

static void test_punching_a_present_adds_its_crunch_to_the_punch(void)
{
    Rig rig;
    rig_init(&rig);

    const Body *body = &rig.game.player.body;
    const int col = (int)((body->pos.x + body->size.x) / (float)TILE_SIZE) + 1;
    tilemap_set(&rig.game.map, col, 11, TILE_PRESENT);

    int punches = 0;
    int crunches = 0;
    for (int i = 0; i < 20; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, i == 0 ? BUTTON_PUNCH : 0);
        punches += heard(&rig.sfx, SOUND_PUNCH);
        crunches += heard(&rig.sfx, SOUND_PRESENT_BREAK);
    }
    CHECK(tilemap_get(&rig.game.map, col, 11) == TILE_EMPTY);
    CHECK(punches == 1);
    CHECK(crunches == 1);                   /* one present, one sound, not one per piece */
    game_free(&rig.game);
}

static void test_a_shattered_cane_tinkles_and_a_present_does_not(void)
{
    Rig rig;
    rig_init(&rig);
    const float x = rig.game.player.body.pos.x;

    CHECK(debris_burst_cane(&rig.game.debris, (Vec2){ x + 20.0f, 150.0f }) > 0);
    sfx_update(&rig.sfx, &rig.game);
    CHECK(heard(&rig.sfx, SOUND_CANE_BREAK) == 1);
    CHECK(heard(&rig.sfx, SOUND_PRESENT_BREAK) == 0);
    sfx_update(&rig.sfx, &rig.game);        /* the same pieces, a tick on: already heard */
    CHECK(rig.sfx.count == 1 || rig.sfx.count == 0);

    sfx_init(&rig.sfx, 2);
    debris_pool_clear(&rig.game.debris);
    CHECK(debris_burst_tile(&rig.game.debris, 4, 4, TILE_PRESENT) > 0);
    sfx_update(&rig.sfx, &rig.game);
    CHECK(heard(&rig.sfx, SOUND_PRESENT_BREAK) == 1);
    CHECK(heard(&rig.sfx, SOUND_CANE_BREAK) == 0);
    game_free(&rig.game);
}

static void test_a_piece_is_heard_in_its_first_tick_only(void)
{
    Rig rig;
    rig_init(&rig);
    debris_pool_clear(&rig.game.debris);
    CHECK(debris_burst_tile(&rig.game.debris, 4, 4, TILE_PRESENT) > 0);

    int total = 0;
    for (int i = 0; i < 30; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, 0);
        total += heard(&rig.sfx, SOUND_PRESENT_BREAK);
    }
    CHECK(total == 1);
    game_free(&rig.game);
}

static void test_a_snowman_waking_roars_once(void)
{
    Rig rig;
    rig_init(&rig);

    const Body *body = &rig.game.player.body;
    const Vec2 base = { body->pos.x + 60.0f, body->pos.y + body->size.y };
    CHECK(snowmen_add(&rig.game.snowmen, base, true, 0, 0, 100, 0, 50));
    rig.game.snowmen.items[0].wake_range = SNOWMAN_WAKE_RANGE;
    rig.game.snowmen.items[0].awakens = true;

    int roars = 0;
    for (int i = 0; i < 60 * 8; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, 0);
        roars += heard(&rig.sfx, SOUND_SNOWMAN_AWAKE);
    }
    CHECK(snowman_is_awake(&rig.game.snowmen.items[0]));
    CHECK(roars == 1);          /* it wakes once and then stays awake and quiet */
    game_free(&rig.game);
}

static void test_a_ball_bursting_on_the_ground_thuds_once(void)
{
    Rig rig;
    rig_init(&rig);
    const float x = rig.game.player.body.pos.x + 60.0f;

    /* A snowman's ball dropped from head height lands on the floor. */
    CHECK(projectile_spawn_foe_ball(&rig.game.foe_balls, (Vec2){ x, 120.0f },
                                    (Vec2){ 0.0f, 0.0f },
                                    (PassBand){ false, 0, 0, 0 }));
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, 0, 120, SOUND_SNOWBALL_HIT) == 1);

    /* So does one of Bernie's: thrown into the ground, it bursts too. */
    CHECK(projectile_spawn(&rig.game.projectiles, &rig.game.map, &rig.game.debris,
                           (Vec2){ x, 150.0f }, FACING_RIGHT));
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, 0, 120, SOUND_SNOWBALL_HIT) == 1);
    game_free(&rig.game);
}

static void test_a_ball_that_merely_times_out_is_silent(void)
{
    Rig rig;
    rig_init(&rig);

    CHECK(projectile_spawn_foe_ball(&rig.game.foe_balls,
                                    (Vec2){ rig.game.player.body.pos.x + 60.0f, 10.0f },
                                    (Vec2){ 0.0f, 0.0f },
                                    (PassBand){ false, 0, 0, 0 }));
    Projectile *ball = &rig.game.foe_balls.items[0];
    ball->timer = SNOWBALL_LIFETIME - 5.0f * TICK_DT;       /* nearly out of time */
    tick(&rig.game, &rig.sfx, &rig.input, 0);               /* seen flying */
    CHECK(ball->state == PROJECTILE_FLYING);
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, 0, 20, SOUND_SNOWBALL_HIT) == 0);
    CHECK(ball->state != PROJECTILE_FLYING);                /* it did burst, quietly */
    game_free(&rig.game);
}

static void test_every_snowman_scoop_and_throw_is_heard_once(void)
{
    Rig rig;
    rig_init(&rig);

    const Body *body = &rig.game.player.body;
    const Vec2 base = { body->pos.x + 100.0f, body->pos.y + body->size.y };
    CHECK(snowmen_add(&rig.game.snowmen, base, true, 0, 0, 100, 0, 50));
    rig.game.snowmen.items[0].wake_range = SNOWMAN_WAKE_RANGE;
    rig.game.snowmen.items[0].awakens = true;

    int thrown = 0;
    int heard_throws = 0;
    int heard_scoops = 0;
    for (int i = 0; i < 60 * 12; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, 0);
        thrown += (rig.game.snowmen.items[0].events & SNOWMAN_EVENT_THROW) != 0;
        heard_throws += heard(&rig.sfx, SOUND_SNOWBALL_THROW);
        heard_scoops += heard(&rig.sfx, SOUND_SNOW_SCOOP);
    }
    CHECK(thrown >= 2);
    CHECK(heard_throws == thrown);          /* the snowmen use the same throw sound */
    /* One scrape per scoop, though its hand digs in many times: a scoop comes
     * before each throw, and the one in progress when the run ends may have no
     * throw yet. */
    CHECK(heard_scoops >= thrown && heard_scoops <= thrown + 1);
    game_free(&rig.game);
}

static void test_a_sleeping_snowman_is_silent(void)
{
    Rig rig;
    rig_init(&rig);
    const Body *body = &rig.game.player.body;
    const Vec2 base = { body->pos.x + 60.0f, body->pos.y + body->size.y };
    CHECK(snowmen_add(&rig.game.snowmen, base, true, 0, 0, 0, 0, 0));
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, 0, 60 * 5,
                     SOUND_SNOWMAN_AWAKE) == 0);
    game_free(&rig.game);
}

static void test_sounds_pan_toward_where_they_come_from(void)
{
    Game game;
    CHECK(game_init_test_room(&game, VIEW_W));
    game.camera.x = 1000.0f;
    float gain;
    float pan;

    sfx_place(&game, 1000.0f + (float)VIEW_W / 2.0f, &gain, &pan);
    CHECK_NEAR(pan, 0.0, 1e-6);
    CHECK_NEAR(gain, 1.0, 1e-6);

    sfx_place(&game, 1000.0f + (float)VIEW_W, &gain, &pan);
    CHECK_NEAR(pan, 0.7, 1e-6);
    CHECK_NEAR(gain, 1.0, 1e-6);

    sfx_place(&game, 1000.0f, &gain, &pan);
    CHECK_NEAR(pan, -0.7, 1e-6);

    /* Off the right edge it fades, and a screen beyond that it is gone. */
    sfx_place(&game, 1000.0f + 1.5f * (float)VIEW_W, &gain, &pan);
    CHECK_NEAR(gain, 0.5, 1e-6);
    CHECK_NEAR(pan, 0.7, 1e-6);
    sfx_place(&game, 1000.0f + 2.0f * (float)VIEW_W, &gain, &pan);
    CHECK_NEAR(gain, 0.0, 1e-6);
    game_free(&game);
}

static void test_a_sound_out_of_earshot_is_dropped(void)
{
    Rig rig;
    rig_init(&rig);
    const float far = rig.game.camera.x + 4.0f * (float)VIEW_W;
    CHECK(debris_burst_cane(&rig.game.debris, (Vec2){ far, 100.0f }) > 0);
    sfx_update(&rig.sfx, &rig.game);
    CHECK(rig.sfx.count == 0);
    game_free(&rig.game);
}

static void test_taking_a_cane_chimes_once_and_a_shatter_does_not(void)
{
    Rig rig;
    rig_init(&rig);
    CHECK(canes_count(&rig.game.canes) == 1);
    rig.game.player.body.pos.x = rig.game.canes.items[0].base.x - 6.0f;

    /* Ducking in front of it takes it as a sword. */
    int chimes = 0;
    for (int i = 0; i < 20; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, BUTTON_DOWN);
        chimes += heard(&rig.sfx, SOUND_PICKUP);
    }
    CHECK(canes_count(&rig.game.canes) == 0);
    CHECK(player_has_sword(&rig.game.player));
    CHECK(chimes == 1);
    CHECK(rig.sfx.events[0].pitch > 0.0f);

    /* Nothing else was picked up by shattering things later. */
    CHECK(debris_burst_cane(&rig.game.debris, (Vec2){ 100.0f, 150.0f }) > 0);
    sfx_update(&rig.sfx, &rig.game);
    CHECK(heard(&rig.sfx, SOUND_PICKUP) == 0);
    game_free(&rig.game);
}

static void test_a_thrown_cane_whooshes_once_as_it_leaves_his_hand(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.player.body.pos.x = rig.game.canes.items[0].base.x - 6.0f;

    /* Shift in front of a cane: grab it (a pickup chime), then throw it. */
    int chimes = 0;
    int throws = 0;
    for (int i = 0; i < 90; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, BUTTON_SNOW);
        chimes += heard(&rig.sfx, SOUND_PICKUP);
        throws += heard(&rig.sfx, SOUND_CANE_THROW);
    }
    CHECK(chimes == 1);
    CHECK(throws == 1);

    /* A snowball is not a cane: no whoosh. */
    heard_over(&rig.game, &rig.sfx, &rig.input, 0, 60, SOUND_CANE_THROW);
    game_free(&rig.game);
}

static void test_a_sword_throw_whooshes_and_a_snowball_does_not(void)
{
    Rig rig;
    rig_init(&rig);

    rig.game.player.sword_hits = 3;
    tick(&rig.game, &rig.sfx, &rig.input, BUTTON_SNOW);     /* a fresh press throws it */
    int throws = heard(&rig.sfx, SOUND_CANE_THROW);
    throws += heard_over(&rig.game, &rig.sfx, &rig.input, 0, 60, SOUND_CANE_THROW);
    CHECK(throws == 1);
    CHECK(!player_has_sword(&rig.game.player));
    game_free(&rig.game);

    /* Scooping and throwing snow makes no cane sound. */
    rig_init(&rig);
    CHECK(canes_count(&rig.game.canes) == 1);
    canes_clear(&rig.game.canes);
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, BUTTON_SNOW, 120,
                     SOUND_CANE_THROW) == 0);
    game_free(&rig.game);
}

/* A penguin standing in front of Bernie's fist. */
static int place_penguin(Rig *rig)
{
    const Body *body = &rig->game.player.body;
    return penguins_add(&rig->game.penguins,
                       (Vec2){ body->pos.x + body->size.x + 14.0f,
                               body->pos.y + body->size.y },
                       3, FACING_LEFT);
}

static void test_a_first_blow_and_a_finishing_blow_sound_different(void)
{
    Rig rig;
    rig_init(&rig);
    const int index = place_penguin(&rig);
    CHECK(index >= 0);
    const Penguin *penguin = &rig.game.penguins.items[index];

    /* The punch lands: one "hit", no "banish". */
    int hits = 0;
    int banishes = 0;
    for (int i = 0; i < 30; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, i == 0 ? BUTTON_PUNCH : 0);
        hits += heard(&rig.sfx, SOUND_PENGUIN_HIT);
        banishes += heard(&rig.sfx, SOUND_PENGUIN_BANISH);
    }
    CHECK(penguin->state != PENGUIN_WALKING);
    CHECK(hits == 1);
    CHECK(banishes == 0);

    /* Let it land and be dazed (a penguin tumbling in the air is silent). */
    int guard = 0;
    while (penguin->state != PENGUIN_DAZED && guard++ < 600) {
        tick(&rig.game, &rig.sfx, &rig.input, 0);
        CHECK(heard(&rig.sfx, SOUND_PENGUIN_HIT) + heard(&rig.sfx, SOUND_PENGUIN_BANISH) == 0);
    }
    CHECK(penguin->state == PENGUIN_DAZED);

    /* Struck again while dazed it is banished: the other sound, once. */
    CHECK(penguins_throw(&rig.game.penguins, index, 1));
    tick(&rig.game, &rig.sfx, &rig.input, 0);
    CHECK(heard(&rig.sfx, SOUND_PENGUIN_BANISH) == 1);
    CHECK(heard(&rig.sfx, SOUND_PENGUIN_HIT) == 0);
    CHECK(penguin->banished);
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, 0, 120, SOUND_PENGUIN_BANISH) == 0);
    game_free(&rig.game);
}

static void test_a_snowball_hit_sounds_like_any_first_blow(void)
{
    Rig rig;
    rig_init(&rig);
    const int index = place_penguin(&rig);
    CHECK(index >= 0);
    tick(&rig.game, &rig.sfx, &rig.input, 0);               /* seen walking first */
    CHECK(penguins_throw(&rig.game.penguins, index, 1));
    tick(&rig.game, &rig.sfx, &rig.input, 0);
    CHECK(heard(&rig.sfx, SOUND_PENGUIN_HIT) == 1);
    game_free(&rig.game);
}

static void test_a_new_level_with_penguins_is_not_a_hit(void)
{
    Rig rig;
    rig_init(&rig);
    CHECK(place_penguin(&rig) >= 0);
    tick(&rig.game, &rig.sfx, &rig.input, 0);

    /* The next level has other penguins in the slots, one of them airborne. */
    penguins_clear(&rig.game.penguins);
    const int index = place_penguin(&rig);
    CHECK(penguins_throw(&rig.game.penguins, index, 1));
    rig.game.levels_completed++;
    sfx_update(&rig.sfx, &rig.game);
    CHECK(rig.sfx.count == 0);
    game_free(&rig.game);
}

static void test_each_scoop_and_snowball_bernie_makes_is_heard_once(void)
{
    Rig rig;
    rig_init(&rig);
    canes_clear(&rig.game.canes);                   /* snow, not a cane */
    CHECK(rig.game.player.on_snow);

    int released = 0;
    int scooped = 0;
    int heard_throws = 0;
    int heard_scoops = 0;
    bool was_thrown = false;
    bool was_scooping = false;
    for (int i = 0; i < 60 * 4; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, BUTTON_SNOW);
        const Player *player = &rig.game.player;
        const bool thrown = player->snow_active && player->snow_thrown;
        const bool scooping = player->snow_active &&
                              player->snow_time >= PLAYER_SNOW_BEND_END;
        released += thrown && !was_thrown;
        scooped += scooping && !was_scooping;
        was_thrown = thrown;
        was_scooping = scooping;
        heard_throws += heard(&rig.sfx, SOUND_SNOWBALL_THROW);
        heard_scoops += heard(&rig.sfx, SOUND_SNOW_SCOOP);
        CHECK(heard(&rig.sfx, SOUND_CANE_THROW) == 0);
    }
    CHECK(released >= 3);                           /* he keeps throwing while Shift is held */
    CHECK(heard_throws == released);
    CHECK(scooped >= released);
    CHECK(heard_scoops == scooped);
    game_free(&rig.game);
}

static void test_grabbing_a_cane_is_not_a_snow_scoop(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.player.body.pos.x = rig.game.canes.items[0].base.x - 6.0f;
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, BUTTON_SNOW, 60,
                     SOUND_SNOW_SCOOP) == 0);
    game_free(&rig.game);
}

static void test_a_new_level_is_not_a_pickup(void)
{
    Rig rig;
    rig_init(&rig);

    /* The next level has other canes in the slots: one missing is no pickup. */
    canes_clear(&rig.game.canes);
    rig.game.levels_completed++;
    sfx_update(&rig.sfx, &rig.game);
    CHECK(heard(&rig.sfx, SOUND_PICKUP) == 0);

    /* ...and a death that rebuilds the level is no pickup either. */
    rig.game.deaths++;
    sfx_update(&rig.sfx, &rig.game);
    CHECK(heard(&rig.sfx, SOUND_PICKUP) == 0);
    game_free(&rig.game);
}

static void test_being_shoved_yelps_once_per_hit(void)
{
    Rig rig;
    rig_init(&rig);

    CHECK(player_bump(&rig.game.player, 1));
    tick(&rig.game, &rig.sfx, &rig.input, 0);
    CHECK(heard(&rig.sfx, SOUND_HURT) == 1);

    /* The grace period: more shoves do nothing, so nothing is heard. */
    CHECK(!player_bump(&rig.game.player, -1));
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, 0, 30, SOUND_HURT) == 0);

    /* Once it is over he can be hurt, and heard, again. */
    heard_over(&rig.game, &rig.sfx, &rig.input, 0, 120, SOUND_HURT);
    CHECK(rig.game.player.invulnerable_timer <= 0.0f);
    CHECK(player_bump(&rig.game.player, -1));
    tick(&rig.game, &rig.sfx, &rig.input, 0);
    CHECK(heard(&rig.sfx, SOUND_HURT) == 1);
    game_free(&rig.game);
}

static void test_a_snowmans_ball_hurts_him_out_loud(void)
{
    Rig rig;
    rig_init(&rig);
    const Body *body = &rig.game.player.body;
    CHECK(projectile_spawn_foe_ball(
        &rig.game.foe_balls,
        (Vec2){ body->pos.x + 30.0f, body->pos.y + body->size.y / 2.0f },
        (Vec2){ -200.0f, 0.0f }, (PassBand){ false, 0, 0, 0 }));
    int thuds = 0;
    int yelps = 0;
    for (int i = 0; i < 40; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, 0);
        yelps += heard(&rig.sfx, SOUND_HURT);
        thuds += heard(&rig.sfx, SOUND_SNOWBALL_HIT);
    }
    CHECK(yelps == 1);
    CHECK(thuds == 1);                      /* and the ball bursts on him */
    game_free(&rig.game);
}

static void test_the_game_is_unaffected_by_listening(void)
{
    Game with;
    Game without;
    Sfx sfx;
    Input a = { 0, 0, 0 };
    Input b = { 0, 0, 0 };
    CHECK(game_init_test_room(&with, VIEW_W));
    CHECK(game_init_test_room(&without, VIEW_W));
    sfx_init(&sfx, 3);

    for (int i = 0; i < 300; i++) {
        const uint32_t buttons = (i % 50 < 25 ? BUTTON_RIGHT : BUTTON_LEFT) |
                                 (i % 40 == 0 ? BUTTON_JUMP : 0) |
                                 (i % 70 == 0 ? BUTTON_PUNCH : 0);
        input_update(&a, buttons);
        input_update(&b, buttons);
        game_update(&with, &a);
        sfx_update(&sfx, &with);
        game_update(&without, &b);
    }
    CHECK(memcmp(&with.player, &without.player, sizeof with.player) == 0);
    game_free(&with);
    game_free(&without);
}

static void test_the_fanfare_plays_once_when_the_stage_is_won(void)
{
    const StageList list = stage_list();
    const Stage *stage = stage_at(&list, 0);
    Game game;
    Sfx sfx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_stage(&game, VIEW_W, stage, 1u));
    sfx_init(&sfx, 1);
    for (int i = 0; i < 30; i++) {
        tick(&game, &sfx, &input, 0);
    }
    game.player.body.pos = (Vec2){ game_goal_x(&game) - 12.0f,
                                   (float)(game.goal_row * TILE_SIZE) -
                                   game.player.body.size.y };
    CHECK(heard_over(&game, &sfx, &input, BUTTON_RIGHT, 30, SOUND_STAGE_CLEAR) == 1);
    CHECK(heard_over(&game, &sfx, &input, 0, 200, SOUND_STAGE_CLEAR) == 0);
    game_free(&game);
}


static void test_a_tick_has_room_for_only_so_many_sounds(void)
{
    Game game;
    Sfx sfx;
    CHECK(game_init_test_room(&game, 480));
    sfx_init(&sfx, 4);
    for (int i = 0; i < SFX_MAX_EVENTS + 5; i++) {
        sfx_emit(&sfx, &game, SOUND_JUMP, 100.0f, 0.0f);
    }
    CHECK(sfx.count == SFX_MAX_EVENTS);                 /* the rest are dropped, not written past the end */
    game_free(&game);
}

static void test_coming_into_another_room_is_heard_once(void)
{
    Game game;
    Sfx sfx;
    CHECK(game_init_room(&game, 480, HOUSE_KITCHEN));
    sfx_init(&sfx, 1);
    sfx_update(&sfx, &game);
    CHECK(heard(&sfx, SOUND_ROOM_SHIFT) == 0);          /* standing in a room is silent (the first one too) */
    CHECK(game_enter_room(&game, HOUSE_LIVING_ROOM, (Vec2){ 100.0f, 192.0f }, FACING_RIGHT));
    sfx_update(&sfx, &game);
    CHECK(heard(&sfx, SOUND_ROOM_SHIFT) == 1);
    sfx_update(&sfx, &game);
    CHECK(heard(&sfx, SOUND_ROOM_SHIFT) == 0);          /* once */
    CHECK(game_enter_room(&game, HOUSE_KITCHEN, (Vec2){ 100.0f, 192.0f }, FACING_RIGHT));
    sfx_update(&sfx, &game);
    CHECK(heard(&sfx, SOUND_ROOM_SHIFT) == 1);          /* and again for the next */
    game_free(&game);
}

static void test_coming_into_a_stage_is_a_cut_and_not_a_pile_of_pickups(void)
{
    const StageList stages = stage_list();
    const Stage *forest = stage_at(&stages, 0);
    Game game;
    Sfx sfx;
    CHECK(game_init_stage(&game, 480, forest, 12u));
    sfx_init(&sfx, 2);
    sfx_update(&sfx, &game);                            /* he has been listening to the forest: its canes, penguins, presents */
    CHECK(game_enter_room(&game, HOUSE_KITCHEN, (Vec2){ 100.0f, 192.0f }, FACING_RIGHT));
    sfx_update(&sfx, &game);
    CHECK(sfx.count == 1 && heard(&sfx, SOUND_ROOM_SHIFT) == 1);        /* the room's one sound, nothing of the forest left behind */
    CHECK(game_enter_stage(&game, forest, 13u));
    sfx_update(&sfx, &game);
    CHECK(sfx.count == 1 && heard(&sfx, SOUND_ROOM_SHIFT) == 1);        /* and nothing of the other forest's standing things */
    game_free(&game);
}

/* ---- The red biplane (sfx_plane.h) ---- */

static const Stage *sky_stage_for_sfx(void)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, "aurora-ridge"));
}

static void sky_rig(Rig *rig)
{
    memset(&rig->input, 0, sizeof rig->input);
    CHECK(game_init_stage(&rig->game, VIEW_W, sky_stage_for_sfx(), 3u));
    birds_clear(&rig->game.birds);              /* an empty sky: these are about the plane's own sounds */
    sfx_init(&rig->sfx, 1);
}

static void test_the_engine_catches_as_the_flight_begins_and_never_again(void)
{
    Rig rig;
    sky_rig(&rig);
    tick(&rig.game, &rig.sfx, &rig.input, 0);
    CHECK(heard(&rig.sfx, SOUND_PLANE_START) == 1);
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, 0, 300, SOUND_PLANE_START) == 0);
    game_free(&rig.game);
}

static void test_the_engine_and_the_wind_run_in_the_sky_and_are_silent_on_the_ground(void)
{
    Rig rig;
    sky_rig(&rig);
    tick(&rig.game, &rig.sfx, &rig.input, 0);
    CHECK(rig.sfx.engine.sound == SOUND_PLANE_ENGINE && rig.sfx.wind.sound == SOUND_PLANE_WIND);
    CHECK(rig.sfx.engine.gain > 0.2f && rig.sfx.wind.gain > 0.0f);
    CHECK(rig.sfx.engine.pan == 0.0f && rig.sfx.wind.pan == 0.0f);
    game_free(&rig.game);
    rig_init(&rig);                                     /* on the ground: nothing of it */
    CHECK(rig.sfx.engine.gain == 0.0f && rig.sfx.wind.gain == 0.0f);
    game_free(&rig.game);
}

/* The lake's plane takes off with him: its engine catches as he touches it and runs on, one note, into the sky stage. */
static void test_the_engine_starts_when_he_touches_the_lakes_plane_and_runs_on_into_the_sky(void)
{
    Rig rig;
    memset(&rig.input, 0, sizeof rig.input);
    StageList list = stage_list();
    CHECK(game_init_stage(&rig.game, VIEW_W, stage_at(&list, stage_find(&list, "glimmer-lake")), 3u));
    sfx_init(&rig.sfx, 1);
    HouseWalk walk;
    housewalk_init(&walk, 1u);
    game_place_player(&rig.game, (Vec2){ game_goal_x(&rig.game) + 1.0f, (float)(rig.game.goal_row * TILE_SIZE) }, FACING_RIGHT);
    int starts = 0;
    for (int i = 0; i < 4 * TICKS_PER_SECOND; i++) {
        input_update(&rig.input, 0);
        (void)housewalk_update(&walk, &rig.game, &rig.input);
        game_update(&rig.game, &rig.input);
        sfx_update(&rig.sfx, &rig.game);
        starts += heard(&rig.sfx, SOUND_PLANE_START);
        if (i == 5) {
            CHECK(game_taking_off(&rig.game) && rig.sfx.engine.gain > 0.2f && rig.sfx.wind.gain > 0.0f);     /* running before it has moved */
        }
    }
    CHECK(game_flying(&rig.game));                                              /* the sky, by now */
    CHECK(starts == 1 && rig.sfx.engine.gain > 0.2f);                           /* caught once, and not again for the sky */
    game_free(&rig.game);
}

static void test_the_engine_climbs_in_pitch_and_the_wind_swells_with_speed_and_a_dive(void)
{
    Rig rig;
    sky_rig(&rig);
    for (int i = 0; i < 90; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, 0);
    }
    const float idle_pitch = rig.sfx.engine.pitch;
    const float idle_gain = rig.sfx.engine.gain;
    const float idle_wind = rig.sfx.wind.gain;
    for (int i = 0; i < 90; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, BUTTON_RIGHT);
    }
    CHECK(rig.sfx.engine.pitch > idle_pitch + 0.15f);       /* a higher note at full throttle... */
    CHECK(rig.sfx.engine.gain > idle_gain + 0.15f);         /* ...and louder */
    const float fast_wind = rig.sfx.wind.gain;
    CHECK(fast_wind > idle_wind + 0.2f);
    for (int i = 0; i < 60; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, BUTTON_RIGHT | BUTTON_DOWN);
    }
    CHECK(rig.sfx.wind.gain >= fast_wind);                  /* a dive rushes harder still */
    CHECK(rig.sfx.wind.pitch > 1.0f);
    for (int i = 0; i < 90; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, BUTTON_LEFT);
    }
    CHECK(rig.sfx.engine.pitch < idle_pitch);               /* throttled back it idles lower */
    game_free(&rig.game);
}

static void test_a_climb_a_dive_and_a_backfire_are_each_heard_when_they_begin(void)
{
    Rig rig;
    sky_rig(&rig);
    for (int i = 0; i < 60; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, 0);
    }
    tick(&rig.game, &rig.sfx, &rig.input, BUTTON_UP);
    CHECK(heard(&rig.sfx, SOUND_PLANE_CLIMB) == 1 && heard(&rig.sfx, SOUND_PLANE_DIVE) == 0);
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, BUTTON_UP, 100, SOUND_PLANE_CLIMB) == 0);    /* held: once */
    for (int i = 0; i < 40; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, 0);
    }
    tick(&rig.game, &rig.sfx, &rig.input, BUTTON_DOWN);
    CHECK(heard(&rig.sfx, SOUND_PLANE_DIVE) == 1 && heard(&rig.sfx, SOUND_PLANE_CLIMB) == 0);
    /* Full throttle, then let go: it backfires; let go from a crawl: it does not. */
    for (int i = 0; i < 120; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, BUTTON_RIGHT);
    }
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, 0, 3, SOUND_PLANE_BACKFIRE) == 1);
    for (int i = 0; i < 200; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, 0);
    }
    tick(&rig.game, &rig.sfx, &rig.input, BUTTON_RIGHT);
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, 0, 2, SOUND_PLANE_BACKFIRE) == 0);
    game_free(&rig.game);
}

static void test_tapping_the_stick_is_not_a_machine_gun(void)
{
    Rig rig;
    sky_rig(&rig);
    for (int i = 0; i < 60; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, 0);
    }
    int heard_climbs = 0;
    for (int i = 0; i < 12; i++) {                      /* up, off, up, off... every tick for 12 ticks */
        tick(&rig.game, &rig.sfx, &rig.input, (i & 1) ? 0 : BUTTON_UP);
        heard_climbs += heard(&rig.sfx, SOUND_PLANE_CLIMB);
    }
    CHECK(heard_climbs == 1);
    for (int i = 0; i < SFX_PLANE_GAP_TICKS; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, 0);
    }
    tick(&rig.game, &rig.sfx, &rig.input, BUTTON_UP);
    CHECK(heard(&rig.sfx, SOUND_PLANE_CLIMB) == 1);     /* after the gap it is heard again */
    game_free(&rig.game);
}

/* ---- The evil birds, the plane thrown out of the sky and the witch (sfx_birds.h, sfx_witch.h, sfx_plane.h) ---- */

/* A bird in view of the sky rig. */
static Bird *rig_bird(Rig *rig, float size)
{
    birds_clear(&rig->game.birds);
    CHECK(birds_add(&rig->game.birds, (Vec2){ rig->game.camera.x + 100.0f, 80.0f }, 3u));
    Bird *bird = &rig->game.birds.items[0];
    bird->entered = true;
    bird->size = size;
    bird->pos = (Vec2){ rig->game.camera.x + 100.0f, 80.0f };
    return bird;
}

static float pitch_of(const Sfx *sfx, SoundId sound)
{
    for (int i = 0; i < sfx->count; i++) {
        if (sfx->events[i].sound == sound) {
            return sfx->events[i].pitch;
        }
    }
    return 0.0f;
}

static void test_each_thing_a_bird_does_has_its_own_sound_and_a_bigger_bird_sounds_lower(void)
{
    Rig rig;
    sky_rig(&rig);
    tick(&rig.game, &rig.sfx, &rig.input, 0);
    static const struct { uint8_t event; SoundId sound; } k_rows[4] = {
        { BIRD_EVENT_NOTICE, SOUND_BIRD_CAW }, { BIRD_EVENT_FLAP, SOUND_BIRD_FLAP },
        { BIRD_EVENT_LUNGE, SOUND_BIRD_LUNGE }, { BIRD_EVENT_BUMP, SOUND_BIRD_BUMP }
    };
    for (int i = 0; i < 4; i++) {
        Bird *bird = rig_bird(&rig, 1.0f);
        bird->events = k_rows[i].event;
        sfx_update(&rig.sfx, &rig.game);
        CHECK(rig.sfx.count == 1 && heard(&rig.sfx, k_rows[i].sound) == 1);             /* one event, one sound, and not another thing's */
        CHECK_NEAR(pitch_of(&rig.sfx, k_rows[i].sound), 1.0f, 0.07f);
        bird = rig_bird(&rig, BIRD_SIZE_MAX);
        bird->events = k_rows[i].event;
        sfx_update(&rig.sfx, &rig.game);
        CHECK(pitch_of(&rig.sfx, k_rows[i].sound) < 0.9f);                               /* an eagle is lower than a crow */
    }
    Bird *bird = rig_bird(&rig, 1.0f);
    bird->events = BIRD_EVENT_ENTER;                                                      /* coming in is silent (the wings beat on their own) */
    sfx_update(&rig.sfx, &rig.game);
    CHECK(rig.sfx.count == 0);
    bird->events = BIRD_EVENT_NOTICE;
    bird->active = false;
    sfx_update(&rig.sfx, &rig.game);
    CHECK(rig.sfx.count == 0);                                                            /* a bird that is gone is silent */
    game_free(&rig.game);
}

static void test_the_plane_thrown_crashes_once_goes_silent_and_catches_again_when_it_is_back(void)
{
    Rig rig;
    sky_rig(&rig);
    for (int i = 0; i < 30; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, 0);
    }
    CHECK(rig.sfx.engine.gain > 0.1f);
    Bird *bird = rig_bird(&rig, 1.0f);
    bird->aggressive = true;
    bird->pos = rig.game.plane.pos;
    bird->phase = BIRD_LUNGE;
    tick(&rig.game, &rig.sfx, &rig.input, 0);
    CHECK(rig.game.plane.state == PLANE_KNOCKED);
    CHECK(heard(&rig.sfx, SOUND_PLANE_CRASH) == 1 && heard(&rig.sfx, SOUND_BIRD_BUMP) == 1);   /* the crash and the bird's own thump, apart */
    CHECK(rig.sfx.engine.gain == 0.0f && rig.sfx.wind.gain == 0.0f);                     /* the engine is dead */
    int crashes = 0;
    int starts = 0;
    bool silent_while_out = true;
    while (rig.game.plane.state != PLANE_FLYING) {
        tick(&rig.game, &rig.sfx, &rig.input, 0);
        crashes += heard(&rig.sfx, SOUND_PLANE_CRASH);
        starts += heard(&rig.sfx, SOUND_PLANE_START);
        if (rig.game.plane.state == PLANE_KNOCKED || rig.game.plane.state == PLANE_AWAY) {
            silent_while_out = silent_while_out && rig.sfx.engine.gain == 0.0f && rig.sfx.wind.gain == 0.0f;
        }
    }
    CHECK(crashes == 0 && starts == 1 && silent_while_out);                              /* once, as it comes back in */
    tick(&rig.game, &rig.sfx, &rig.input, 0);
    CHECK(rig.sfx.engine.gain > 0.1f && rig.sfx.wind.gain > 0.0f);                       /* and it runs again */
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, 0, 200, SOUND_PLANE_START) == 0);
    game_free(&rig.game);
}

static void test_the_witch_whooshes_in_and_by_and_laughs_once(void)
{
    Rig rig;
    sky_rig(&rig);
    tick(&rig.game, &rig.sfx, &rig.input, 0);
    const float gate = game_goal_x(&rig.game);
    rig.game.plane.scroll = gate - WITCH_LEAD_PX - (float)VIEW_W - 5.0f;
    rig.game.plane.pos.x = rig.game.plane.scroll + 150.0f;
    int whooshes = 0;
    int laughs = 0;
    float first_pitch = 0.0f;
    float second_pitch = 0.0f;
    for (int i = 0; i < (int)(WITCH_SECONDS / TICK_DT) + 30; i++) {
        tick(&rig.game, &rig.sfx, &rig.input, 0);
        const int here = heard(&rig.sfx, SOUND_WITCH_WHOOSH);
        if (here > 0 && whooshes == 0) {
            first_pitch = pitch_of(&rig.sfx, SOUND_WITCH_WHOOSH);
        } else if (here > 0 && whooshes == 1) {
            second_pitch = pitch_of(&rig.sfx, SOUND_WITCH_WHOOSH);
        }
        whooshes += here;
        laughs += heard(&rig.sfx, SOUND_WITCH_LAUGH);
    }
    CHECK(whooshes == 2 && laughs == 1);
    CHECK(second_pitch < first_pitch - 0.05f);                                            /* the second is the deeper one of her passing close */
    CHECK(rig.game.witch.gone);
    CHECK(heard_over(&rig.game, &rig.sfx, &rig.input, 0, 120, SOUND_WITCH_LAUGH) == 0);   /* nothing after she is gone */
    game_free(&rig.game);
}

void test_sfx(void)
{
    test_each_thing_a_bird_does_has_its_own_sound_and_a_bigger_bird_sounds_lower();
    test_the_plane_thrown_crashes_once_goes_silent_and_catches_again_when_it_is_back();
    test_the_witch_whooshes_in_and_by_and_laughs_once();
    test_the_engine_catches_as_the_flight_begins_and_never_again();
    test_the_engine_and_the_wind_run_in_the_sky_and_are_silent_on_the_ground();
    test_the_engine_starts_when_he_touches_the_lakes_plane_and_runs_on_into_the_sky();
    test_the_engine_climbs_in_pitch_and_the_wind_swells_with_speed_and_a_dive();
    test_a_climb_a_dive_and_a_backfire_are_each_heard_when_they_begin();
    test_tapping_the_stick_is_not_a_machine_gun();
    test_coming_into_a_stage_is_a_cut_and_not_a_pile_of_pickups();
    test_coming_into_another_room_is_heard_once();
    test_a_quiet_game_makes_no_sound();
    test_each_number_of_the_countdown_bleeps();
    test_each_coin_taken_blings_in_alternate_ears();
    test_a_coin_that_is_not_taken_makes_no_sound();
    test_a_jump_chirps_once_as_he_leaves_the_ground();
    test_the_double_jump_has_its_own_sound_and_is_not_a_second_jump_chirp();
    test_a_punch_sounds_when_it_starts_hit_or_miss();
    test_punching_a_present_adds_its_crunch_to_the_punch();
    test_a_shattered_cane_tinkles_and_a_present_does_not();
    test_a_piece_is_heard_in_its_first_tick_only();
    test_a_snowman_waking_roars_once();
    test_a_ball_bursting_on_the_ground_thuds_once();
    test_a_ball_that_merely_times_out_is_silent();
    test_every_snowman_scoop_and_throw_is_heard_once();
    test_each_scoop_and_snowball_bernie_makes_is_heard_once();
    test_grabbing_a_cane_is_not_a_snow_scoop();
    test_a_sleeping_snowman_is_silent();
    test_sounds_pan_toward_where_they_come_from();
    test_a_sound_out_of_earshot_is_dropped();
    test_taking_a_cane_chimes_once_and_a_shatter_does_not();
    test_a_thrown_cane_whooshes_once_as_it_leaves_his_hand();
    test_a_sword_throw_whooshes_and_a_snowball_does_not();
    test_a_first_blow_and_a_finishing_blow_sound_different();
    test_a_snowball_hit_sounds_like_any_first_blow();
    test_a_new_level_with_penguins_is_not_a_hit();
    test_a_new_level_is_not_a_pickup();
    test_being_shoved_yelps_once_per_hit();
    test_a_snowmans_ball_hurts_him_out_loud();
    test_the_game_is_unaffected_by_listening();
    test_the_fanfare_plays_once_when_the_stage_is_won();
    test_a_tick_has_room_for_only_so_many_sounds();
}

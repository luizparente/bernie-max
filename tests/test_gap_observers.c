/*
 * test_gap_observers.c - What is heard and seen of the things whose events no other suite raises: each event is set on a game by hand, and its sound must be queued or its particles
 * thrown. Also the shield's dash cut short and the torch's ball gone off the screen.
 */
#include <string.h>

#include "test.h"

#include "core/config.h"
#include "items/fireball.h"
#include "player/player_shield.h"
#include "presentation/fx.h"
#include "presentation/fx_harpoon.h"
#include "presentation/fx_piranhas.h"
#include "presentation/fx_troopers.h"
#include "presentation/fx_walruses.h"
#include "sound/sfx.h"
#include "sound/sfx_barrels.h"
#include "sound/sfx_breaks.h"
#include "sound/sfx_cannoneers.h"
#include "sound/sfx_geysers.h"
#include "sound/sfx_harpoon.h"
#include "sound/sfx_ice_knights.h"
#include "sound/sfx_listing.h"
#include "sound/sfx_parrots.h"
#include "sound/sfx_piranhas.h"
#include "sound/sfx_ship_bells.h"
#include "sound/sfx_troopers.h"
#include "sound/sfx_walruses.h"
#include "world/game.h"
#include "world/game_breaks.h"

static Game g;
static Sfx s;
static Fx fx;

/* The observer, run once over `g` from silence, queued `want` and nothing but what it says. */
static bool heard(void (*observe)(Sfx *, const Game *), SoundId want)
{
    sfx_init(&s, 1u);
    observe(&s, &g);
    for (int i = 0; i < s.count; i++) {
        if (s.events[i].sound == want) {
            return true;
        }
    }
    return false;
}

/* How many particles the observer throws from an empty sky. */
static int thrown(void (*observe)(Fx *, const Game *))
{
    fx_init(&fx, 398, 1u);
    memset(fx.particles, 0, sizeof fx.particles);
    observe(&fx, &g);
    int n = 0;
    for (int i = 0; i < (int)(sizeof fx.particles / sizeof fx.particles[0]); i++) {
        n += fx.particles[i].active ? 1 : 0;
    }
    return n;
}

static void fresh(void)
{
    memset(&g, 0, sizeof g);
    g.wreck.present = true;
    g.falls.present = true;
    g.fort.present = true;
}

#define HEARS(observer, field, bit, sound) (fresh(), (field) = (bit), heard(observer, sound))

static void test_the_wrecks_things_are_heard(void)
{
    Barrel *barrel = &g.wreck.barrels.items[0];
    CHECK(HEARS(sfx_observe_barrels, barrel->events, BARREL_EVENT_WARN, SOUND_BARREL_RUMBLE));
    CHECK(HEARS(sfx_observe_barrels, barrel->events, BARREL_EVENT_BOUNCE, SOUND_BARREL_BOUNCE));
    CHECK(HEARS(sfx_observe_barrels, barrel->events, BARREL_EVENT_POP, SOUND_BARREL_BURST));
    Cannoneer *gunner = &g.wreck.cannoneers.items[0];
    CHECK(HEARS(sfx_observe_cannoneers, gunner->events, CANNONEER_EVENT_LIGHT, SOUND_CANNONEER_FUSE));
    CHECK(HEARS(sfx_observe_cannoneers, gunner->events, CANNONEER_EVENT_FIRE, SOUND_CANNONEER_FIRE));
    CHECK(HEARS(sfx_observe_cannoneers, gunner->events, CANNONEER_EVENT_STRUCK, SOUND_CANNONEER_HIT));
    Parrot *parrot = &g.wreck.parrots.items[0];
    CHECK(HEARS(sfx_observe_parrots, parrot->events, PARROT_EVENT_SQUAWK, SOUND_PARROT_SQUAWK));
    CHECK(HEARS(sfx_observe_parrots, parrot->events, PARROT_EVENT_DIVE, SOUND_PARROT_DIVE));
    CHECK(HEARS(sfx_observe_listing, g.wreck.listing.events, LISTING_EVENT_CREAK, SOUND_LIST_CREAK));
    CHECK(HEARS(sfx_observe_listing, g.wreck.listing.events, LISTING_EVENT_SHIFT, SOUND_LIST_SHIFT));
    CHECK(HEARS(sfx_observe_ship_bells, g.wreck.props.events, WRECK_PROP_EVENT_BELL, SOUND_SHIP_BELL));
}

static void test_the_falls_and_the_forts_things_are_heard(void)
{
    Piranha *fish = &g.falls.piranhas.items[0];
    CHECK(HEARS(sfx_observe_piranhas, fish->events, PIRANHA_EVENT_RIPPLE, SOUND_PIRANHA_RIPPLE));
    CHECK(HEARS(sfx_observe_piranhas, fish->events, PIRANHA_EVENT_LEAP, SOUND_PIRANHA_LEAP));
    CHECK(HEARS(sfx_observe_piranhas, fish->events, PIRANHA_EVENT_SPLASH, SOUND_PIRANHA_SPLASH));
    Trooper *trooper = &g.falls.troopers.items[0];
    CHECK(HEARS(sfx_observe_troopers, trooper->events, TROOPER_EVENT_SLIDE, SOUND_TROOPER_SLIDE));
    CHECK(HEARS(sfx_observe_troopers, trooper->events, TROOPER_EVENT_DIZZY, SOUND_TROOPER_DIZZY));
    Walrus *walrus = &g.falls.walruses.items[0];
    CHECK(HEARS(sfx_observe_walruses, walrus->events, WALRUS_EVENT_SLAM, SOUND_WALRUS_SLAM));
    CHECK(heard(sfx_observe_walruses, SOUND_WALRUS_CRACK));
    CHECK(HEARS(sfx_observe_geysers, g.workshop.riding, true, SOUND_FLOE_CREAK));
    IceKnight *knight = &g.fort.knights.items[0];
    CHECK(HEARS(sfx_observe_ice_knights, knight->events, KNIGHT_EVENT_STRUCK, SOUND_KNIGHT_HIT));
}

static void test_the_harpoon_and_the_breaking_are_heard(void)
{
    CHECK(HEARS(sfx_observe_harpoon, g.fireball.events, FIREBALL_EVENT_STUCK, SOUND_HARPOON_STICK));
    CHECK(HEARS(sfx_observe_harpoon, g.fireball.events, FIREBALL_EVENT_PIERCED, SOUND_HARPOON_PIERCE));
    CHECK(HEARS(sfx_observe_harpoon, g.harpoon_steps.events, HARPOON_STEP_EVENT_GONE, SOUND_HARPOON_STEP_GONE));
    CHECK(HEARS(sfx_observe_breaks, g.break_events, BREAK_EVENT_FROST, SOUND_HARPOON_PIERCE));
}

static void test_the_midnight_and_gargoyle_voices_are_whole(void)
{
    const SoundId ids[] = { SOUND_GARGOYLE_REAR, SOUND_GARGOYLE_SLAM, SOUND_MIDNIGHT_TOLL };
    for (int i = 0; i < 3; i++) {
        Sample sample;
        CHECK(synth_render(ids[i], &sample) && sample.length > 0);
        sample_free(&sample);
    }
}

static void test_the_things_throw_their_particles(void)
{
    fresh();
    g.fireball.events = FIREBALL_EVENT_STUCK;
    const int stuck = thrown(fx_observe_harpoon);
    g.fireball.events = FIREBALL_EVENT_PIERCED;
    CHECK(stuck > 0 && thrown(fx_observe_harpoon) > stuck);
    fresh();
    CHECK(thrown(fx_observe_piranhas) == 0 && thrown(fx_observe_walruses) == 0 && thrown(fx_observe_troopers) == 0);
    g.falls.piranhas.items[0].events = PIRANHA_EVENT_LEAP;
    CHECK(thrown(fx_observe_piranhas) > 0);
    g.falls.walruses.items[0].events = WALRUS_EVENT_SLAM;
    CHECK(thrown(fx_observe_walruses) > 0);
    Trooper *trooper = &g.falls.troopers.items[0];
    trooper->state = TROOPER_SLIDING;
    int sliding = thrown(fx_observe_troopers);
    trooper->timer = TICK_DT * 1.5f;                            /* a fleck every other tick: one of the two */
    sliding += thrown(fx_observe_troopers);
    CHECK(sliding > 0);
    fresh();
    trooper->events = TROOPER_EVENT_DIZZY;
    CHECK(thrown(fx_observe_troopers) > 0);
}

static void test_a_knock_cuts_the_shields_dash_short(void)
{
    Player player;
    Input input;
    memset(&player, 0, sizeof player);
    memset(&input, 0, sizeof input);
    player.has_lantern = true;
    player.lantern_is_shield = true;
    player.shield_dash = SHIELD_DASH_TIME;
    player.stagger_timer = 0.5f;
    player_shield_update(&player, &input);
    CHECK(player.shield_dash == 0.0f && player.shield_cooldown == SHIELD_DASH_COOLDOWN);
}

static void test_a_torchs_ball_that_leaves_the_screen_is_gone(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 64, 14));
    static DebrisPool debris;
    memset(&debris, 0, sizeof debris);
    Fireball ball;
    memset(&ball, 0, sizeof ball);
    ball.kind = FIREBALL_TORCH;
    ball.state = FIREBALL_FLYING;
    ball.dir = 1;
    ball.pos = (Vec2){ 900.0f, 40.0f };
    fireball_update(&ball, &map, &debris, 0.0f, 398.0f);
    CHECK(ball.events == FIREBALL_EVENT_GONE && ball.state == FIREBALL_NONE);
    tilemap_free(&map);
}

void test_gap_observers(void)
{
    test_the_wrecks_things_are_heard();
    test_the_falls_and_the_forts_things_are_heard();
    test_the_harpoon_and_the_breaking_are_heard();
    test_the_midnight_and_gargoyle_voices_are_whole();
    test_the_things_throw_their_particles();
    test_a_knock_cuts_the_shields_dash_short();
    test_a_torchs_ball_that_leaves_the_screen_is_gone();
}

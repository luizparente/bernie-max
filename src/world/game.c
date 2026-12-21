#include "world/game.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "world/carry.h"
#include "world/game_coins.h"
#include "world/game_movers.h"
#include "world/game_workshop.h"
#include "world/game_mine.h"
#include "world/game_pass.h"
#include "world/game_rockfall.h"
#include "world/game_yoyo.h"
#include "world/game_fort.h"
#include "world/game_shield.h"
#include "world/game_wreck.h"
#include "world/game_stables.h"
#include "world/game_stables_snowballs.h"
#include "world/game_lake_snowballs.h"
#include "world/game_pass_snowballs.h"
#include "world/game_falls_snowballs.h"
#include "world/game_rings.h"
#include "world/game_listing.h"
#include "world/game_fall.h"
#include "world/game_bats.h"
#include "world/game_cart.h"
#include "world/game_golems.h"
#include "world/game_gremlins.h"
#include "world/game_grunts.h"
#include "world/game_swoopers.h"
#include "world/game_crushers.h"
#include "world/game_spikes.h"
#include "world/game_springs.h"
#include "world/game_tank.h"
#include "world/game_village_snowballs.h"
#include "world/game_villagers.h"
#include "world/game_snipers.h"
#include "world/game_gulls.h"
#include "world/game_icy_sword.h"
#include "world/game_sealions.h"
#include "world/game_burrowers.h"
#include "world/game_lava_spits.h"
#include "world/game_thin_ice.h"
#include "world/game_water.h"
#include "world/game_claire.h"
#include "world/game_meeting.h"
#include "world/game_fireball.h"
#include "world/game_falls.h"
#include "world/game_harpoon.h"
#include "world/game_flight.h"
#include "world/game_slide.h"
#include "world/game_lava.h"
#include "world/game_penguins.h"
#include "world/game_player.h"
#include "world/game_quake.h"
#include "world/game_snowballs.h"
#include "world/game_syrup.h"
#include "world/game_stage_clear.h"
#include "world/game_sledge_off.h"
#include "world/game_takeoff.h"
#include "world/levels.h"
#include "world/house.h"
#include "world/stage.h"

/* How far below the map Bernie may fall before it counts as a death. */
#define DEATH_MARGIN_PX 64.0f

/* Snowballs this far beyond the view are still kept; further out they go. */
#define PROJECTILE_CULL_MARGIN_PX 64.0f

/* Puts Bernie back at the start of the current map with a clean slate. */
static void reset_run(Game *game)
{
    player_init(&game->player, game->spawn);
    game_place_claire(game);                    /* (his sister, in the Elf Workshop) */
    plane_init(&game->plane, game->spawn);      /* (the sky: spawn is where its middle starts) */
    witch_init(&game->witch);
    if (game_flying(game)) {
        game_flight_seat_player(game);
    }
    slide_reset(&game->slide, game->view_w);    /* (Glacier Slide: the sledge at the top of the mountain) */
    if (game_sliding(game)) {
        game_slide_seat_player(game);
    }
    projectile_pool_clear(&game->projectiles);
    projectile_pool_clear(&game->foe_balls);
    debris_pool_clear(&game->debris);
    coins_pool_clear(&game->coins);
    fireball_clear(&game->fireball);
    lava_spits_clear(&game->lava_spits, game->seed);
    quake_init(&game->quake, game->mine.present ? MINE_QUAKE_INTERVAL : 0.0f);      /* (a surprise: the first one comes half a minute in) */
    game->level_ticks = 0;
    game->clear_ticks = 0;
    game->respawn_ticks = 0;
    game->safe_feet = game->spawn;
    game->safe_row = (int)floorf((game->spawn.y + 0.5f) / (float)TILE_SIZE);
    camera_snap(&game->camera, game_player_center_x(game), game->view_w,
                game->map.cols * TILE_SIZE);
    if (game_flying(game)) {
        game->camera.x = game->plane.scroll;                /* (the sky's screen starts at its start) */
    }
    if (game_sliding(game)) {
        game->camera.x = game->slide.camera.x;
    }
    game_show_screen_to_penguins(game);
}

/*
 * Builds the level for game->seed and swaps it in, so a failed attempt leaves
 * the map being played untouched.
 */
static bool load_generated_level(Game *game)
{
    Level level;
    if (!level_generate(&level, &game->params, game->seed)) {
        return false;
    }
    tilemap_free(&game->map);
    game->map = level.map;
    game->canes = level.canes;
    game->boomerang_item = level.boomerang;
    game->lantern_item = level.lantern;
    game->bats = level.bats;
    game->burrowers = level.burrowers;
    game->gulls = level.gulls;
    game->grunts = level.grunts;
    game->snipers = level.snipers;
    game->crushers = level.crushers;
    game->tank = level.tank;
    game->villagers = level.villagers;
    game->springs = level.springs;
    game->spikes = level.spikes;
    game->arena_locked = false;
    game->arena_camera_floor = 0.0f;
    game->arena_door_rows = 0;
    game->arena_door_timer = 0.0f;
    game->arena_door_events = 0;
    game->birds = level.birds;
    game->sealions = level.sealions;
    (void)thin_ice_scan(&game->thin_ice, &game->map);
    game->penguins = level.penguins;
    game->trees = level.trees;
    game->snowmen = level.snowmen;
    game->spawn = level.spawn;
    game->goal_col = level.goal_col;
    game->goal_row = level.goal_row;
    game->village = level.village;
    game->workshop = level.workshop;
    game->pass = level.pass;
    slide_course_free(game->slide.course);                      /* (the mountain of the level before, if any) */
    game->slide.course = level.slide;
    game->wreck = level.wreck;
    game->fort = level.fort;
    game->falls = level.falls;
    game->mine = level.mine;
    game->stables = level.stables;
    bell_ring_clear(&game->bell_ring);
    if (level.pass.present || level.mine.present || level.fort.present || level.stables.present || level.falls.present) {
        thin_ice_set_seconds(&game->thin_ice, CRUMBLE_SECONDS);      /* the pass's ledges crumble faster than the lake's ice */
    }
    game->has_goal = level.theme != LEVEL_THEME_VILLAGE && level.theme != LEVEL_THEME_SLIDE;       /* (the village has no pole: its boss ends it; the slide has its own finish pole, game_slide.h; every other stage ends at one, the workshop's standing on its last belt) */
    return true;
}

bool game_init(Game *game, int view_w, uint32_t seed, const LevelParams *params)
{
    memset(game, 0, sizeof *game);
    game->view_w = view_w;
    game->generated = true;
    game->params = *params;
    level_params_sanitize(&game->params);
    game->seed = seed;

    if (!load_generated_level(game)) {
        return false;
    }
    reset_run(game);
    return true;
}

bool game_init_stage(Game *game, int view_w, const Stage *stage, uint32_t seed)
{
    if (stage == NULL) {
        return false;
    }
    const LevelParams params = stage_params(stage);
    if (!game_init(game, view_w, seed, &params)) {
        return false;
    }
    game->single_stage = true;
    game->stage = stage;
    return true;
}

bool game_init_test_room(Game *game, int view_w)
{
    memset(game, 0, sizeof *game);
    game->view_w = view_w;

    if (!levels_load_test_room(&game->map, &game->spawn, view_w / TILE_SIZE)) {
        return false;
    }
    /* One cane between the spawn and the low bar, for Bernie to walk behind. */
    const int pad = (game->map.cols - TEST_ROOM_COLS) / 2;
    penguins_clear(&game->penguins);          /* none: the room is for testing moves */
    canes_clear(&game->canes);
    /* The golden boomerang, a little further on, for trying out the throw. */
    boomerang_pickup_set(&game->boomerang_item,
                         (Vec2){ ((float)(pad + 9) + 0.5f) * (float)TILE_SIZE,
                                 (float)((SCREEN_H / TILE_SIZE - 2) * TILE_SIZE) },
                         false, 0.0f);
    (void)canes_add(&game->canes,
                    (Vec2){ ((float)(pad + 3) + 0.5f) * (float)TILE_SIZE,
                            (float)((SCREEN_H / TILE_SIZE - 2) * TILE_SIZE) },
                    false);
    reset_run(game);
    return true;
}

bool game_init_room(Game *game, int view_w, HouseRoom room)
{
    if (game == NULL) {
        return false;
    }
    memset(game, 0, sizeof *game);
    game->view_w = view_w;
    if (!house_room_load(room, &game->map, &game->spawn)) {
        return false;
    }
    game->indoors = true;
    game->room = room;
    penguins_clear(&game->penguins);
    canes_clear(&game->canes);
    snowmen_clear(&game->snowmen);
    trees_clear(&game->trees);
    reset_run(game);
    return true;
}

void game_init_blank(Game *game, int view_w, TileMap *map, Vec2 spawn)
{
    if (game == NULL) {
        return;
    }
    memset(game, 0, sizeof *game);
    game->view_w = view_w;
    if (map != NULL) {
        game->map = *map;
        map->tiles = NULL;
        map->cols = 0;
        map->rows = 0;
    }
    game->spawn = spawn;
    penguins_clear(&game->penguins);
    canes_clear(&game->canes);
    snowmen_clear(&game->snowmen);
    trees_clear(&game->trees);
    reset_run(game);
}

void game_free(Game *game)
{
    tilemap_free(&game->map);
    slide_course_free(game->slide.course);
    game->slide.course = NULL;
}

float game_goal_x(const Game *game)
{
    return ((float)game->goal_col + 0.5f) * (float)TILE_SIZE;
}

bool game_player_down(const Game *game)
{
    return game->respawn_ticks > 0;
}

int game_respawn_seconds(const Game *game)
{
    return (game->respawn_ticks + TICKS_PER_SECOND - 1) / TICKS_PER_SECOND;
}

static void handle_goal(Game *game)
{
    const uint32_t current = game->seed;
    const Carry carry = carry_of(game);         /* he keeps his money and what is in his hand */

    game->levels_completed++;
    game->seed = level_next_seed(current);
    if (!load_generated_level(game)) {
        game->seed = current;               /* replay this level instead */
        (void)load_generated_level(game);
    }
    reset_run(game);
    carry_apply(game, &carry);
}

void game_update(Game *game, const Input *input)
{
    game->player.blow_landed = false;           /* set again by any rule whose strike of his lands this tick (game_recoil_from_blow) */
    if (game_update_meeting(game, input)) {
        return;                                 /* the two are talking: the world stands still */
    }
    if (game_flying(game)) {
        game_update_flight(game, input);        /* no ground, no walking rules: the plane flies */
        return;
    }
    if (game_sliding(game)) {
        game_update_slide(game, input);         /* no walking either: the sledge rides the mountain */
        return;
    }
    const bool down = game_player_down(game);
    /* Once the pole is touched his hands are off the controls (see game_stage_clear.h). */
    const bool cleared = game_stage_cleared(game);
    const Input finish = game_clear_input(game);
    const Input cart = game_cart_input(input);                   /* the Rail Run: the cart carries him on (nothing elsewhere) */
    const Input *pressed = cleared ? &finish : (game_cart_riding(game) ? &cart : input);
    game_cart_set_pace(game);
    game_show_screen_to_penguins(game);
    /* No snow in the house, the cave, the toy factory, the mine or on the wreck (bare planks and ice): nothing to scoop, no snowball to throw. */
    game->player.snowless = game->indoors || game->params.theme == LEVEL_THEME_CAVE || game->params.theme == LEVEL_THEME_WORKSHOP || game->params.theme == LEVEL_THEME_WRECK || game->params.theme == LEVEL_THEME_MINE;
    const float fall_before = game->player.body.vel.y;      /* a landing zeroes it: the springs need to know he was falling */
    game_update_pass_wind(game);                /* the wind's push on him and Claire (nothing outside Blizzard Pass) */
    game_update_listing(game);                  /* the ship's list clock: creatures and cannonballs feel it, he does not (nothing outside the Icebound Wreck) */
    game_update_quake(game);                    /* the mine's earthquake: the same kind of push, and the heaves (nothing elsewhere) */
    if (!down) {
        player_update(&game->player, pressed, &game->map, &game->canes,
                      &game->boomerang_item, &game->lantern_item, &game->penguins,
                      &game->projectiles, &game->debris, &game->fireball);
        player_update_boomerang(&game->player, &game->map, &game->penguins,
                                &game->debris);
        game_note_safe_ground(game);
        game_update_movers(game);            /* the workshop's moving platforms take him (the map does not know them): after the safe ground is noted, so one is never where he respawns */
        game_update_yoyo(game, pressed);
        game_update_shield(game);            /* the Holly Shield's dash smashes cracked walls */
    }
    game_update_claire(game, 0u);               /* after he has moved: she follows him, and her fist is live for the creatures below */
    const Body *body = &game->player.body;
    /* While he is down the others look at the place where he will land. */
    const Vec2 feet = down ? game->respawn_feet
                           : (Vec2){ game_player_center_x(game), body->pos.y + body->size.y };
    const Vec2 middle = down ? (Vec2){ feet.x, feet.y - body->size.y / 2.0f }
                             : (Vec2){ feet.x, body->pos.y + body->size.y / 2.0f };
    game_update_fireball(game);
    game_update_rings(game, pressed);           /* the Golden Reins' lasso hooks a paddock ring, and he swings (nothing elsewhere) */
    game_update_harpoon(game);                  /* a harpoon stuck in a wall is a step for a few seconds */
    game_strike_penguins_with_fireball(game);
    game_strike_penguins_with_yoyo(game);
    game_update_thin_ice(game);                 /* before the sealions: one that bursts through breaks its patch after the clocks ran */
    game_update_bats(game, middle, body->size);
    game_update_burrowers(game, feet);
    game_update_gulls(game, middle);
    game_update_grunts(game);
    game_update_snipers(game);
    game_update_crushers(game);
    game_update_tank(game);
    game_update_villagers(game);
    game_update_pass(game);                     /* Blizzard Pass: the staff's ring, skeletons, snowballs, icicles, snowbank tunnels (nothing elsewhere) */
    game_update_stables(game);                  /* Reindeer Stables: scarecrows, crows and their horseshoes, brutes (nothing elsewhere) */
    game_update_falls(game);                    /* Arctic Falls: troopers, piranhas, walruses, geysers, curtains, ice chunks (nothing elsewhere) */
    game_update_wreck(game);                    /* the Icebound Wreck: rolling cargo, scuttlers, ghost parrots, cannoneers, icicles, bells (nothing elsewhere) */
    game_update_fort(game);                     /* the Snow Fort: snowlings, kite scouts, ice knights (nothing elsewhere) */
    game_update_gremlins(game);                 /* Abandoned Mine: the Coal Gremlins, the Gravebat Swoopers, the Stone Golems (nothing elsewhere) */
    game_update_swoopers(game);
    game_update_golems(game);
    game_update_rockfall(game);
    game_update_mine(game);                     /* Abandoned Mine: the light round him (nothing elsewhere) */
    game_update_workshop(game);                 /* the Elf Workshop: belts, machines, rolling toys, tin soldiers, jack-in-the-boxes, chuggers (nothing elsewhere) */
    if (!down) {
        game_update_springs(game, fall_before);
    }
    game_update_spikes(game);
    game_update_sealions(game);
    game_update_lava_spits(game);
    penguins_update(&game->penguins, &game->map, feet);
    game_update_icy_sword(game);                /* after every creature has moved: what the blade reaches is frozen where it is */
    snowmen_update(&game->snowmen, &game->map, &game->foe_balls, middle,
                   body->size, body->vel, (float)game->view_w);
    projectile_pool_update(&game->projectiles, &game->map, &game->debris);
    projectile_pool_update(&game->foe_balls, &game->map, &game->debris);
    (void)projectile_clash(&game->projectiles, &game->foe_balls, &game->debris);
    if (!down) {
        game_burst_snowballs_with_boomerang(game);
        game_burst_snowballs_with_yoyo(game);
    }
    if (!down && !cleared) {
        game_hit_player_with_snowballs(game);
    }
    game_strike_penguins_with_projectiles(game);
    game_strike_village_with_projectiles(game);
    game_strike_fort_with_projectiles(game);
    game_strike_stables_with_projectiles(game);       /* Reindeer Stables: scarecrows, crows and brutes (nothing elsewhere) */
    game_strike_lake_with_projectiles(game);          /* Glimmer Lake: gulls and sealions */
    game_strike_pass_with_projectiles(game);          /* Blizzard Pass: the three skeletons (nothing elsewhere) */
    game_strike_falls_with_projectiles(game);         /* Arctic Falls: troopers, piranhas, walruses (nothing elsewhere) */
    if (!down && !cleared) {
        game_shove_player_from_penguins(game);
        game_shove_player_from_bats(game);
        game_shove_player_from_gulls(game);
        game_shove_player_from_grunts(game);
        game_shove_player_from_snipers(game);
        game_shove_player_from_crushers(game);
        game_shove_player_from_tank(game);
        game_shove_player_from_spikes(game);
        game_shove_player_from_sealions(game);
        game_shove_player_from_burrowers(game);
        game_shove_player_from_lava_spits(game);
        game_shove_player_from_workshop(game);
        game_shove_player_from_pass(game);
        game_shove_player_from_wreck(game);
        game_shove_player_from_fort(game);
        game_shove_player_from_stables(game);
        game_shove_player_from_falls(game);
        game_shove_player_from_gremlins(game);
        game_shove_player_from_swoopers(game);
        game_shove_player_from_golems(game);
        game_shove_player_from_rockfall(game);
    }
    debris_pool_update(&game->debris);
    game_drop_coins_from_presents(game);
    coins_pool_update(&game->coins, &game->map);
    if (!down) {
        game->money += COIN_VALUE *
                       coins_collect(&game->coins, body_rect(&game->player.body));
    }
    game_claire_take_coins(game);                        /* his sister takes the ones she touches */
    game->level_ticks++;
    if (cleared) {
        game->clear_ticks++;
    }
    const bool takes_off = game_taking_off(game);       /* the lake's plane takes him away: the camera goes with it */
    game_update_takeoff(game);
    game_update_sledge_off(game);                       /* (the wreck's sledge: he and his sister hop on it and ride off)  */
    const bool rides_off = game_sledge_off_aboard(game);

    camera_follow(&game->camera, takes_off ? game->plane.pos.x : (rides_off ? game_sledge_off_pos(game).x : feet.x), game->view_w,
                  game->map.cols * TILE_SIZE);
    game_hold_arena_camera(game);
    projectile_pool_cull(&game->projectiles,
                         game->camera.x - PROJECTILE_CULL_MARGIN_PX,
                         game->camera.x + (float)game->view_w +
                             PROJECTILE_CULL_MARGIN_PX);
    projectile_pool_cull(&game->foe_balls,
                         game->camera.x - PROJECTILE_CULL_MARGIN_PX,
                         game->camera.x + (float)game->view_w +
                             PROJECTILE_CULL_MARGIN_PX);

    if (down) {
        game->respawn_ticks--;      /* at zero he is let go, and falls in */
    } else if (cleared) {
        return;                     /* the stage is won: nothing more can happen to him */
    } else if (game_fall_into_lava(game) || game_fall_into_water(game) || game_fall_into_syrup(game)) {
        return;                     /* sunk in the cave's lava, the lake's water or the village's syrup: the same as any pit, see game_lava.h */
    } else if (game->player.body.pos.y >
               tilemap_pixel_height(&game->map) + DEATH_MARGIN_PX) {
        game_begin_fall(game);
    } else if ((game->has_goal && game_player_center_x(game) >= game_goal_x(game)) || game_tank_defeated(game)) {
        if (game->single_stage) {
            game_finish_stage(game);
            game_update_takeoff(game);              /* (the lake's plane: it is at its place for this very tick's observers) */
            game_update_sledge_off(game);
        } else {
            handle_goal(game);
        }
    }
}

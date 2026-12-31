#include "presentation/fx.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "world/game_flight.h"
#include "world/game_takeoff.h"
#include "presentation/fx_boomerang.h"
#include "presentation/fx_bats.h"
#include "presentation/fx_birds.h"
#include "presentation/fx_stables.h"
#include "presentation/fx_bow.h"
#include "presentation/fx_burrowers.h"
#include "presentation/fx_scuttlers.h"
#include "presentation/fx_troopers.h"
#include "presentation/fx_piranhas.h"
#include "presentation/fx_walruses.h"
#include "presentation/fx_geysers.h"
#include "presentation/fx_harpoon.h"
#include "presentation/fx_fireball.h"
#include "presentation/fx_lava.h"
#include "presentation/fx_thin_ice.h"
#include "presentation/fx_syrup.h"
#include "presentation/fx_water.h"
#include "presentation/fx_sealions.h"
#include "presentation/fx_grunts.h"
#include "presentation/fx_halls.h"
#include "presentation/fx_crushers.h"
#include "presentation/fx_barney.h"
#include "presentation/fx_claire.h"
#include "presentation/fx_dark_hole.h"
#include "presentation/fx_dead.h"
#include "presentation/fx_finale.h"
#include "presentation/fx_witch_boss.h"
#include "presentation/fx_tank.h"
#include "presentation/fx_villagers.h"
#include "presentation/fx_hotsprings.h"
#include "presentation/fx_pass.h"
#include "presentation/fx_ward.h"
#include "presentation/fx_slide.h"
#include "presentation/fx_fort_works.h"
#include "presentation/fx_icicles.h"
#include "presentation/fx_quake.h"
#include "presentation/fx_rockfall.h"
#include "presentation/fx_constructs.h"
#include "presentation/fx_snipers.h"
#include "presentation/fx_gulls.h"
#include "presentation/fx_frozen.h"
#include "presentation/fx_canes.h"
#include "presentation/fx_coins.h"
#include "presentation/fx_debris.h"
#include "presentation/fx_flakes.h"
#include "presentation/fx_front_layer.h"
#include "presentation/fx_goal.h"
#include "presentation/fx_particles.h"
#include "presentation/fx_penguins.h"
#include "presentation/fx_player.h"
#include "presentation/fx_plane.h"
#include "presentation/fx_plane_knock.h"
#include "presentation/fx_witch.h"
#include "presentation/fx_presents.h"
#include "presentation/fx_projectiles.h"
#include "presentation/fx_shooting_star.h"
#include "presentation/fx_snowmen.h"
#include "presentation/fx_stage_clear.h"
#include "presentation/fx_steam.h"
#include "presentation/fx_presses.h"
#include "presentation/fx_chuggers.h"
#include "presentation/fx_trundlers.h"
#include "presentation/fx_jumpers.h"
#include "presentation/fx_rollers.h"
#include "presentation/fx_valves.h"
#include "presentation/fx_warps.h"
#include "presentation/fx_cogs.h"
#include "presentation/fx_tinsel.h"
#include "presentation/fx_attic.h"
#include "presentation/fx_yoyo.h"

void fx_init(Fx *fx, int view_w, uint32_t seed)
{
    memset(fx, 0, sizeof *fx);
    fx->view_w = view_w < MIN_SCREEN_W ? MIN_SCREEN_W : view_w;
    rng_seed(&fx->rng, seed ^ 0xf10c5eedu);

    int count = FLAKES_PER_256_PX * fx->view_w / MIN_SCREEN_W;
    count = count > FX_MAX_CALM_FLAKES ? FX_MAX_CALM_FLAKES : count;
    fx->flake_count = count;
    fx->calm_flake_count = count;
    for (int i = 0; i < count; i++) {
        fx->flakes[i] = (Flake){
            rng_float(&fx->rng, 0.0f, (float)fx->view_w),
            rng_float(&fx->rng, 0.0f, (float)SCREEN_H),
            rng_float(&fx->rng, 0.0f, 6.2831853f),
            fx_flake_layer_for(i) };
    }
    /* The flakes a storm adds are made from a stream of their own, so the calm weather is as it always was. */
    Rng storm_rng;
    rng_seed(&storm_rng, seed ^ 0x5702ba11u);
    for (int i = count; i < FX_MAX_FLAKES; i++) {
        fx->flakes[i] = (Flake){
            rng_float(&storm_rng, 0.0f, (float)fx->view_w),
            rng_float(&storm_rng, 0.0f, (float)SCREEN_H),
            rng_float(&storm_rng, 0.0f, 6.2831853f),
            fx_flake_layer_for(i) };
    }
    fx->next_star_time = rng_float(&fx->rng, 3.0f, 8.0f);
    bernie_anim_init(&fx->bernie, seed);
    bernie_anim_init(&fx->claire, seed ^ 0xc1a14e5u);          /* (her own blinks and fidgets) */
}

float fx_wind(const Fx *fx, int index)
{
    const float phase = (float)index * 2.399f;      /* each in a phase of its own */
    return SNOWMAN_WIND_MEAN +
           SNOWMAN_WIND_GUST * (0.6f * sinf(fx->time * 1.1f + phase) +
                                0.4f * sinf(fx->time * 2.9f + phase * 1.7f));
}

void fx_update(Fx *fx, const Game *game)
{
    fx->time += TICK_DT;

    /* A death, a new level, or coming into another room or stage is a cut: leave nothing hanging in mid-air. */
    if (!fx->seen || game->deaths != fx->last_deaths ||
        game->levels_completed != fx->last_levels ||
        game->room_entries != fx->last_room_entries) {
        memset(fx->particles, 0, sizeof fx->particles);
        memset(fx->last_projectile, 0, sizeof fx->last_projectile);
        memset(fx->trail_ticks, 0, sizeof fx->trail_ticks);
        memset(fx->dips, 0, sizeof fx->dips);
        fx->boom_trail_len = 0;
        fx->boom_ticks = 0;
        fx->boom_item_standing = game->boomerang_item.active;
        fx->boom_was_throwing = false;
        fx->fire_trail_len = 0;
        fx->fire_ticks = 0;
        memset(fx->snow_scarves, 0, sizeof fx->snow_scarves);
        for (int i = 0; i < MAX_CANES; i++) {
            fx->cane_standing[i] = game->canes.items[i].active;
        }
        for (int i = 0; i < MAX_PENGUINS; i++) {
            fx->penguin_state[i] = fx_penguin_state_of(&game->penguins.items[i]);
        }
        for (int i = 0; i < MAX_STUCK_ARROWS; i++) {
            fx->arrow_stuck[i] = false;             /* (what stands already is seen on the next tick) */
        }
        for (int i = 0; i < HARPOON_MAX_STEPS; i++) {
            fx->step_standing[i] = false;
        }
        fx->lasso_out = false;
        fx->was_on_ground = game->player.on_ground;
        fx->last_vy = 0.0f;
        fx->last_walk_distance = game->player.walk_distance;
        fx->last_deaths = game->deaths;
        fx->last_levels = game->levels_completed;
        fx->last_room_entries = game->room_entries;
        fx->seen = true;
    }

    if (finale_scene(&game->finale) != SCENE_LEVEL) {       /* the sleigh ride and the last words: the level's watchers are done (its last events would repeat) */
        update_particles(fx);
        fx_observe_finale(fx, game);
        return;
    }
    const bool flying = game_flying(game) || game_takeoff_aboard(game);
    fx->bernie.wind = flying ? fx_plane_wind(fx, game) : fx_wind(fx, 1000) * BERNIE_WIND_SHARE;
    fx->bernie.ripple = flying ? PLANE_SCARF_RIPPLE : BERNIE_BREEZE_RIPPLE;
    bernie_anim_update(&fx->bernie, &game->player);
    if (game->claire.present) {
        fx->claire.wind = 0.0f;
        fx->claire.ripple = 0.0f;
        bernie_anim_update(&fx->claire, &game->claire.player);
    }
    update_snowman_scarves(fx, game);
    fx_set_storm(fx, (game->params.theme == LEVEL_THEME_LAKE || game->pass.present) && !game->indoors);
    fx_set_headwind(fx, game->pass.present && !game->indoors, wind_warning(&game->pass.wind));
    update_flakes(fx);
    update_shooting_star(fx);
    update_particles(fx);
    fx_observe_player(fx, game);
    fx_observe_plane(fx, game);
    fx_observe_plane_knock(fx, game);
    fx_observe_witch(fx, game);
    fx_observe_projectiles(fx, game);
    fx_observe_debris(fx, game);
    fx_observe_canes(fx, game);
    fx_observe_boomerang(fx, game);
    fx_observe_fireball(fx, game);
    fx_observe_bow(fx, game);
    fx_observe_stables(fx, game);
    fx_observe_bats(fx, game);
    fx_observe_burrowers(fx, game);
    fx_observe_scuttlers(fx, game);
    fx_observe_troopers(fx, game);
    fx_observe_piranhas(fx, game);
    fx_observe_walruses(fx, game);
    fx_observe_geysers(fx, game);
    fx_observe_harpoon(fx, game);
    fx_observe_lava(fx, game);
    fx_observe_thin_ice(fx, game);
    fx_observe_water(fx, game);
    fx_observe_syrup(fx, game);
    fx_observe_sealions(fx, game);
    fx_observe_gulls(fx, game);
    fx_observe_grunts(fx, game);
    fx_observe_snipers(fx, game);
    fx_observe_crushers(fx, game);
    fx_observe_tank(fx, game);
    fx_observe_claire(fx, game);
    fx_observe_barney(fx, game);
    fx_observe_villagers(fx, game);
    fx_observe_hotsprings(fx, game);
    fx_observe_halls(fx, game);
    fx_observe_pass(fx, game);
    fx_observe_ward(fx, game);
    fx_observe_slide(fx, game);
    fx_observe_icicles(fx, game);
    fx_observe_fort_works(fx, game);
    fx_observe_quake(fx, game);
    fx_observe_rockfall(fx, game);
    fx_observe_constructs(fx, game);
    fx_observe_steam(fx, game);
    fx_observe_presses(fx, game);
    fx_observe_chuggers(fx, game);
    fx_observe_trundlers(fx, game);
    fx_observe_jumpers(fx, game);
    fx_observe_rollers(fx, game);
    fx_observe_valves(fx, game);
    fx_observe_warps(fx, game);
    fx_observe_cogs(fx, game);
    fx_observe_tinsel(fx, game);
    fx_observe_attic(fx, game);
    fx_observe_yoyo(fx, game);
    fx_observe_dark_hole(fx, game);
    fx_observe_finale(fx, game);
    if (game->finale.kind != FINALE_NONE) {
        fx_observe_dead(fx, game);
        fx_observe_witch_boss(fx, game);
    }
    fx_observe_birds(fx, game);
    fx_observe_frozen(fx, game);
    fx_observe_penguins(fx, game);
    fx_observe_presents(fx, game);
    fx_observe_goal(fx, game);
    fx_observe_snowmen(fx, game);
    fx_observe_coins(fx, game);
    fx_observe_stage_clear(fx, game);
    fx_observe_front_layer(fx, game);
    fx_update_money(fx, game);
}

#include "render/render.h"

#include "core/config.h"
#include "core/mathutil.h"

#include "render/draw_finale.h"
#include "render/draw_floor_break.h"
#include "render/draw_sleigh_scene.h"
#include "render/draw_boomerang.h"
#include "render/draw_cannon.h"
#include "render/draw_fire_lantern.h"
#include "render/draw_falls_peek.h"
#include "render/draw_fort_gate.h"
#include "render/draw_fireball.h"
#include "render/draw_canes.h"
#include "render/backdrop_clocktower.h"
#include "render/draw_chrono_watch.h"
#include "render/draw_chime_ring.h"
#include "render/draw_clock_doors.h"
#include "render/draw_clock_finale.h"
#include "render/draw_clock_front.h"
#include "render/draw_clock_machines.h"
#include "render/draw_clock_mice.h"
#include "render/draw_clock_props.h"
#include "render/draw_clocktower_peek.h"
#include "render/draw_hotsprings_peek.h"
#include "render/draw_cog_beetles.h"
#include "render/draw_cuckoos.h"
#include "render/draw_gargoyles.h"
#include "render/draw_watch_pulse.h"
#include "render/draw_coins.h"
#include "render/draw_countdown.h"
#include "render/draw_debris.h"
#include "render/draw_debug.h"
#include "render/draw_birds.h"
#include "render/draw_flight.h"
#include "render/draw_witch.h"
#include "render/draw_goal.h"
#include "render/backdrop_hotsprings.h"
#include "render/draw_fan.h"
#include "render/draw_geyser_toads.h"
#include "render/draw_hot_cave.h"
#include "render/draw_hot_drips.h"
#include "render/draw_hot_fog.h"
#include "render/draw_hot_front.h"
#include "render/draw_hot_geysers.h"
#include "render/draw_hot_movers.h"
#include "render/draw_hot_pools.h"
#include "render/draw_hot_props.h"
#include "render/draw_hot_rocks.h"
#include "render/draw_hot_stilts.h"
#include "render/draw_hot_vents.h"
#include "render/draw_kettle_wisps.h"
#include "render/draw_snow_monkeys.h"
#include "render/draw_steam_macaques.h"
#include "render/draw_sky_gate.h"
#include "render/draw_slide.h"
#include "render/draw_wind_streaks.h"
#include "render/draw_held_cane.h"
#include "render/draw_lava.h"
#include "render/draw_lava_spits.h"
#include "render/draw_dialog.h"
#include "render/draw_witch_meter.h"
#include "render/draw_money.h"
#include "render/draw_particles.h"
#include "render/draw_penguins.h"
#include "render/draw_bats.h"
#include "render/draw_cave_exit.h"
#include "render/draw_cave_mouth.h"
#include "render/draw_golems.h"
#include "render/draw_gremlins.h"
#include "render/draw_grunts.h"
#include "render/draw_swoopers.h"
#include "render/draw_crushers.h"
#include "render/draw_claire.h"
#include "render/draw_tank.h"
#include "render/draw_tank_meter.h"
#include "render/draw_villagers.h"
#include "render/draw_trundlers.h"
#include "render/draw_wanderers.h"
#include "render/draw_swordsmen.h"
#include "render/draw_archers.h"
#include "render/draw_jumpers.h"
#include "render/draw_chuggers.h"
#include "render/draw_belts.h"
#include "presentation/wind_down.h"
#include "render/draw_attic.h"
#include "render/draw_tinsel.h"
#include "render/draw_wall_cogs.h"
#include "render/draw_warps.h"
#include "render/draw_avalanche.h"
#include "render/draw_bell_ring.h"
#include "render/draw_bell_staff.h"
#include "render/draw_drifts.h"
#include "render/draw_icicles.h"
#include "render/draw_ledge_cracks.h"
#include "render/draw_mine_darkness.h"
#include "render/draw_mine_exit.h"
#include "render/draw_mine_glints.h"
#include "render/draw_mine_cart.h"
#include "render/draw_miners.h"
#include "render/draw_mine_lamps.h"
#include "render/draw_mine_mouth.h"
#include "render/draw_mine_opening.h"
#include "render/draw_quake.h"
#include "render/draw_miner_torch.h"
#include "render/backdrop_halls.h"
#include "render/draw_courtiers.h"
#include "render/draw_glass_sentinels.h"
#include "render/draw_halls_beams.h"
#include "render/draw_halls_chandeliers.h"
#include "render/draw_halls_doors.h"
#include "render/draw_halls_fairies.h"
#include "render/draw_halls_front.h"
#include "render/draw_halls_glasshouse.h"
#include "render/draw_halls_mirrors.h"
#include "render/draw_halls_peek.h"
#include "render/draw_halls_platforms.h"
#include "render/draw_halls_props.h"
#include "render/draw_halls_supports.h"
#include "render/draw_prism_sprites.h"
#include "render/draw_sunlight_mirror.h"
#include "render/draw_rockfall.h"
#include "render/backdrop_mine.h"
#include "render/draw_pass_fog.h"
#include "render/draw_pass_front.h"
#include "render/draw_pass_props.h"
#include "render/draw_rope_bridges.h"
#include "render/draw_sleds.h"
#include "render/draw_travelers.h"
#include "render/draw_workshop_front.h"
#include "render/draw_workshop_exit.h"
#include "render/draw_elves.h"
#include "render/draw_yoyo.h"
#include "render/draw_falls_cave.h"
#include "render/draw_falls_floes.h"
#include "render/draw_falls_props.h"
#include "render/draw_geysers.h"
#include "render/draw_piranhas.h"
#include "render/draw_troopers.h"
#include "render/draw_walruses.h"
#include "render/draw_harpoon.h"
#include "render/draw_harpoon_steps.h"
#include "render/draw_scuttlers.h"
#include "render/draw_seals.h"
#include "render/draw_snowlings.h"
#include "render/draw_kite_scouts.h"
#include "render/draw_ice_knights.h"
#include "render/draw_scarecrows.h"
#include "render/draw_crows.h"
#include "render/draw_brutes.h"
#include "render/draw_parrots.h"
#include "render/draw_cannoneers.h"
#include "render/draw_barrels.h"
#include "render/draw_bow.h"
#include "render/draw_holly_shield.h"
#include "render/draw_reins.h"
#include "render/draw_rings.h"
#include "render/draw_stables_lamps.h"
#include "render/draw_wreck_mine_exit.h"
#include "render/draw_wreck_movers.h"
#include "render/draw_wreck_props.h"
#include "render/draw_wreck_slide_way.h"
#include "render/draw_wreck_hold.h"
#include "render/draw_deckhands.h"
#include "render/draw_catapults.h"
#include "render/draw_drawbridges.h"
#include "render/draw_fort_movers.h"
#include "render/draw_fort_props.h"
#include "render/draw_portcullises.h"
#include "render/draw_pups.h"
#include "render/draw_calves.h"
#include "render/draw_movers.h"
#include "render/draw_steam.h"
#include "render/draw_presses.h"
#include "render/draw_valves.h"
#include "render/draw_rollers.h"
#include "render/draw_constructs.h"
#include "render/draw_foot_snow.h"
#include "render/draw_snipers.h"
#include "render/draw_gulls.h"
#include "render/draw_sealions.h"
#include "render/draw_syrup.h"
#include "render/draw_water.h"
#include "render/draw_burrowers.h"
#include "render/draw_worms.h"
#include "render/draw_player.h"
#include "render/draw_present_glows.h"
#include "render/draw_room.h"
#include "render/draw_projectiles.h"
#include "render/draw_shadow.h"
#include "render/draw_shooting_star.h"
#include "render/draw_side_walls.h"
#include "render/draw_snowfall.h"
#include "render/draw_snowman.h"
#include "render/draw_thin_cracks.h"
#include "render/draw_tiles.h"
#include "render/draw_trees.h"
#include "render/draw_util.h"
#include "world/game_flight.h"
#include "world/game_lanterns.h"
#include "world/game_slide.h"
#include "world/game_sledge_off.h"
#include "world/game_takeoff.h"
#include "world/plane.h"

void render_sky(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fx *fx,
                int camera_px)
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    backdrop_draw(renderer, &sheet->backdrop, &sheet->lighting, camera_px,
                  fx->time);
    /*
     * The vignette is part of the scenery, so it goes here, under the action.
     * Its dither is fixed to the screen: drawn over Bernie it would sit on his
     * face as a grid of dark spots wherever he stands near an edge.
     */
    lighting_vignette(renderer, &sheet->lighting);
    draw_shooting_star(renderer, &fx->shooting_star);
    draw_snowfall(renderer, fx, camera_px, SNOW_BEHIND);
}

/* The cave's backdrop: no sky, no snow, only rock and the glow of the lava, under the same vignette. */
static void render_cave_wall(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fx *fx, int camera_px)
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    backdrop_cave_draw(renderer, &sheet->cave_backdrop, &sheet->lighting, camera_px, fx->time);
    lighting_vignette(renderer, &sheet->lighting);
}

/* The lake's backdrop: a sunny day, under the same vignette (the storm's snow is drawn in front of it like the forest's). */
static void render_lake_day(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fx *fx, int camera_px)
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    backdrop_lake_draw(renderer, &sheet->lake_backdrop, &sheet->lighting, camera_px, fx->time);
    lighting_vignette(renderer, &sheet->lighting);
    draw_snowfall(renderer, fx, camera_px, SNOW_BEHIND);
}

/* Arctic Falls' backdrop: the polar sky, the falls and the ice, under the same vignette; the snow is drawn in front of it like the forest's. */
static void render_falls_polar(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fx *fx, int camera_px)
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    backdrop_falls_draw(renderer, &sheet->falls_backdrop, &sheet->lighting, camera_px, fx->time);
    lighting_vignette(renderer, &sheet->lighting);
    draw_snowfall(renderer, fx, camera_px, SNOW_BEHIND);
}

/* The Snow Queen's Halls: the palace behind, then the mirrors on its wall. What stands before the mirrors is painted first onto the reflection sheet, which the floor shows too. */
static void render_halls_wall(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const Fx *fx, int camera_px)
{
    const int view_w = sheet->view_w, origin_x = -camera_px;
    const float time = fx->time;
    if (halls_capture_begin(renderer, sheet)) {
        draw_tiles(renderer, sheet, fx, &game->map, origin_x, view_w, time, game->params.theme);
        draw_halls_props(renderer, sheet, game, origin_x, view_w, time);
        draw_halls_platforms(renderer, sheet, game, origin_x, view_w, time);
        draw_halls_fairies(renderer, sheet, game, origin_x, view_w, time);
        draw_courtiers(renderer, sheet, game, origin_x, view_w);
        draw_glass_sentinels(renderer, sheet, game, origin_x, view_w);
        draw_prism_sprites(renderer, sheet, game, origin_x, view_w);
        draw_claire(renderer, sheet, game, &fx->claire, origin_x);
        draw_player(renderer, sheet, &game->player, &fx->bernie, origin_x);
        draw_held_sunlight_mirror(renderer, sheet, game, origin_x, time);
        halls_capture_end(renderer);
    }
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    backdrop_halls_draw(renderer, &sheet->halls_backdrop, &sheet->lighting, camera_px, time);
    lighting_vignette(renderer, &sheet->lighting);
    draw_halls_glasshouse(renderer, game, origin_x, view_w, time);
    draw_halls_supports(renderer, game, origin_x, view_w, true);       /* nothing of the palace hangs in the air: the chains end behind the mirrors' frames... */
    draw_halls_mirrors(renderer, sheet, game, origin_x, view_w, time);
    draw_halls_supports(renderer, game, origin_x, view_w, false);      /* ...and the pillars stand before the glass, under the ledges they hold */
    draw_halls_doors(renderer, sheet, game, origin_x, view_w, time);
}

/* Aurora Ridge: nothing but sky, the finish gate, the plane with Bernie in it and the air round it (no ground, no snow, no tiles). */
static void render_flight(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const Fx *fx)
{
    const int camera_px = to_pixel(game->camera.x);
    const int origin_x = -camera_px;
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    backdrop_sky_draw(renderer, &sheet->sky_backdrop, &sheet->lighting, camera_px, fx->time);
    lighting_vignette(renderer, &sheet->lighting);
    if (game->has_goal) {
        draw_sky_gate(renderer, game, origin_x, fx->time);
    }
    draw_wind_streaks(renderer, sheet->view_w, plane_throttle(&game->plane), fx->time);
    draw_flight(renderer, sheet, game, fx, origin_x, fx->time);
    draw_birds(renderer, sheet, game, origin_x, sheet->view_w);                      /* in front of the plane: they come down on it */
    draw_particles(renderer, sheet, fx, origin_x);
    backdrop_sky_draw_front(renderer, &sheet->sky_backdrop, camera_px, fx->time);     /* the nearest clouds pass over all of it */
    draw_witch(renderer, &game->witch);                                              /* and she passes over all of it, clouds too: she is nearest */
}

/* The village's golden hour, going down toward the foundry: how far along the level the camera is sets the dusk, and the foundry rises over the horizon at the end. */
static void render_village_day(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fx *fx, const Game *game, int camera_px)
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    const int last = game->map.cols * TILE_SIZE - sheet->view_w;                 /* the camera's furthest */
    const int along = last > 0 ? clampi(camera_px, 0, last) * 100 / last : 0;     /* 0..100 */
    const int dusk = clampi((along - VILLAGE_DUSK_FROM_PERCENT) * 100 / (100 - VILLAGE_DUSK_FROM_PERCENT), 0, 100);
    backdrop_village_draw(renderer, &sheet->village_backdrop, &sheet->lighting, camera_px, fx->time, dusk,
                          (last - camera_px) * VILLAGE_FOUNDRY_PARALLAX_PERCENT / 100);
    lighting_vignette(renderer, &sheet->lighting);
}

/* The toy factory at night, warming toward the boiler hall: how far along the level the camera is sets the heat. */
static void render_fort_twilight(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fx *fx, int camera_px)
{
    backdrop_fort_draw(renderer, &sheet->fort_backdrop, &sheet->lighting, camera_px, fx->time);
}

static void render_wreck_dawn(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fx *fx, int camera_px)
{
    backdrop_wreck_draw(renderer, &sheet->wreck_backdrop, &sheet->lighting, camera_px, fx->time);
}

/* The stables at midnight: the valley, the barns with their windows lit, the posts and lanterns near. */
static void render_stables_night(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fx *fx, int camera_px)
{
    backdrop_stables_draw(renderer, &sheet->stables_backdrop, &sheet->lighting, camera_px, fx->time);
}

static void render_pass_night(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fx *fx, int camera_px)
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    backdrop_pass_draw(renderer, &sheet->pass_backdrop, &sheet->lighting, camera_px, fx->time);
    lighting_vignette(renderer, &sheet->lighting);
    draw_snowfall(renderer, fx, camera_px, SNOW_BEHIND);
}

/* The mine: the black of a cavern with the dim shapes of timber, rails and rock in it; the darkness over it all is drawn last. */
static void render_mine_cavern(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fx *fx, int camera_px)
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    backdrop_mine_draw(renderer, &sheet->mine_backdrop, camera_px, fx->time);
}

static void render_workshop_hall(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fx *fx, const Game *game, int camera_px)
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    const int boiler = game->workshop.layout.boiler_first * TILE_SIZE;
    const int heat = boiler > 0 ? clampi(camera_px, 0, boiler) * 100 / boiler : 0;
    backdrop_workshop_draw(renderer, &sheet->workshop_backdrop, &sheet->lighting, camera_px, workshop_motion_time(game, fx->time), heat, workshop_wind(game));
    lighting_vignette(renderer, &sheet->lighting);
}

/* The Hot Springs: the rosy sunset over the valley, a little snow still falling far off. */
static void render_hotsprings_valley(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fx *fx, int camera_px)
{
    backdrop_hotsprings_draw(renderer, &sheet->hotsprings_backdrop, &sheet->lighting, camera_px, fx->time);
    draw_snowfall(renderer, fx, camera_px, SNOW_BEHIND);
}

void render_world(SDL_Renderer *renderer, const SpriteSheet *sheet,
                  const Game *game, const Fx *fx)
{
    const int view_w = sheet->view_w;
    const int camera_px = to_pixel(game->camera.x);
    const int origin_x = -camera_px;
    const float time = fx->time;

    if (draw_finale_screen(renderer, sheet, game, time)) {
        if (finale_scene(&game->finale) == SCENE_SLEIGH) {
            draw_particles(renderer, sheet, fx, 0);  /* (the throws and the landings, in screen pixels) */
        }
        return;                                      /* the sleigh ride and the last words: whole screens of their own */
    }
    if (game_flying(game)) {
        render_flight(renderer, sheet, game, fx);
        return;
    }
    if (game_sliding(game)) {
        draw_slide(renderer, sheet, game, fx);       /* Glacier Slide: the mountain, the sledge, no tiles */
        return;
    }

    if (game->indoors) {
        /* Indoors: the room is the scenery (and the furniture), so no sky, no snow, no tiles. */
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        draw_room(renderer, sheet, game->room, camera_px, time);
        if (!fx->front_over_him) {
            draw_room_front(renderer, sheet, game->room, camera_px);       /* on the floor: the banisters are behind him */
        }
        lighting_vignette(renderer, &sheet->lighting);
    } else if (game->params.theme == LEVEL_THEME_CAVE) {
        render_cave_wall(renderer, sheet, fx, camera_px);
        if (game->has_goal) {
            draw_cave_exit(renderer, sheet, game, origin_x, camera_px, time);      /* the day outside, at the end: a peek at the next stage */
        }
    } else if (game->finale.kind != FINALE_NONE) {
        draw_finale_wall(renderer, game, camera_px, view_w, time);        /* the catacombs' old stone, the cemetery's night */
    } else if (game->halls.present) {
        render_halls_wall(renderer, sheet, game, fx, camera_px);
    } else if (game->params.theme == LEVEL_THEME_LAKE) {
        render_lake_day(renderer, sheet, fx, camera_px);
    } else if (game->hotsprings.present) {
        render_hotsprings_valley(renderer, sheet, fx, camera_px);
    } else if (game->falls.present) {
        render_falls_polar(renderer, sheet, fx, camera_px);
    } else if (game->clocktower.present) {
        backdrop_clocktower_draw(renderer, &sheet->clock_backdrop, &sheet->lighting, camera_px, fx->time);
        lighting_vignette(renderer, &sheet->lighting);
    } else if (game->params.theme == LEVEL_THEME_VILLAGE) {
        render_village_day(renderer, sheet, fx, game, camera_px);
    } else if (game->params.theme == LEVEL_THEME_PASS) {
        render_pass_night(renderer, sheet, fx, camera_px);
        draw_pass_fog(renderer, game, camera_px, sheet->view_w, fx->time);       /* the banks of mist, under the tiles and everything that matters */
    } else if (game->wreck.present) {
        render_wreck_dawn(renderer, sheet, fx, camera_px);
    } else if (game->fort.present) {
        render_fort_twilight(renderer, sheet, fx, camera_px);
    } else if (game->stables.present) {
        render_stables_night(renderer, sheet, fx, camera_px);
    } else if (game->params.theme == LEVEL_THEME_MINE) {
        render_mine_cavern(renderer, sheet, fx, camera_px);
        draw_mine_opening(renderer, sheet, game, origin_x, camera_px, time);      /* the way out at the end: the day outside, a peek at the stage to come */
    } else if (game->params.theme == LEVEL_THEME_WORKSHOP) {
        render_workshop_hall(renderer, sheet, fx, game, camera_px);
    } else {
        render_sky(renderer, sheet, fx, camera_px);
    }

    if (camera_px < 0 && !game->indoors) {            /* a room narrower than the screen has black beside it, not brick */
        draw_side_walls(renderer, sheet, &game->map, origin_x);
    }
    if (game->has_goal) {
        draw_mine_cage(renderer, game, origin_x, time);                          /* (Abandoned Mine: the lift cage round the pole) */
        draw_goal(renderer, sheet, game, origin_x, time);
        if (game->params.theme == LEVEL_THEME_FOREST && !game->indoors) {
            /* The way on: the mouth of the Ember Caverns, past the pole (scenery only). */
            draw_cave_mouth(renderer, sheet, game, origin_x, view_w, time);
        }
        if (game->params.theme == LEVEL_THEME_PASS && !game->indoors) {
            /* The way on: the mouth of the Abandoned Mine, past the pass's pole (scenery only; the user, 2026-12-18: "hook this stage to the end of Blizzard Pass"). */
            draw_mine_mouth(renderer, sheet, game, origin_x, view_w, time);
        }
        if (game->stables.present && !game->indoors) {
            /* The way on: the Snow Fort's gatehouse, past the stables' pole (scenery only; the user, 2026-12-20: "a little peek of the fort at the very end of the last stage"). */
            draw_fort_gate(renderer, sheet, game, origin_x, view_w, time);
        }
        if (game->fort.present && !game->indoors) {
            /* The way on: a glimpse of Arctic Falls on the keep's roof, past the fort's pole (scenery only; the user, 2026-12-21: "at the very end... as a glimpse of Arctic Falls"). */
            draw_falls_peek(renderer, sheet, game, origin_x, view_w, time);
        }
        if (game->falls.present && !game->indoors) {
            /* The way on: the great Clocktower itself, past the falls' pole (scenery only). */
            draw_clocktower_peek(renderer, sheet, origin_x + (game->goal_col + CLOCKTOWER_PEEK_COLS_AFTER_POLE) * TILE_SIZE, game->goal_row * TILE_SIZE, time);
        }
        if (game->clocktower.present && !game->indoors) {
            /* The way on: the Hot Springs' steaming pool, past the tower's pole (scenery only). */
            draw_hotsprings_peek(renderer, sheet, origin_x + (game->goal_col + 1) * TILE_SIZE, game->goal_row * TILE_SIZE, time);
        }
        if (game->hotsprings.present && !game->indoors) {
            /* The way on: the Snow Queen's doors, past the lookout's pole (scenery only). */
            draw_halls_peek(renderer, sheet, origin_x + (game->goal_col + 1) * TILE_SIZE, game->goal_row * TILE_SIZE, time);
        }
        if (game->wreck.present && !game->indoors) {
            /* The way on: the foot of Glacier Slide, past the wreck's pole (the user, 2026-12-19: "hook this up to the tail of the last stage"; the sledge they ride off on). */
            draw_wreck_slide_way(renderer, sheet, game, fx, origin_x, view_w, time);
        }
    }
    draw_present_glows(renderer, sheet, fx, &game->map, origin_x, view_w);
    draw_trees(renderer, sheet, &game->map, &game->trees, origin_x, view_w, false, game->params.theme);
    if (!game->indoors) {
        if (game->params.theme == LEVEL_THEME_WORKSHOP) {
            draw_attic_back(renderer, sheet, game, origin_x, view_w, time);                   /* the hidden loft's wall, under the tiles (the gift boxes are tiles) */
        }
        if (game->clocktower.present) {
            draw_clock_supports(renderer, game, origin_x, view_w);                        /* posts and hangers, behind the floor */
            draw_clock_door_posts(renderer, game, origin_x, view_w);                      /* the wooden post under each cuckoo clock */
        }
        draw_wreck_hold(renderer, sheet, game, origin_x, view_w);                                  /* the hold is black inside: under the tiles */
        draw_falls_cave_back(renderer, game, origin_x, view_w, time);                              /* ...and so is the Falls Cave */
        if (game->hotsprings.present) {
            draw_hot_cave_back(renderer, sheet, game, origin_x, view_w, time);                     /* inside the rock of the cave spring: under the tiles */
            draw_hot_stilts(renderer, game, origin_x, view_w);                                     /* the posts under the decks: the tiles and the pools cover their feet */
        }
        draw_tiles(renderer, sheet, fx, &game->map, origin_x, view_w, time, game->params.theme);
        if (game->hotsprings.present) {
            draw_hot_pools(renderer, game, origin_x, view_w, time);                                /* the scalding water in the gaps */
            draw_hot_props(renderer, sheet, game, origin_x, view_w, time);                         /* bathhouse, pines, lanterns, buckets: all behind him */
            draw_hot_rocks(renderer, game, origin_x, view_w);
            draw_hot_vents(renderer, game, origin_x, view_w);
            draw_hot_geysers(renderer, game, origin_x, view_w, time);
            draw_hot_movers(renderer, game, origin_x, view_w, time);
            draw_hot_drips(renderer, game, origin_x, view_w, time);
        }
        if (game->params.theme == LEVEL_THEME_LAKE || game->wreck.present || game->fort.present || game->falls.present) {
            draw_thin_cracks(renderer, game, origin_x, view_w, time);
        }
        draw_falls_cave_door(renderer, game, origin_x, view_w, time);
        draw_harpoon_steps(renderer, sheet, game, origin_x, view_w, time);
        if (game->fort.present) {
            draw_fort_props(renderer, sheet, game, origin_x, view_w, time);                      /* the scenery: ground detail, standards, lamp posts (behind him) */
            draw_icicle_field(renderer, &game->fort.icicles, origin_x, view_w);                  /* the maze's icicles: they shake, fall and shove him */
            draw_drawbridges(renderer, sheet, game, origin_x, view_w, time);
            draw_portcullises(renderer, sheet, game, origin_x, view_w, time);
            draw_catapults(renderer, sheet, game, origin_x, view_w, time);
        }
        if (game->halls.present) {
            draw_halls_floor_reflection(renderer, sheet, game, origin_x, view_w, time);             /* the polish gives back what stands on it */
            draw_halls_platforms(renderer, sheet, game, origin_x, view_w, time);
            draw_halls_chandeliers(renderer, sheet, game, origin_x, view_w, time);
            draw_halls_props(renderer, sheet, game, origin_x, view_w, time);
            draw_halls_fairies(renderer, sheet, game, origin_x, view_w, time);
            draw_halls_beams(renderer, sheet, game, origin_x, view_w, time);
        }
        if (game->falls.present) {
            draw_falls_props(renderer, sheet, game, origin_x, view_w, time);                        /* the camp's huts and racks, standing on the floor line */
            draw_falls_floes(renderer, sheet, game, origin_x, view_w, time);                       /* the floes he rides over the water gaps */
            draw_icicle_field(renderer, &game->falls.icicles, origin_x, view_w);                   /* the ice that falls on a rhythm */
        }
        if (game->wreck.present) {
            draw_wreck_mine_exit(renderer, sheet, game, origin_x, view_w, time);                   /* where he has come from: the mine's mouth at the far left */
            draw_icicle_field(renderer, &game->wreck.icicles, origin_x, view_w);                  /* the stalactites under the yardarms: they shake, fall and shove him, so they are seen */
            draw_wreck_movers(renderer, sheet, game, origin_x, view_w, time);                    /* the hoists and booms he rides: they were never painted, and he stood on nothing */
            draw_wreck_props(renderer, sheet, game, origin_x, view_w, time, false);
        }
        if (game->clocktower.present) {
            draw_clock_machines(renderer, sheet, game, origin_x, view_w);                  /* gears, pendulums, platforms, hands */
            draw_clock_doors(renderer, sheet, game, origin_x, view_w);                           /* the sentries' little doors, on the wall */
            draw_clock_props(renderer, sheet, game, origin_x, view_w, time);
        }
        if (game->pass.present) {
            draw_pass_props(renderer, sheet, game, origin_x, view_w, time);
            draw_sleds(renderer, sheet, game, origin_x, view_w);
            draw_rope_bridges(renderer, sheet, game, origin_x, view_w, time);
            draw_ledge_cracks(renderer, game, origin_x, view_w, time);
            draw_icicles(renderer, sheet, game, origin_x, view_w);
            draw_pass_exit(renderer, game, origin_x);
        }
        if (game->params.theme == LEVEL_THEME_WORKSHOP) {
            draw_workshop_exit_windows(renderer, sheet, game, origin_x, view_w, time);
            draw_belts(renderer, sheet, game, origin_x, view_w, workshop_motion_time(game, time));
            draw_presses(renderer, sheet, game, origin_x, view_w, time);
            draw_steam(renderer, sheet, game, origin_x, view_w, time);
            draw_valves(renderer, sheet, game, origin_x, view_w, time);
            draw_movers(renderer, sheet, game, origin_x, view_w, time);
            draw_wall_cogs(renderer, sheet, game, origin_x, view_w, workshop_motion_time(game, time));
            draw_warps(renderer, sheet, game, origin_x, view_w, time);
            draw_attic_hatch(renderer, game, origin_x, view_w);
        }
    }
    draw_floor_break(renderer, game, camera_px);                            /* (the Halls' floor giving way) */
    if (game->finale.kind != FINALE_NONE) {
        draw_finale_actors(renderer, game, camera_px, view_w, time);        /* Santa and his cage, the dead, the Witch: behind the children */
    }
    draw_snowmen(renderer, sheet, fx, &game->snowmen, origin_x, view_w);
    draw_watch_pulse(renderer, game, origin_x);              /* the watch's pulse (he may carry it on): under him and the creatures, over the scenery */
    draw_bell_calm(renderer, game, origin_x, view_w, time);              /* the staff's bubble, in any stage: under him and the creatures (its dither is fixed to the screen), over the scenery */
    const bool down = game_player_down(game);      /* fallen: out of the game */
    const bool aboard = game_takeoff_aboard(game); /* the lake's plane is taking him away: he is in it, and the plane is the flying one */
    const bool rides_off = game_sledge_off_aboard(game);   /* the wreck's sledge has them: they are painted on it (draw_wreck_slide_way), not on their own */
    if (!down && !aboard && !rides_off) {
        draw_player_shadow(renderer, sheet, game, origin_x);
    }
    draw_penguins(renderer, sheet, game, fx, origin_x, view_w);
    draw_worms(renderer, sheet, game, fx, origin_x, view_w);
    draw_burrowers(renderer, sheet, game, origin_x, view_w);
    draw_grunts(renderer, sheet, game, origin_x, view_w);
    if (game->mine.present) {
        draw_mine_rails(renderer, game, origin_x, view_w);
        draw_mine_lamps(renderer, game, origin_x, view_w, time);                 /* the lamps on their chains, behind everything that moves */
        draw_gremlins(renderer, sheet, game, origin_x, view_w);
        draw_golems(renderer, sheet, game, origin_x, view_w, time);
        draw_swoopers(renderer, sheet, game, origin_x, view_w);
        draw_rockfall(renderer, game, origin_x, view_w, time);
    }
    draw_snipers(renderer, sheet, game, origin_x, view_w);
    draw_foot_snow(renderer, sheet, game, origin_x, view_w, !down && !aboard && !rides_off);      /* no feet showing under what stands on the floor in front of them */
    draw_constructs(renderer, sheet, game, origin_x, view_w);
    if (game->params.theme == LEVEL_THEME_WORKSHOP) {
        draw_elves(renderer, sheet, game, origin_x, view_w, time);
    } else if (game->mine.present) {
        draw_miners(renderer, sheet, game, origin_x, view_w, time);
    } else if (game->pass.present) {
        draw_travelers(renderer, sheet, game, origin_x, view_w, time);
    } else if (game->wreck.present) {
        draw_deckhands(renderer, sheet, game, origin_x, view_w, time);
    } else if (game->fort.present) {
        draw_pups(renderer, sheet, game, origin_x, view_w, time);
    } else if (game->stables.present) {
        draw_calves(renderer, sheet, game, origin_x, view_w, time);
    } else if (game->hotsprings.present) {
        draw_snow_monkeys(renderer, sheet, game, origin_x, view_w, time);
        draw_hot_cave_front(renderer, game, origin_x, view_w, time);                               /* the steam curtain and the bamboo gate, over the captives behind them */
    } else if (game->falls.present) {
        draw_seals(renderer, sheet, game, origin_x, view_w, time);
    } else if (game->clocktower.present) {
        draw_clock_mice(renderer, sheet, game, origin_x, view_w, time);
    } else if (game->halls.present) {
        draw_halls_captives(renderer, sheet, game, origin_x, view_w, time);
    } else {
        draw_villagers(renderer, sheet, game, origin_x, view_w, time);
    }
    if (game->clocktower.present) {
        draw_cog_beetles(renderer, sheet, game, origin_x, view_w);
        draw_cuckoos(renderer, sheet, game, origin_x, view_w);
        draw_gargoyles(renderer, sheet, game, origin_x, view_w);
        draw_chime_rings(renderer, sheet, game, origin_x, view_w);
    }
    draw_crushers(renderer, sheet, game, origin_x, view_w);
    draw_trundlers(renderer, sheet, game, origin_x, view_w);
    draw_rollers(renderer, sheet, game, origin_x, view_w, time);
    draw_jumpers(renderer, sheet, game, origin_x, view_w);
    draw_chuggers(renderer, sheet, game, origin_x, view_w);
    if (game->pass.present) {
        draw_wanderers(renderer, sheet, game, origin_x, view_w);
        draw_swordsmen(renderer, sheet, game, origin_x, view_w);
        draw_archers(renderer, sheet, game, origin_x, view_w);
    }
    if (game->stables.present) {
        draw_rings(renderer, sheet, game, origin_x, view_w, time);
        draw_scarecrows(renderer, sheet, game, origin_x, view_w);
        draw_brutes(renderer, sheet, game, origin_x, view_w);
        draw_crows(renderer, sheet, game, origin_x, view_w);
    }
    if (game->falls.present) {
        draw_troopers(renderer, sheet, game, origin_x, view_w);
        draw_walruses(renderer, sheet, game, origin_x, view_w);
        draw_geysers(renderer, sheet, game, origin_x, view_w, time);
    }
    if (game->hotsprings.present) {
        draw_steam_macaques(renderer, sheet, game, origin_x, view_w);
        draw_geyser_toads(renderer, sheet, game, origin_x, view_w);
        draw_geyser_toad_water(renderer, game, origin_x, view_w, time);
        draw_kettle_wisps(renderer, sheet, game, origin_x, view_w);
    }
    if (game->wreck.present) {
        draw_scuttlers(renderer, sheet, game, origin_x, view_w);
        draw_cannoneers(renderer, sheet, game, origin_x, view_w);
        draw_parrots(renderer, sheet, game, origin_x, view_w);
    }
    if (game->fort.present) {
        draw_snowlings(renderer, sheet, game, origin_x, view_w);
        draw_ice_knights(renderer, sheet, game, origin_x, view_w);
        draw_kite_scouts(renderer, sheet, game, origin_x, view_w);
    }
    if (game->halls.present) {
        draw_courtiers(renderer, sheet, game, origin_x, view_w);
        draw_glass_sentinels(renderer, sheet, game, origin_x, view_w);
        draw_prism_sprites(renderer, sheet, game, origin_x, view_w);
    }
    draw_tank(renderer, sheet, game, origin_x, view_w, time);
    draw_bats(renderer, sheet, game, origin_x, view_w);
    draw_sealions(renderer, sheet, game, origin_x, view_w, time);
    draw_projectiles(renderer, sheet, &game->projectiles, origin_x);
    draw_projectiles(renderer, sheet, &game->foe_balls, origin_x);
    /* Just shoved, he blinks (and cannot be shoved again until it stops). */
    const bool blink = down ||
                       (((int)(game->player.invulnerable_timer * 16.0f) & 1) != 0 &&
                        game->player.invulnerable_timer > 0.0f);
    const int ride = game->player.on_ground
        ? to_pixel(fx_support_lift(fx, &game->map,
                                   body_rect(&game->player.body))) : 0;
    if (game->mine.present) {
        draw_mine_cart_back(renderer, game, MINE_RIDER_CLAIRE, origin_x, time);       /* the cart his sister rides, behind her... */
    }
    if (!rides_off) {
        draw_claire(renderer, sheet, game, &fx->claire, origin_x);      /* his sister, behind him */
    }
    if (game->mine.present) {
        draw_mine_cart_front(renderer, sheet, game, MINE_RIDER_CLAIRE, origin_x, time);       /* ...and in front of her */
        draw_mine_cart_back(renderer, game, MINE_RIDER_BERNIE, origin_x, time);       /* the cart he rides: its inside behind him... */
    }
    if (aboard) {
        draw_flight(renderer, sheet, game, fx, origin_x, time);
    } else if (!blink && !rides_off) {
        lift_begin(renderer, ride, view_w);
        draw_held_cane(renderer, sheet, &game->player, &fx->bernie, origin_x, true);
        draw_player(renderer, sheet, &game->player, &fx->bernie, origin_x);
        lift_end(renderer, ride);
    }
    if (game->mine.present) {
        draw_mine_cart_front(renderer, sheet, game, MINE_RIDER_BERNIE, origin_x, time);    /* ...and its front plate and headlamp in front of him */
    }
    draw_gulls(renderer, sheet, game, origin_x, view_w);        /* in front of him: they come down on his head */
    if (game->params.theme == LEVEL_THEME_CAVE && !game->indoors) {
        draw_lava_spits(renderer, sheet, &game->lava_spits, origin_x, time);
        /* In front of him, so he is seen to go under it (and what falls in with him). */
        draw_lava(renderer, sheet, &game->map, origin_x, view_w, time);
    }
    if (game->wreck.present && !game->indoors) {
        draw_barrels(renderer, sheet, game, origin_x, view_w, time);             /* the cargo rolls over the planks in front of the props */
        draw_wreck_props(renderer, sheet, game, origin_x, view_w, time, true);   /* the flag and the bell: in front of him */
    }
    if ((game->params.theme == LEVEL_THEME_LAKE || game->wreck.present || game->fort.present || game->falls.present) && !game->indoors) {
        /* In front of him, so he is seen to go under it (and what falls in with him). */
        draw_water(renderer, sheet, &game->map, origin_x, view_w, time);
        draw_piranhas(renderer, sheet, game, origin_x, view_w);
    }
    if (game->fort.present && !game->indoors) {
        draw_fort_movers(renderer, sheet, game, origin_x, view_w, time);        /* the sliding blocks he rides, floating ON the moat's water (the water is in front of him, not of them) */
    }
    if (game->params.theme == LEVEL_THEME_VILLAGE && !game->indoors) {
        draw_syrup(renderer, sheet, &game->map, origin_x, view_w, time);     /* in front of him, so he is seen to go under it */
    }
    if (game->params.theme == LEVEL_THEME_WORKSHOP && !game->indoors) {
        draw_steam_jets(renderer, sheet, game, origin_x, view_w, time);      /* in front of him: he is seen to stand in the steam */
        draw_tinsel(renderer, sheet, game, origin_x, view_w, time);          /* ...and in the tinsel he is tangled in */
    }
    if (game->pass.present && !game->indoors) {
        draw_drifts(renderer, sheet, game, origin_x, view_w, time);          /* in front of him: he is seen to wade through them */
        draw_avalanche(renderer, sheet, game, origin_x, view_w);
    }
    draw_bell_ring(renderer, sheet, game, origin_x, time);                   /* (the staff goes on to later stages; nothing unless it has rung) */
    draw_debris(renderer, sheet, &game->debris, fx, origin_x, game->params.theme);
    draw_coins(renderer, sheet, game, fx, origin_x, view_w);
    /* The blade in his hand cuts through the pieces it has just made. */
    if (!blink && !aboard && !rides_off) {
        lift_begin(renderer, ride, view_w);
        draw_held_cane(renderer, sheet, &game->player, &fx->bernie, origin_x, false);
        /* Always in front: of him, and of any cane drawn just before it. */
        draw_held_boomerang(renderer, sheet, &game->player, &fx->bernie, origin_x,
                            time);
        draw_held_fire_lantern(renderer, sheet, &game->player, origin_x, time);
        draw_held_cannon(renderer, sheet, &game->player, origin_x, time);
        draw_yoyo(renderer, sheet, game, origin_x, time);
        draw_held_bell(renderer, sheet, &game->player, origin_x, time);
        draw_held_bow(renderer, sheet, &game->player, origin_x, time);
        draw_held_harpoon(renderer, sheet, game, origin_x, time);
        draw_held_shield(renderer, sheet, &game->player, origin_x, time);
        draw_held_chrono_watch(renderer, sheet, &game->player, origin_x);
        draw_held_reins(renderer, sheet, &game->player, origin_x, time, (game->fireball.kind == FIREBALL_LASSO && fireball_present(&game->fireball)) || game->player.swinging);
        draw_held_torch(renderer, sheet, &game->player, origin_x, time);
        draw_held_fan(renderer, sheet, game, origin_x, time);
        draw_held_sunlight_mirror(renderer, sheet, game, origin_x, time);
        lift_end(renderer, ride);
    }
    /* In the air it is in front of him, and of the pieces it has made. */
    draw_boomerang_flight(renderer, sheet, game, fx, origin_x);
    draw_fireball(renderer, sheet, game, fx, origin_x, time);
    /* A cane planted in the snow is in front of him and of the one in his hand. */
    draw_canes(renderer, sheet, &game->canes, origin_x, view_w, time);
    draw_boomerang_item(renderer, sheet, &game->boomerang_item, origin_x, view_w, time);
    for (int i = 0; i < GAME_LANTERNS; i++) {                                                     /* the stage's own item, and one he brought and lost here */
        const FireLanternPickup *item = game_lantern_place(game, i);
        draw_fire_lantern_item(renderer, sheet, item, origin_x, view_w, time);
        draw_cannon_item(renderer, sheet, item, origin_x, view_w, time);
        draw_yoyo_item(renderer, sheet, item, origin_x, view_w, time);
        draw_bell_item(renderer, sheet, item, origin_x, view_w, time);
        draw_bow_item(renderer, sheet, item, origin_x, view_w, time);
        draw_harpoon_item(renderer, sheet, item, origin_x, view_w, time);
        draw_shield_item(renderer, sheet, item, origin_x, view_w, time);
        draw_reins_item(renderer, sheet, item, origin_x, view_w, time);
        draw_torch_item(renderer, sheet, item, origin_x, view_w, time);
        draw_chrono_watch_item(renderer, sheet, item, origin_x, view_w, time);
        draw_fan_item(renderer, sheet, item, origin_x, view_w, time);
    }
    if (game->hotsprings.present) {
        /* The weather of the springs, over everything that stands in it: the creatures' steam, the vents, the fog banks, and the fan's gust cutting through them. */
        draw_steam_macaque_curls(renderer, game, origin_x, view_w, time);
        draw_kettle_wisp_steam(renderer, game, origin_x, view_w, time);
        draw_hot_vent_steam(renderer, game, origin_x, view_w, time);
        draw_hot_fog(renderer, game, origin_x, view_w, time);
    }
    draw_hot_finish(renderer, sheet, game, origin_x, view_w, time);                              /* the lookout's reward, once the pole is his */
    draw_fan_gust(renderer, game, origin_x, time);                                               /* (the fan goes on to later stages: its gust is drawn in any) */
    for (int i = 0; i < GAME_LANTERNS; i++) {
        draw_sunlight_mirror_item(renderer, sheet, game_lantern_place(game, i), origin_x, view_w, time);
    }
    /*
     * Trees in front go over everything of his, the cane in his hand and the
     * pieces his blows make included: all of it is behind the tree with him.
     */
    draw_trees(renderer, sheet, &game->map, &game->trees, origin_x, view_w, true, game->params.theme);
    draw_stables_lamps(renderer, sheet, game, origin_x, view_w);                      /* the stable's lamp posts: in front of everything of his, on the floor */
    if (game->indoors && fx->front_over_him) {
        draw_room_front(renderer, sheet, game->room, camera_px);           /* up on the stairs: over him */
    }
    draw_particles(renderer, sheet, fx, origin_x);
    if (game->has_goal) {
        draw_goal_glow(renderer, sheet, game, origin_x, time);
    }

    if (game->finale.kind != FINALE_NONE) {
        draw_finale_front(renderer, game, camera_px, view_w, time);        /* her shots, the sleigh's near side, the dark and the fog */
    }
    if (game->mine.present && !game->indoors) {
        draw_mine_darkness(renderer, game, camera_px, view_w, time);         /* over everything of the world... */
        draw_mine_glints(renderer, game, origin_x, view_w, time);            /* ...but for the little that the dark does not hide */
        draw_mine_lamp_bloom(renderer, sheet, game, origin_x, view_w, time); /* and the amber bloom of the flames over it */
        draw_mine_daylight(renderer, game, origin_x, view_w, time);          /* and, at the end, the pale light of the surface */
    }
    if (!game->indoors && game->params.theme != LEVEL_THEME_CAVE && game->params.theme != LEVEL_THEME_WORKSHOP && game->params.theme != LEVEL_THEME_MINE && !game->clocktower.present && !game->hotsprings.present && game->finale.kind == FINALE_NONE) {       /* no snow falls in a cave, in the toy factory or in a mine */
        draw_snowfall(renderer, fx, camera_px, SNOW_IN_FRONT);
    }
    if (game->hotsprings.present) {
        draw_hot_front(renderer, sheet, camera_px, view_w, time);                                  /* wisps, droplets, melting flakes and dark silhouettes, nearest of all */
    }
    if (game->halls.present && !game->indoors) {
        draw_halls_front(renderer, sheet, camera_px, view_w, time);          /* swags and crystal strands: the nearest things of all */
    }
    if (game->pass.present && !game->indoors) {
        draw_pass_banners(renderer, sheet, game, origin_x, view_w, time);
        draw_pass_front(renderer, sheet, game, camera_px, view_w, time);
        draw_avalanche_warning(renderer, game, view_w);
    }
    if (game->clocktower.present && !game->indoors) {
        draw_clock_front(renderer, game, camera_px, view_w, time);                       /* the nearest things: steam, motes, oil, chains */
    }
    if (game->params.theme == LEVEL_THEME_WORKSHOP && !game->indoors) {
        draw_workshop_front(renderer, sheet, game, camera_px, view_w, workshop_motion_time(game, time));                    /* the garlands and the motes: the nearest things of all */
    }
}

void render_game(SDL_Renderer *renderer, const SpriteSheet *sheet,
                 const Game *game, const Fx *fx, bool debug_overlay)
{
    const int view_w = sheet->view_w;
    const int origin_x = -to_pixel(game->camera.x);

    const bool thrown = draw_quake_begin(renderer, game, view_w) || draw_clock_shudder_begin(renderer, game, view_w);     /* (Abandoned Mine's earthquake, the Clocktower's midnight: they throw the whole frame) */
    render_world(renderer, sheet, game, fx);
    if (finale_scene(&game->finale) == SCENE_LEVEL) {
        draw_respawn_countdown(renderer, game, view_w);
        draw_money(renderer, sheet, fx, view_w);
        draw_witch_meter(renderer, game, view_w, fx->time);
        draw_tank_meter(renderer, game, view_w, fx->time);
    }
    draw_dialog(renderer, &game->dialog, view_w, fx->time);
    draw_quake_end(renderer, thrown);

    if (debug_overlay) {
        draw_debug(renderer, game, origin_x, view_w);
    }
}

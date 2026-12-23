#include "sound/sfx.h"

#include <math.h>
#include <string.h>

#include "core/mathutil.h"
#include "sound/sfx_ghosts.h"
#include "sound/sfx_zombies.h"
#include "sound/sfx_witch_boss.h"
#include "sound/sfx_finale.h"
#include "sound/sfx_dark_hole.h"
#include "sound/sfx_courtiers.h"
#include "sound/sfx_glass_sentinels.h"
#include "sound/sfx_halls.h"
#include "sound/sfx_prism_sprites.h"
#include "sound/sfx_balls.h"
#include "sound/sfx_boomerang.h"
#include "sound/sfx_coins.h"
#include "sound/sfx_countdown.h"
#include "sound/sfx_bats.h"
#include "sound/sfx_birds.h"
#include "sound/sfx_burrowers.h"
#include "sound/sfx_fireball.h"
#include "sound/sfx_lava.h"
#include "sound/sfx_ice.h"
#include "sound/sfx_syrup.h"
#include "sound/sfx_grunts.h"
#include "sound/sfx_crushers.h"
#include "sound/sfx_tank.h"
#include "sound/sfx_villagers.h"
#include "sound/sfx_constructs.h"
#include "sound/sfx_snipers.h"
#include "sound/sfx_gulls.h"
#include "sound/sfx_sealions.h"
#include "sound/sfx_room_shift.h"
#include "sound/sfx_debris.h"
#include "sound/sfx_emit.h"
#include "sound/sfx_penguins.h"
#include "sound/sfx_plane.h"
#include "sound/sfx_pickups.h"
#include "sound/sfx_claire.h"
#include "sound/sfx_dialog.h"
#include "sound/sfx_player.h"
#include "sound/sfx_snowmen.h"
#include "sound/sfx_stage_clear.h"
#include "sound/sfx_witch.h"
#include "sound/sfx_belts.h"
#include "sound/sfx_steam.h"
#include "sound/sfx_presses.h"
#include "sound/sfx_valves.h"
#include "sound/sfx_warps.h"
#include "sound/sfx_cogs.h"
#include "sound/sfx_tinsel.h"
#include "sound/sfx_attic.h"
#include "sound/sfx_movers.h"
#include "sound/sfx_rollers.h"
#include "sound/sfx_trundlers.h"
#include "sound/sfx_jumpers.h"
#include "sound/sfx_chuggers.h"
#include "sound/sfx_yoyo.h"
#include "sound/sfx_workshop.h"
#include "sound/sfx_mine.h"
#include "sound/sfx_quake.h"
#include "sound/sfx_pass.h"
#include "sound/sfx_sledge_off.h"
#include "sound/sfx_slide.h"
#include "sound/sfx_fort_works.h"
#include "sound/sfx_icicles.h"
#include "sound/sfx_listing.h"
#include "sound/sfx_barrels.h"
#include "sound/sfx_scuttlers.h"
#include "sound/sfx_troopers.h"
#include "sound/sfx_piranhas.h"
#include "sound/sfx_walruses.h"
#include "sound/sfx_cog_beetles.h"
#include "sound/sfx_cuckoos.h"
#include "sound/sfx_gargoyles.h"
#include "sound/sfx_clock_works.h"
#include "sound/sfx_watch.h"
#include "sound/sfx_clock_finale.h"
#include "sound/sfx_fan.h"
#include "sound/sfx_geyser_toads.h"
#include "sound/sfx_hot_hazards.h"
#include "sound/sfx_kettle_wisps.h"
#include "sound/sfx_steam_macaques.h"
#include "sound/sfx_geysers.h"
#include "sound/sfx_harpoon.h"
#include "sound/sfx_shield.h"
#include "sound/sfx_breaks.h"
#include "sound/sfx_ward.h"
#include "sound/sfx_snowlings.h"
#include "sound/sfx_kite_scouts.h"
#include "sound/sfx_ice_knights.h"
#include "sound/sfx_stables.h"
#include "sound/sfx_parrots.h"
#include "sound/sfx_cannoneers.h"
#include "sound/sfx_ship_bells.h"

/* Sounds panned hard to a side still keep a little of the other speaker. */
#define SFX_PAN_WIDTH 0.7f

void sfx_init(Sfx *sfx, uint32_t seed)
{
    *sfx = (Sfx){ .rng = { 0 }, .boom_distance = -1.0f };
    sfx->loop = (SoundLoop){ SOUND_BOOMERANG_WHIRR, 0.0f, 0.0f, 1.0f };
    sfx->engine = (SoundLoop){ SOUND_PLANE_ENGINE, 0.0f, 0.0f, 1.0f };
    sfx->wind = (SoundLoop){ SOUND_PLANE_WIND, 0.0f, 0.0f, 1.0f };
    rng_seed(&sfx->rng, seed);
    memset(sfx->penguin_state, -1, sizeof sfx->penguin_state);
    for (int i = 0; i < MAX_SNOWMEN; i++) {
        sfx->scoop_idle[i] = SFX_SCOOP_GAP_TICKS + 1;
    }
}

void sfx_place(const Game *game, float x, float *gain, float *pan)
{
    const float half = (float)game->view_w / 2.0f;
    const float offset = (x - (game->camera.x + half)) / half;   /* -1 .. 1 on screen */

    *pan = clampf(offset, -1.0f, 1.0f) * SFX_PAN_WIDTH;
    *gain = 1.0f - clampf((fabsf(offset) - 1.0f) * half / (float)game->view_w,
                          0.0f, 1.0f);
}

/* A death, a new level, or coming into another room or stage is a cut: what changed in it is not something that happened. */
static void follow_level(Sfx *sfx, const Game *game)
{
    if (game->deaths == sfx->last_deaths &&
        game->levels_completed == sfx->last_levels &&
        game->room_entries == sfx->last_room_entries) {    /* (sfx_observe_room_shift, after this, takes note of it) */
        return;
    }
    sfx->last_deaths = game->deaths;
    sfx->last_levels = game->levels_completed;
    for (int i = 0; i < MAX_CANES; i++) {
        sfx->cane_standing[i] = game->canes.items[i].active;
    }
    sfx->boom_standing = game->boomerang_item.active;
    for (int i = 0; i < GAME_LANTERNS; i++) {
        sfx->lantern_standing[i] = game_lantern_place(game, i)->active;
    }
    sfx->was_boom_active = game->player.boom_active;
    sfx->boom_distance = -1.0f;
    for (int i = 0; i < MAX_PENGUINS; i++) {
        sfx->penguin_state[i] = sfx_penguin_state_of(&game->penguins.items[i]);
    }
    for (int i = 0; i < MAX_SNOWMEN; i++) {
        sfx->scoop_idle[i] = SFX_SCOOP_GAP_TICKS + 1;
    }
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        sfx->ball_state[i] = game->projectiles.items[i].state;
        sfx->ball_state[MAX_PROJECTILES + i] = game->foe_balls.items[i].state;
    }
}

void sfx_update(Sfx *sfx, const Game *game)
{
    sfx->count = 0;
    follow_level(sfx, game);
    if (game->finale.kind != FINALE_NONE && finale_scene(&game->finale) != SCENE_LEVEL) {
        sfx_observe_dialog(sfx, game);              /* the ride and the last words: nothing of the level is left to hear */
        sfx_observe_finale(sfx, game);
        return;
    }
    sfx_observe_pickups(sfx, game);
    sfx_observe_player(sfx, game);
    sfx_observe_claire(sfx, game);
    sfx_observe_dialog(sfx, game);
    sfx_observe_countdown(sfx, game);
    sfx_observe_coins(sfx, game);
    sfx_observe_boomerang(sfx, game);
    sfx_observe_debris(sfx, game);
    sfx_observe_penguins(sfx, game);
    sfx_observe_balls(sfx, game, &game->projectiles, 0);
    sfx_observe_balls(sfx, game, &game->foe_balls, MAX_PROJECTILES);
    sfx_observe_snowmen(sfx, game);
    sfx_observe_stage_clear(sfx, game);
    sfx_observe_dark_hole(sfx, game);
    sfx_observe_finale(sfx, game);
    sfx_observe_witch_boss(sfx, game);
    sfx_observe_zombies(sfx, game);
    sfx_observe_ghosts(sfx, game);
    sfx_wanderer_field(sfx, game, &game->finale.skeletons);
    sfx_crow_field(sfx, game, &game->finale.crows);
    sfx_observe_fireball(sfx, game);
    sfx_observe_bats(sfx, game);
    sfx_observe_burrowers(sfx, game);
    sfx_observe_lava(sfx, game);
    sfx_observe_ice(sfx, game);
    sfx_observe_syrup(sfx, game);
    sfx_observe_gulls(sfx, game);
    sfx_observe_grunts(sfx, game);
    sfx_observe_snipers(sfx, game);
    sfx_observe_crushers(sfx, game);
    sfx_observe_tank(sfx, game);
    sfx_observe_villagers(sfx, game);
    sfx_observe_cog_beetles(sfx, game);
    sfx_observe_cuckoos(sfx, game);
    sfx_observe_gargoyles(sfx, game);
    sfx_observe_clock_works(sfx, game);
    sfx_observe_watch(sfx, game);
    sfx_observe_clock_finale(sfx, game);
    sfx_observe_courtiers(sfx, game);
    sfx_observe_prism_sprites(sfx, game);
    sfx_observe_glass_sentinels(sfx, game);
    sfx_observe_halls(sfx, game);
    sfx_observe_constructs(sfx, game);
    sfx_observe_birds(sfx, game);
    sfx_observe_sealions(sfx, game);
    sfx_observe_room_shift(sfx, game);
    sfx_observe_belts(sfx, game);
    sfx_observe_steam(sfx, game);
    sfx_observe_presses(sfx, game);
    sfx_observe_valves(sfx, game);
    sfx_observe_warps(sfx, game);
    sfx_observe_cogs(sfx, game);
    sfx_observe_tinsel(sfx, game);
    sfx_observe_attic(sfx, game);
    sfx_observe_movers(sfx, game);
    sfx_observe_rollers(sfx, game);
    sfx_observe_trundlers(sfx, game);
    sfx_observe_jumpers(sfx, game);
    sfx_observe_chuggers(sfx, game);
    sfx_observe_yoyo(sfx, game);
    sfx_observe_workshop(sfx, game);
    sfx_observe_plane(sfx, game);
    sfx_observe_witch(sfx, game);
    sfx_observe_listing(sfx, game);
    sfx_observe_barrels(sfx, game);
    sfx_observe_scuttlers(sfx, game);
    sfx_observe_troopers(sfx, game);
    sfx_observe_piranhas(sfx, game);
    sfx_observe_walruses(sfx, game);
    sfx_observe_fan(sfx, game);
    sfx_observe_geyser_toads(sfx, game);
    sfx_observe_hot_hazards(sfx, game);
    sfx_observe_kettle_wisps(sfx, game);
    sfx_observe_steam_macaques(sfx, game);
    sfx_observe_geysers(sfx, game);
    sfx_observe_harpoon(sfx, game);
    sfx_observe_stables(sfx, game);
    sfx_observe_parrots(sfx, game);
    sfx_observe_cannoneers(sfx, game);
    sfx_observe_ship_bells(sfx, game);
    sfx_observe_shield(sfx, game);
    sfx_observe_breaks(sfx, game);
    sfx_observe_ward(sfx, game);
    sfx_observe_snowlings(sfx, game);
    sfx_observe_kite_scouts(sfx, game);
    sfx_observe_ice_knights(sfx, game);
    sfx_observe_icicles(sfx, game);
    sfx_observe_fort_works(sfx, game);
    sfx_observe_mine(sfx, game);
    sfx_observe_quake(sfx, game);
    sfx_observe_pass(sfx, game);                /* last: it takes the Sfx.wind loop from the plane while the pass is played */
    sfx_observe_slide(sfx, game);               /* and the slide takes both of the plane's loops while it is played */
    sfx_observe_sledge_off(sfx, game);          /* the wreck's ride off to the slide: the slide's hop and launch voices */
}

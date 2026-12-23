/*
 * game_icy_sword.[ch] - What the Icy Sword does to the world (see game_icy_sword.h).
 */
#include "world/game_icy_sword.h"

#include "world/game_recoil.h"

void game_update_icy_sword(Game *game)
{
    Rect blade;
    if (!player_sword_is_icy(&game->player) || !player_fist_rect(&game->player, &blade)) {
        return;
    }
    int froze = penguins_freeze(&game->penguins, blade);
    froze += bats_freeze(&game->bats, blade);
    froze += gulls_freeze(&game->gulls, blade);
    froze += grunts_freeze(&game->grunts, blade);
    froze += snipers_freeze(&game->snipers, blade);
    froze += crushers_freeze(&game->crushers, blade);
    froze += tank_freeze(&game->tank, blade);
    froze += sealions_freeze(&game->sealions, blade);
    froze += burrowers_freeze(&game->burrowers, blade);
    froze += trundlers_freeze(&game->workshop.trundlers, blade);
    froze += jumpers_freeze(&game->workshop.jumpers, blade);
    froze += chuggers_freeze(&game->workshop.chuggers, blade);
    froze += wanderers_freeze(&game->pass.wanderers, blade);
    froze += swordsmen_freeze(&game->pass.swordsmen, blade);
    froze += archers_freeze(&game->pass.archers, blade);
    froze += scuttlers_freeze(&game->wreck.scuttlers, blade);
    froze += parrots_freeze(&game->wreck.parrots, blade);
    froze += cannoneers_freeze(&game->wreck.cannoneers, blade);
    froze += gremlins_freeze(&game->mine.gremlins, blade);
    froze += swoopers_freeze(&game->mine.swoopers, blade);
    froze += golems_freeze(&game->mine.golems, blade);
    froze += snowlings_freeze(&game->fort.snowlings, blade);
    froze += kite_scouts_freeze(&game->fort.kites, blade);
    froze += ice_knights_freeze(&game->fort.knights, blade);
    froze += scarecrows_freeze(&game->stables.scarecrows, blade);
    froze += crows_freeze(&game->stables.crows, blade);
    froze += brutes_freeze(&game->stables.brutes, blade);
    froze += troopers_freeze(&game->falls.troopers, blade);
    froze += piranhas_freeze(&game->falls.piranhas, blade);
    froze += walruses_freeze(&game->falls.walruses, blade);
    froze += cog_beetles_freeze(&game->clocktower.beetles, blade);
    froze += cuckoos_freeze(&game->clocktower.cuckoos, blade);
    froze += gargoyles_freeze(&game->clocktower.gargoyles, blade);
    froze += steam_macaques_freeze(&game->hotsprings.macaques, blade);
    froze += kettle_wisps_freeze(&game->hotsprings.wisps, blade);
    froze += geyser_toads_freeze(&game->hotsprings.toads, blade);
    froze += courtiers_freeze(&game->halls.courtiers, blade);
    froze += prism_sprites_freeze(&game->halls.prisms, blade);
    froze += glass_sentinels_freeze(&game->halls.sentinels, blade);
    froze += wanderers_freeze(&game->finale.skeletons, blade);
    froze += zombies_freeze(&game->finale.zombies, blade);
    froze += ghosts_freeze(&game->finale.ghosts, blade);
    froze += crows_freeze(&game->finale.crows, blade);
    froze += witch_boss_freeze(&game->finale.witch, blade);
    if (froze > 0) {
        game_recoil_from_blow(game);                                    /* the blade landed: he bounces */
    }
}

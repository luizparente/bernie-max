/*
 * game_icy_sword.[ch] - What the Icy Sword does to the world (see game_icy_sword.h).
 */
#include "world/game_icy_sword.h"

void game_update_icy_sword(Game *game)
{
    Rect blade;
    if (!player_sword_is_icy(&game->player) || !player_fist_rect(&game->player, &blade)) {
        return;
    }
    (void)penguins_freeze(&game->penguins, blade);
    (void)bats_freeze(&game->bats, blade);
    (void)gulls_freeze(&game->gulls, blade);
    (void)grunts_freeze(&game->grunts, blade);
    (void)snipers_freeze(&game->snipers, blade);
    (void)crushers_freeze(&game->crushers, blade);
    (void)tank_freeze(&game->tank, blade);
    (void)sealions_freeze(&game->sealions, blade);
    (void)burrowers_freeze(&game->burrowers, blade);
    (void)trundlers_freeze(&game->workshop.trundlers, blade);
    (void)jumpers_freeze(&game->workshop.jumpers, blade);
    (void)chuggers_freeze(&game->workshop.chuggers, blade);
    (void)wanderers_freeze(&game->pass.wanderers, blade);
    (void)swordsmen_freeze(&game->pass.swordsmen, blade);
    (void)archers_freeze(&game->pass.archers, blade);
    (void)scuttlers_freeze(&game->wreck.scuttlers, blade);
    (void)parrots_freeze(&game->wreck.parrots, blade);
    (void)cannoneers_freeze(&game->wreck.cannoneers, blade);
    (void)gremlins_freeze(&game->mine.gremlins, blade);
    (void)swoopers_freeze(&game->mine.swoopers, blade);
    (void)golems_freeze(&game->mine.golems, blade);
    (void)snowlings_freeze(&game->fort.snowlings, blade);
    (void)kite_scouts_freeze(&game->fort.kites, blade);
    (void)ice_knights_freeze(&game->fort.knights, blade);
    (void)scarecrows_freeze(&game->stables.scarecrows, blade);
    (void)crows_freeze(&game->stables.crows, blade);
    (void)brutes_freeze(&game->stables.brutes, blade);
}

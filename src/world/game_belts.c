/*
 * game_belts.[ch] - The Elf Workshop's conveyor belts and the world (see game_belts.h).
 */
#include "world/game_belts.h"

void game_update_belts(Game *game)
{
    BeltField *belts = &game->workshop.belts;
    belts_update(belts);
    if (!game_player_down(game) && game->player.on_ground && !game->player.climbing) {
        (void)belts_carry(belts, &game->map, &game->player.body);
    }
    for (int i = 0; i < MAX_TRUNDLERS; i++) {
        Trundler *trundler = &game->workshop.trundlers.items[i];
        if (trundler->active && trundler->state == TRUNDLER_WALKING && trundler->frozen <= 0.0f && !trundler->parade) {
            trundler->home_x += belts_carry_dx(belts, &game->map, &trundler->body);       /* its patrol is carried with it */
        }
    }
    for (int i = 0; i < MAX_ROLLERS; i++) {
        Roller *roller = &game->workshop.rollers.items[i];
        if (roller->active) {
            (void)belts_carry(belts, &game->map, &roller->body);
        }
    }
}

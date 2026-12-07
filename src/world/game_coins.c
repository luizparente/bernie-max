/*
 * game_coins.[ch] - Coins thrown from presents he breaks.
 */
#include "world/game_coins.h"

void game_drop_coins_from_presents(Game *game)
{
    Vec2 broken[DEBRIS_PRESENT_LOG];
    const int count = debris_take_present_breaks(&game->debris, broken,
                                                 DEBRIS_PRESENT_LOG);
    for (int i = 0; i < count; i++) {
        (void)coins_burst(&game->coins, broken[i]);
    }
}

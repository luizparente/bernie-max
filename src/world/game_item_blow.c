/*
 * game_item_blow.[ch] - The blow of what is in his hand in the lantern's slot (see game_item_blow.h).
 */
#include "world/game_item_blow.h"

#include "player/player_shield.h"
#include "world/game_fan.h"
#include "world/game_yoyo.h"

bool game_item_blow(const Game *game, Rect *box, int *dir)
{
    if (game_fan_blow(game, box, dir)) {
        return true;                                             /* the Crane Fan's gust, for its one tick */
    }
    if (bell_ring_striking(&game->bell_ring)) {
        *box = bell_ring_rect(&game->bell_ring);
        *dir = game->bell_ring.dir;
        return true;
    }
    if (player_shield_dashing(&game->player)) {
        *box = player_shield_bash_rect(&game->player);           /* the Holly Shield's dash is a bash */
        *dir = (int)game->player.facing;
        return true;
    }
    return game_yoyo_blow(game, box, dir);
}

void game_item_landed(Game *game)
{
    if (bell_ring_striking(&game->bell_ring)) {
        game->bell_ring.events |= BELL_EVENT_HIT;
        game->bell_ring.spent = true;
    } else if (!player_shield_dashing(&game->player) && !game->hotsprings.gust.active) {
        game_yoyo_landed(game);
    }
}

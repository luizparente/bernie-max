/*
 * game_yoyo.[ch] - The Clockwork Yo-Yo and the world (see game_yoyo.h).
 */
#include "world/game_yoyo.h"

#include "world/game_item_blow.h"

#include "player/player_lantern.h"
#include "player/player_punch.h"

void game_update_yoyo(Game *game, const Input *input)
{
    Player *player = &game->player;
    Yoyo *yoyo = &game->yoyo;
    if (!player->has_lantern || !player->lantern_is_yoyo) {
        yoyo_clear(yoyo);
        player->yoyo_throw = false;
        return;
    }
    const Vec2 hand = player_lantern_hand(player);
    yoyo->events = 0;
    if (player->yoyo_throw) {
        player->yoyo_throw = false;
        (void)yoyo_throw(yoyo, hand, (int)player->facing);
    }
    yoyo_update(yoyo, hand, input_is_held(input, BUTTON_FIRE));
    if (yoyo_striking(yoyo) && player_break_tiles(&game->map, yoyo_rect(yoyo), &game->debris) > 0) {
        game_yoyo_landed(game);                         /* it breaks presents like the fist, the cane, the boomerang and the fireball do */
    }
}

bool game_yoyo_blow(const Game *game, Rect *box, int *dir)
{
    if (!yoyo_striking(&game->yoyo)) {
        return false;
    }
    *box = yoyo_rect(&game->yoyo);
    *dir = yoyo_direction(&game->yoyo);
    return true;
}

void game_yoyo_landed(Game *game)
{
    game->yoyo.events |= YOYO_EVENT_HIT;
}

void game_strike_penguins_with_yoyo(Game *game)
{
    Rect box;
    int dir;
    if (!game_item_blow(game, &box, &dir)) {      /* whatever strikes from that hand: the yo-yo, the staff's ring, the shield's dash, the fan's gust */
        return;
    }
    for (int i = 0; i < MAX_PENGUINS; i++) {
        const Penguin *penguin = &game->penguins.items[i];
        if (penguin_can_be_struck(penguin) && rect_overlaps(box, penguin_rect(penguin))) {
            penguins_throw(&game->penguins, i, dir);
            game_item_landed(game);
        }
    }
}

void game_burst_snowballs_with_yoyo(Game *game)
{
    Rect box;
    int dir;
    if (!game_yoyo_blow(game, &box, &dir)) {
        return;
    }
    int ball_dir;
    while (projectile_strike(&game->foe_balls, box, &game->debris, &ball_dir)) {
        game_yoyo_landed(game);
    }
}

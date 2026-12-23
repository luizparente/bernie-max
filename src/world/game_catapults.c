/*
 * game_catapults.[ch] - The Snow Fort's catapults and the world (see game_catapults.h).
 */
#include "world/game_catapults.h"

#include "player/player_shield.h"
#include "world/game_thing_blows.h"
#include "world/game_player.h"

static int strike_catapults(void *field, Rect box, int dir)
{
    (void)dir;
    return catapults_strike(field, box);
}

void game_update_catapults(Game *game)
{
    CatapultField *field = &game->fort.catapults;
    catapults_update(field, &game->map, body_rect(&game->player.body));
    game_strike_machines(game, strike_catapults, field);
}

void game_shove_player_from_catapults(Game *game)
{
    CatapultField *field = &game->fort.catapults;
    const int hit = catapults_touching(field, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    Catapult *catapult = &field->items[hit];
    const float from = catapult->ball_flying ? catapult->ball.x : catapult->target_x;
    const int push = game_player_center_x(game) < from ? -1 : 1;                          /* away from where it struck */
    if (catapult->ball_flying) {
        (void)player_bump_projectile(&game->player, catapult->target_x < catapult->x ? -1 : 1);       /* a ball in the air comes from the machine's side */
        catapult_ball_burst(catapult, true);                                                          /* and it breaks up on him (or on his shield) */
    } else {
        (void)player_bump(&game->player, push);
    }
}

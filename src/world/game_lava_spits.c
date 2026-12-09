/*
 * game_lava_spits.[ch] - The fire the lakes throw up, and the world.
 */
#include "world/game_lava_spits.h"

#include "core/config.h"
#include "world/game_lava.h"
#include "world/game_player.h"

void game_update_lava_spits(Game *game)
{
    LavaSpitField *field = &game->lava_spits;
    if (game->params.theme == LEVEL_THEME_CAVE && field->wait == 0 && rng_percent(&field->rng, field->percent)) {
        /* A lake on screen throws it: from a random column in view, the first one of lava after it. */
        const int first = (int)(game->camera.x / (float)TILE_SIZE);
        const int last = (int)((game->camera.x + (float)game->view_w) / (float)TILE_SIZE);
        const int start = rng_range(&field->rng, first, last);
        const float speed_t = rng_float(&field->rng, 0.0f, 1.0f);
        const float drift_t = rng_float(&field->rng, -1.0f, 1.0f);
        const float inside = rng_float(&field->rng, 0.2f, 0.8f);
        for (int i = 0; i <= last - first; i++) {
            const int col = first + (start - first + i) % (last - first + 1);
            if (lava_in_column(&game->map, col)) {
                (void)lava_spits_launch(field, ((float)col + inside) * (float)TILE_SIZE, speed_t, drift_t);
                break;
            }
        }
    }
    lava_spits_update(field);
}

void game_shove_player_from_lava_spits(Game *game)
{
    const int hit = lava_spits_touching(&game->lava_spits, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const LavaSpit *spit = &game->lava_spits.items[hit];
    const float away = game_player_center_x(game) - (spit->pos.x + LAVA_SPIT_SIZE / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : (away > 0.0f ? 1 : -(int)game->player.facing));
}

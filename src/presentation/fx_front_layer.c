#include "presentation/fx_front_layer.h"

void fx_observe_front_layer(Fx *fx, const Game *game)
{
    fx->front_over_him = game->indoors && game->player.on_steps;
}

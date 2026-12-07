/*
 * sfx_coins.[ch] - Coins: a bling for each, a few at most per tick.
 */
#include "sound/sfx_coins.h"

#include "core/mathutil.h"
#include "sound/sfx_emit.h"

/*
 * Each coin taken blings, as Sonic's rings do: heard in alternate ears, left,
 * right, left, so a handful gathered at a run sound like a handful (several in
 * one tick take turns too). They come from where he is: a coin is taken by
 * touching it.
 */
#define SFX_COIN_SPREAD 0.35f           /* how far to either side of him each is heard */

#define SFX_COIN_MAX_PER_TICK 4

void sfx_observe_coins(Sfx *sfx, const Game *game)
{
    const int taken = (game->money - sfx->last_money) / (COIN_VALUE > 0 ? COIN_VALUE : 1);
    sfx->last_money = game->money;
    for (int i = 0; i < taken && i < SFX_COIN_MAX_PER_TICK; i++) {
        const int before = sfx->count;
        sfx_emit(sfx, game, SOUND_COIN, sfx_player_x(game), 0.0f);
        if (sfx->count > before) {
            SoundEvent *event = &sfx->events[before];
            sfx->coin_side = sfx->coin_side == 0 ? -1 : -sfx->coin_side;
            event->pan = clampf(event->pan + (float)sfx->coin_side * SFX_COIN_SPREAD,
                                -1.0f, 1.0f);
        }
    }
}

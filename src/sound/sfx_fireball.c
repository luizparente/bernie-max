/*
 * sfx_fireball.[ch] - The Fire Lantern's fireball: leaving his fist, and meeting something.
 */
#include "sound/sfx_fireball.h"

#include "sound/sfx_emit.h"

#define SFX_FIREBALL_PITCH_SPREAD 0.04f

void sfx_observe_fireball(Sfx *sfx, const Game *game)
{
    const Fireball *fireball = &game->fireball;
    static const SoundId k_launch[] = { [FIREBALL_FLAME] = SOUND_FIREBALL_THROW, [FIREBALL_DISC] = SOUND_CANNON_DISC, [FIREBALL_SWIRL] = SOUND_CANNON_SWIRL, [FIREBALL_ARROW] = SOUND_BOW_LOOSE, [FIREBALL_TORCH] = SOUND_TORCH_THROW, [FIREBALL_STREAM] = SOUND_TORCH_STREAM, [FIREBALL_LASSO] = SOUND_REINS_LASH, [FIREBALL_HARPOON] = SOUND_HARPOON_THROW, [FIREBALL_HARPOON_LONG] = SOUND_HARPOON_THROW };
    static const SoundId k_hit[] = { [FIREBALL_FLAME] = SOUND_FIREBALL_HIT, [FIREBALL_DISC] = SOUND_CANNON_POP, [FIREBALL_SWIRL] = SOUND_CANNON_POP, [FIREBALL_ARROW] = SOUND_BOW_HIT, [FIREBALL_TORCH] = SOUND_TORCH_HIT, [FIREBALL_STREAM] = SOUND_TORCH_HIT, [FIREBALL_LASSO] = SOUND_REINS_HIT, [FIREBALL_HARPOON] = SOUND_HARPOON_HIT, [FIREBALL_HARPOON_LONG] = SOUND_HARPOON_HIT };
    const Rect box = fireball_rect(fireball);
    if (fireball->events & FIREBALL_EVENT_LAUNCHED) {
        sfx_emit(sfx, game, k_launch[fireball->kind], sfx_player_x(game), SFX_FIREBALL_PITCH_SPREAD);
    }
    if (fireball->events & FIREBALL_EVENT_LANDED) {
        sfx_emit(sfx, game, SOUND_TORCH_LAND, box.x + box.w / 2.0f, SFX_FIREBALL_PITCH_SPREAD);
    }
    if (fireball->events & FIREBALL_EVENT_BOUNCED) {
        sfx_emit(sfx, game, SOUND_CANNON_BOUNCE, box.x + box.w / 2.0f, SFX_FIREBALL_PITCH_SPREAD);
    }
    if (fireball->events & (FIREBALL_EVENT_FLARED | FIREBALL_EVENT_STRUCK)) {
        const bool stuck = fireball->kind == FIREBALL_ARROW && (fireball->events & FIREBALL_EVENT_FLARED) != 0;       /* into a wall: a thunk; into a creature: the hit */
        sfx_emit(sfx, game, stuck ? SOUND_BOW_THUNK : k_hit[fireball->kind], box.x + box.w / 2.0f, SFX_FIREBALL_PITCH_SPREAD);
    }
    /* The cannon's charge: one 'ting' as it comes full. */
    const bool full = game->player.lantern_is_cannon && game->player.cannon_charging && game->player.cannon_charge >= CANNON_CHARGE_TIME;
    if (full && !sfx->cannon_charged) {
        sfx_emit(sfx, game, SOUND_CANNON_CHARGED, sfx_player_x(game), 0.0f);
    }
    sfx->cannon_charged = full;
}

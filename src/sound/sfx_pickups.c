/*
 * sfx_pickups.[ch] - The one pickup chime that serves every item.
 */
#include "sound/sfx_pickups.h"

#include "items/icy_sword.h"
#include "sound/sfx_emit.h"

/* Taking something is a bright chime and hardly varies, so it reads as one cue. */
#define SFX_PICKUP_PITCH_SPREAD 0.02f

void sfx_observe_pickups(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_CANES; i++) {
        const Cane *cane = &game->canes.items[i];
        if (sfx->cane_standing[i] && !cane->active) {
            sfx_emit(sfx, game, cane_is_icy(cane) ? SOUND_ICY_SWORD_PICKUP : SOUND_PICKUP, cane->base.x, SFX_PICKUP_PITCH_SPREAD);
        }
        sfx->cane_standing[i] = cane->active;
    }
    const BoomerangPickup *item = &game->boomerang_item;
    if (sfx->boom_standing && !item->active) {
        sfx_emit(sfx, game, SOUND_PICKUP, item->base.x, SFX_PICKUP_PITCH_SPREAD);
    }
    sfx->boom_standing = item->active;
    for (int i = 0; i < GAME_LANTERNS; i++) {
        const FireLanternPickup *lantern = game_lantern_place(game, i);
        if (sfx->lantern_standing[i] && !lantern->active) {
            sfx_emit(sfx, game, game->player.lantern_is_mirror ? SOUND_MIRROR_PICKUP : game->player.lantern_is_watch ? SOUND_WATCH_PICKUP : game->player.lantern_is_fan ? SOUND_FAN_PICKUP : game->player.lantern_is_harpoon ? SOUND_HARPOON_PICKUP : game->player.lantern_is_reins ? SOUND_REINS_PICKUP : game->player.lantern_is_shield ? SOUND_SHIELD_PICKUP : game->player.lantern_is_bow ? SOUND_BOW_PICKUP : game->player.lantern_is_torch ? SOUND_TORCH_PICKUP : (game->player.lantern_is_bell ? SOUND_BELL_PICKUP : (game->player.lantern_is_yoyo ? SOUND_YOYO_PICKUP : (game->player.lantern_is_cannon ? SOUND_CANNON_PICKUP : SOUND_LANTERN_PICKUP))), lantern->base.x, SFX_PICKUP_PITCH_SPREAD);
        }
        sfx->lantern_standing[i] = lantern->active;
    }
}

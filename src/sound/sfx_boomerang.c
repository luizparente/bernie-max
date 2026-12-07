/*
 * sfx_boomerang.[ch] - Sounds of the golden boomerang: throw, catch, and the
 *   whirr that follows it (Doppler).
 */
#include "sound/sfx_boomerang.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "sound/sfx_emit.h"

/* The boomerang's spin is heard at this share of full gain, and a little
 * quieter again when it is far from him (its farthest turn is one range away). */
#define SFX_WHIRR_GAIN 0.75f

#define SFX_WHIRR_FAR_DIP 0.35f

/* Doppler: how much higher or lower the spin is heard at the boomerang's top
 * speed (about 280 px/s) coming straight at him or going straight away. */
#define SFX_WHIRR_DOPPLER 0.10f

#define SFX_WHIRR_TOP_SPEED 280.0f

void sfx_observe_boomerang(Sfx *sfx, const Game *game)
{
    const Player *player = &game->player;
    const Boomerang *boom = &player->boomerang;

    if (player->boom_active && !sfx->was_boom_active) {
        sfx_emit(sfx, game, SOUND_BOOMERANG_THROW, sfx_player_x(game), SFX_THROW_PITCH_SPREAD);
    }
    sfx->was_boom_active = player->boom_active;

    if (boom->events & BOOMERANG_EVENT_CAUGHT) {
        sfx_emit(sfx, game, SOUND_BOOMERANG_CATCH, boom->pos.x, SFX_THROW_PITCH_SPREAD);
    }

    if (!boom->flying) {
        sfx->loop.gain = 0.0f;
        sfx->loop.pitch = 1.0f;
        sfx->boom_distance = -1.0f;
        return;
    }
    const float dx = boom->pos.x - sfx_player_x(game);
    const float dy = boom->pos.y - (player->body.pos.y + player->body.size.y / 2.0f);
    const float distance = sqrtf(dx * dx + dy * dy);
    const float speed = sfx->boom_distance < 0.0f
        ? 0.0f : (distance - sfx->boom_distance) / TICK_DT;     /* + going away */
    sfx->boom_distance = distance;

    float gain;
    sfx_place(game, boom->pos.x, &gain, &sfx->loop.pan);
    const float far = clampf(distance / BOOMERANG_RANGE, 0.0f, 1.0f);
    sfx->loop.gain = gain * SFX_WHIRR_GAIN * (1.0f - SFX_WHIRR_FAR_DIP * far);
    sfx->loop.pitch = 1.0f - clampf(speed / SFX_WHIRR_TOP_SPEED, -1.0f, 1.0f) *
                                 SFX_WHIRR_DOPPLER;
}

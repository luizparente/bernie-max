/*
 * barney_anim.[ch] - Which of Barney's pictures shows (see barney_anim.h).
 */
#include "presentation/barney_anim.h"

#include <math.h>

#include "core/tuning.h"
#include "world/game_barney_talk.h"

#define TROT_STRIDE_PX 30.0f        /* ground covered in a whole turn of the four frames */
#define RUN_STRIDE_PX  56.0f
#define WAGS           2.6f         /* tail wags a second */
#define BARKS          3.0f         /* barks a second, while he has the word */
#define BLINK_EVERY    3.1f
#define BLINK_TIME     0.12f

static BarneyFrame stride(BarneyFrame first, float ran, float length)
{
    return (BarneyFrame)((int)first + ((int)(ran / length * 4.0f) & 3));
}

static BarneyFrame still(const Barney *barney, float time)
{
    const bool blink = fmodf(time, BLINK_EVERY) < BLINK_TIME;
    const float wag = fmodf(time * WAGS, 1.0f);
    if (barney->motion == BARNEY_SEAT || (barney->met && barney->idle >= BARNEY_SIT_TIME)) {
        return blink ? BARNEY_SIT_BLINK : (wag < 0.5f ? BARNEY_SIT_0 : BARNEY_SIT_1);
    }
    static const BarneyFrame k_wag[4] = { BARNEY_STAND_0, BARNEY_STAND_1, BARNEY_STAND_2, BARNEY_STAND_1 };
    return blink ? BARNEY_BLINK : k_wag[(int)(wag * 4.0f)];
}

BarneyFrame barney_frame_of(const Game *game, float time)
{
    const Barney *barney = &game->barney;
    if (dialog_speaker(&game->dialog) == DIALOG_BARNEY) {
        return fmodf(time * BARKS, 1.0f) < 0.5f ? BARNEY_BARK_0 : BARNEY_BARK_1;
    }
    if (barney->vel_y != 0.0f || barney->motion == BARNEY_LEAP || barney->motion == BARNEY_DROP) {
        return barney->vel_y < 0.0f ? BARNEY_JUMP : BARNEY_FALL;
    }
    if (barney->motion == BARNEY_CLIMB) {
        return stride(BARNEY_TROT_0, barney->ran, TROT_STRIDE_PX);
    }
    if (barney->motion == BARNEY_GROUND && barney->speed > 0.0f) {
        return barney->speed > BARNEY_TROT_SPEED ? stride(BARNEY_RUN_0, barney->ran, RUN_STRIDE_PX) : stride(BARNEY_TROT_0, barney->ran, TROT_STRIDE_PX);
    }
    if (barney->yip_time > 0.0f) {
        return BARNEY_BARK_1;
    }
    return still(barney, time);
}

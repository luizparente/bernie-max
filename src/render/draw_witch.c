/*
 * draw_witch.[ch] - The witch passing over Aurora Ridge (see draw_witch.h).
 */
#include "render/draw_witch.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/draw_witch_rig.h"

#define PI_F 3.14159265f

#define CACKLE_IN 0.18f         /* the rig's time to throw her head back: Witch.laugh runs through it */

int witch_paint_radius(float scale)
{
    return (int)ceilf((float)WITCH_REACH * scale) + 2;
}

void draw_witch(SDL_Renderer *renderer, const Witch *witch)
{
    if (!witch_flying(witch)) {
        return;
    }
    const float laugh = clampf(witch->laugh, 0.0f, 1.0f);
    const WitchRig rig = { .act = laugh > 0.05f ? WITCH_ACT_CACKLE : WITCH_ACT_FLY, .t = CACKLE_IN * laugh, .clock = witch->time, .beat = true, .ha = clampf(witch->ha, 0.0f, 1.0f) };
    /* witch_point, as a stance: mirrored to fly upright to the left, then turned by her heading. */
    const ToonStance stance = { -1, witch->scale, 1.0f, PI_F - witch->heading };
    draw_witch_rig(renderer, &rig, to_pixel(witch->pos.x), to_pixel(witch->pos.y), stance);
}

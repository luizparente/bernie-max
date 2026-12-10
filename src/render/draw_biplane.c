/*
 * draw_biplane.[ch] - The red biplane at the end of the lake (see draw_biplane.h).
 */
#include "render/draw_biplane.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_plane_trim.h"
#include "render/draw_propeller.h"
#include "render/draw_util.h"
#include "render/sprite_biplane.h"
#include "world/plane.h"

void draw_biplane(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, float time)
{
    /* The tail's tip is at the goal line (less BIPLANE_TAIL_BEHIND_PX); the tyres stand on the ice. */
    const Vec2 middle = plane_parked_middle(game->goal_col, game->goal_row);
    const int mx = origin_x + to_pixel(middle.x);
    const int my = to_pixel(middle.y);
    draw_sprite(renderer, sheet, sprite_biplane(0), mx - BIPLANE_MIDDLE_X, my - BIPLANE_MIDDLE_Y, false);
    draw_plane_trim(renderer, 0, mx, my, time, 0.0f);                /* the same wheel hub and cowl gleam as the one he flies (it stands still: no turning) */
    draw_propeller(renderer, mx + (int)floorf(BIPLANE_HUB_DX), my + (int)floorf(BIPLANE_HUB_DY), time, 0);        /* running, ready to take off, from the first */
}

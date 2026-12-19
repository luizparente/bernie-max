/*
 * draw_mine_darkness.[ch] - The dark of Abandoned Mine (the user's brief, 2026-12-18): the whole stage is nearly black, and he sees only what lies within a short radius round him, the pool of a
 * lamp, the cart's headlamp and the glow of a flame; the screen beyond fades into near-black. The edge of a light is a soft DITHERED falloff (a Bayer pattern between four steps of darkness,
 * never a smooth gradient), so terrain, enemies and hazards emerge from the dark as he comes near. Drawn over the finished world (the scenery, the tiles, the creatures) and under the few
 * things the dark does not hide (draw_mine_glints.c). The lights are `mine_lights` (world/mine_light.h); this only paints them. Render only.
 */
#ifndef BERNIE_DRAW_MINE_DARKNESS_H
#define BERNIE_DRAW_MINE_DARKNESS_H

#include <SDL.h>

#include "world/game.h"
#include "world/mine_light.h"

#define MINE_DARK_LEVELS 4

/* How lit screen point (x, y) is, 0 (black) .. 1 (full light), given the lights of this moment in screen px: the strongest of them (for the tests and the glints). */
float mine_lit_at(const MineLight *lights, int count, int x, int y);

/* The darkness over the screen, `view_w` wide, for the camera at `camera_px` and `time` seconds. */
void draw_mine_darkness(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time);

/* The lights of the moment already moved into screen space (for the glints, which are brighter where the light is). */
int mine_screen_lights(const Game *game, int camera_px, float time, MineLight *out, int max);

#endif /* BERNIE_DRAW_MINE_DARKNESS_H */

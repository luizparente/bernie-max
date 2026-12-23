/*
 * draw_mine_darkness.c - The dark of Abandoned Mine (see draw_mine_darkness.h): its lights, handed to the one dark painter (draw_darkness.h).
 */
#include "render/draw_mine_darkness.h"

#include "render/draw_darkness.h"
#include "world/mine_light.h"

float mine_lit_at(const MineLight *lights, int count, int x, int y)
{
    return darkness_lit_at(lights, count, x, y);
}

int mine_screen_lights(const Game *game, int camera_px, float time, MineLight *out, int max)
{
    const int count = mine_lights(game, time, out, max);
    for (int i = 0; i < count; i++) {
        out[i].x -= (float)camera_px;
    }
    return count;
}

void draw_mine_darkness(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time)
{
    MineLight lights[MAX_MINE_LIGHTS];
    const int count = mine_screen_lights(game, camera_px, time, lights, MAX_MINE_LIGHTS);
    draw_darkness(renderer, lights, count, view_w, 256, DARKNESS_RGB);
}

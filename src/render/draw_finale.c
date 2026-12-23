/*
 * draw_finale.c - See draw_finale.h.
 */
#include "render/draw_finale.h"

#include "render/backdrop_cemetery.h"
#include "render/draw_chamber.h"
#include "render/draw_graveyard.h"
#include "render/draw_sleigh_scene.h"
#include "render/draw_witch_boss.h"

#define FOG_BEHIND 0.7f
#define FOG_BEFORE 0.45f
#define FOG_APART 97                /* the near bank drifts out of step with the far one */

void draw_finale_wall(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time)
{
    if (game->finale.kind == FINALE_CATACOMBS) {
        draw_chamber_wall(renderer, game, camera_px, view_w, time);
    } else {
        draw_graveyard_wall(renderer, game, camera_px, view_w, time);
    }
}

static bool sleigh_here(const Finale *f)
{
    return f->kind == FINALE_CEMETERY && f->phase >= FIN_SLEIGH_IN && f->phase <= FIN_AWAY;
}

void draw_finale_actors(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time)
{
    const Finale *f = &game->finale;
    if (f->kind == FINALE_CATACOMBS) {
        draw_chamber_actors(renderer, game, camera_px, time);
    } else {
        draw_grave_fog(renderer, camera_px, view_w, time, FOG_BEHIND);
    }
    if (sleigh_here(f)) {
        draw_sleigh_landing_back(renderer, game, camera_px, time);
    }
    draw_graveyard_dead(renderer, game, camera_px, view_w, time);
    draw_witch_boss(renderer, game, camera_px);
}

void draw_finale_front(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time)
{
    const Finale *f = &game->finale;
    if (sleigh_here(f)) {
        draw_sleigh_landing_front(renderer, game, camera_px, time);
    }
    draw_witch_shots(renderer, game, camera_px);
    if (f->kind == FINALE_CATACOMBS) {
        draw_chamber_dark(renderer, game, camera_px, view_w, time);
    } else {
        draw_grave_fog(renderer, camera_px + FOG_APART, view_w, time + 1.0f, FOG_BEFORE);
    }
}

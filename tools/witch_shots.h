/*
 * witch_shots.h - The screenshots of the witch's pass, for render_shots.c (included there: it needs write_scaled).
 */
#ifndef BERNIE_WITCH_SHOTS_H
#define BERNIE_WITCH_SHOTS_H

#include "core/mathutil.h"
#include "render/draw_witch.h"

/* The witch at the given share of her pass, as she would be in a screen `view_w` wide: her state is simply run up to there. */
static Witch shot_witch(float share, float view_w)
{
    Witch witch;
    witch_init(&witch);
    witch_start(&witch);
    const int ticks = (int)(share * WITCH_SECONDS / TICK_DT);
    for (int i = 0; i < ticks; i++) {
        witch_update(&witch, view_w);
    }
    return witch;
}

/* Her pass in twelve moments, one big cell each, on sky blue. */
static bool shoot_witch_sheet(const char *dir)
{
    const int cols = 4;
    const int rows = 3;
    const int cell = 150;
    SDL_Surface *target = SDL_CreateRGBSurfaceWithFormat(0, cols * cell, rows * cell, 32, SDL_PIXELFORMAT_RGBA32);
    SDL_Renderer *renderer = target != NULL ? SDL_CreateSoftwareRenderer(target) : NULL;
    if (renderer == NULL) {
        SDL_FreeSurface(target);
        return false;
    }
    SDL_SetRenderDrawColor(renderer, 0x6f, 0xb4, 0xe8, 255);
    SDL_RenderClear(renderer);
    static const float k_shares[12] = { 0.05f, 0.15f, 0.27f, 0.33f, 0.38f, 0.44f, 0.50f, 0.56f, 0.62f, 0.72f, 0.85f, 0.97f };
    for (int i = 0; i < 12; i++) {
        Witch witch = shot_witch(k_shares[i], 400.0f);
        witch.pos = (Vec2){ (float)((i % cols) * cell + cell / 2), (float)((i / cols) * cell + cell / 2) };
        draw_witch(renderer, &witch);
    }
    SDL_RenderPresent(renderer);
    const bool ok = write_scaled(target, dir, "131_witch_sheet");
    SDL_DestroyRenderer(renderer);
    SDL_FreeSurface(target);
    return ok;
}

/* Her face and hat close up at her biggest, level, in her three moods: calm, mid-laugh, a full "ha" (each cell is enlarged by the shot's own scale). */
static bool shoot_witch_face(const char *dir)
{
    const int cell = 150;
    SDL_Surface *target = SDL_CreateRGBSurfaceWithFormat(0, 3 * cell, cell, 32, SDL_PIXELFORMAT_RGBA32);
    SDL_Renderer *renderer = target != NULL ? SDL_CreateSoftwareRenderer(target) : NULL;
    if (renderer == NULL) {
        SDL_FreeSurface(target);
        return false;
    }
    SDL_SetRenderDrawColor(renderer, 0x6f, 0xb4, 0xe8, 255);
    SDL_RenderClear(renderer);
    static const float k_laugh[3] = { 0.0f, 0.6f, 1.0f };
    static const float k_ha[3] = { 0.0f, 0.0f, 1.0f };
    for (int i = 0; i < 3; i++) {
        Witch witch = shot_witch(0.5f, 400.0f);
        witch.scale = 1.55f;
        witch.heading = 3.14159265f;
        witch.laugh = k_laugh[i];
        witch.ha = k_ha[i];
        witch.pos = (Vec2){ (float)(i * cell + cell / 2 + 24), (float)(cell / 2 + 6) };
        draw_witch(renderer, &witch);
    }
    SDL_RenderPresent(renderer);
    const bool ok = write_scaled(target, dir, "131b_witch_face");
    SDL_DestroyRenderer(renderer);
    SDL_FreeSurface(target);
    return ok;
}

#endif /* BERNIE_WITCH_SHOTS_H */

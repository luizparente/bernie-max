/*
 * draw_finale.[ch] - The ending on the screen, in the order render_world asks for it: the night behind, what stands on the ground, the characters, and what lies over everything (the dark of the
 * catacombs, the fog of the cemetery). The ride and the last words are whole screens of their own (draw_sleigh_scene.h). Nothing in any other stage.
 */
#ifndef BERNIE_DRAW_FINALE_H
#define BERNIE_DRAW_FINALE_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* The backdrop and what stands behind everything, before the tiles. */
void draw_finale_wall(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time);

/* After the tiles, before the children: Santa and his cage's back, the sleigh's far side, the dead and the Witch. */
void draw_finale_actors(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time);

/* After the children: the near side of the cage and of the sleigh, her shots, the stars round his head, the dark and the fog. */
void draw_finale_front(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time);

#endif /* BERNIE_DRAW_FINALE_H */

/*
 * draw_crypt_props.[ch] - The things that stand about the catacombs: wall torches with their fire, skulls on the floor, and the secret passage in the chamber's wall. (x, y) is on the screen.
 */
#ifndef BERNIE_DRAW_CRYPT_PROPS_H
#define BERNIE_DRAW_CRYPT_PROPS_H

#include <SDL.h>

/* A torch on its own wooden post, braced and stoned at the foot: (x, floor_y) is where it stands; `seed` sets its flame apart from the others'. Its flame is TORCH_FLAME_UP over the floor. */
#define TORCH_FLAME_UP 44
/* The light a pole torch sheds, to be drawn over the dark. */
void draw_pole_torch_glow(SDL_Renderer *renderer, int x, int floor_y, float time, int seed);

void draw_pole_torch(SDL_Renderer *renderer, int x, int floor_y, float time, int seed);

/* A skull lying on the floor, its foot at (x, y); `look` 0..2: facing, tipped over, with a bone beside it. */
void draw_floor_skull(SDL_Renderer *renderer, int x, int y, int look);

#define PASSAGE_W 40
#define PASSAGE_H 52

/* The secret passage, its foot at (x, y): `open` 0 a seam in the wall .. 1 the slab sunk away and the moonlight coming through. */
void draw_secret_passage(SDL_Renderer *renderer, int x, int y, float open, float time);

#endif /* BERNIE_DRAW_CRYPT_PROPS_H */

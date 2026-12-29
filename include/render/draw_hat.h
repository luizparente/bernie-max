/*
 * draw_hat.[ch] - A hat on Bernie's head, in whatever pose he is in: upright on the head of the frame, from behind on a ladder,
 * and turning with him in the somersault. Bareheaded, the tuft of his hair instead (render/draw_tuft.h). Nothing here is
 * called with HAT_NONE but draw_headwear().
 */
#ifndef BERNIE_DRAW_HAT_H
#define BERNIE_DRAW_HAT_H

#include "player/player_frames.h"
#include "presentation/bernie_anim.h"
#include "render/sprite_seated.h"
#include "render/sprites.h"

/* On a head whose top left corner is at (head_x, head_y), facing right. */
void draw_hat_on(SDL_Renderer *renderer, const SpriteSheet *sheet, Hat hat, HatView view, int head_x, int head_y);

/* On Bernie's `frame`, drawn with its cell's corner at (cell_x, cell_y), mirrored if `flip`. */
void draw_hat(SDL_Renderer *renderer, const SpriteSheet *sheet, Hat hat, PlayerFrame frame, bool flip, int cell_x, int cell_y);

/* What is on top of his head, for the frame of `anim`: the hat, or his tuft if it is HAT_NONE. */
void draw_headwear(SDL_Renderer *renderer, const SpriteSheet *sheet, Hat hat, const BernieAnim *anim, bool flip, int cell_x, int cell_y);

/* On the 14 x 12 head at (head_x, head_y) that draw_sprite_turned() draws turned `degrees`. */
void draw_hat_on_turned(SDL_Renderer *renderer, const SpriteSheet *sheet, Hat hat, int head_x, int head_y, float degrees);

/* On Bernie sitting on the sledge in `look`, his hip at (hip_x, hip_y): it leans with his body for a slope of `tilt` radians, and his raised fist stays in front of it. */
void draw_hat_seated(SDL_Renderer *renderer, const SpriteSheet *sheet, Hat hat, SeatedLook look, float tilt, int hip_x, int hip_y);

#endif /* BERNIE_DRAW_HAT_H */

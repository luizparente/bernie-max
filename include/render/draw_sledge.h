/*
 * draw_sledge.[ch] - The battered wooden sledge with Bernie in front and Claire behind him. The sledge is painted at draw time from shapes (the method of the
 * birds and the witch: one lit form per part, one navy outline round the whole, the light from the upper right) so it can lean with the slope and turn in the air
 * without a rotated bitmap. THE RIDERS ARE NOT PAINTED: they are the real Bernie and Claire (render/sprite_seated.c builds them from the very bitmaps of their
 * standing sprites, sitting), turned with the sledge about their hips, with his own tuft on top (his scarf is the one wound round his neck in the sprite: a streaming tail would have to lie across Claire) (the user, 2026-12-19: "you were supposed to have
 * used the same sprites in different positions"). Looks (SeatedLook): riding, blinking, yelling when fast, both arms up in a hop and a flight, his throw
 * with the snowball in his fist, and both wincing in a blow (the sledge shaking, blinking while it cannot be hurt again).
 *
 * Also the shadow on the snow under a hop or a flight and the marker where a flight will come down.
 */
#ifndef BERNIE_DRAW_SLEDGE_H
#define BERNIE_DRAW_SLEDGE_H

#include <SDL.h>
#include <stdbool.h>

#include "presentation/fx.h"
#include "render/slide_view.h"
#include "render/sprites.h"
#include "world/game.h"

/* The radius of the sledge's own box: its farthest pixel, outline included, is inside it (see tests/sdl/test_slide_draw.c). */
#define SLEDGE_PICTURE_RADIUS 26
#define SLEDGE_OFF_YELL_SPEED 60.0f

/* Where the flight in the air will touch the ground (world x), or the sledge's own x when it is not flying. */
float sledge_landing_x(const Game *game);

/* The shadow under it and the landing marker: draw before the sledge. */
void draw_sledge_shadow(SDL_Renderer *renderer, const Game *game, const SlideView *view, float time);

/* The sledge and both riders (Claire only when she is with him). */
void draw_sledge(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const Fx *fx, const SlideView *view, float time);

/* The same sledge standing level at (cx, cy) on the screen (the middle of its runners), for the end of the Icebound Wreck (world/game_sledge_off.h): empty (riders false) or with Bernie and,
 * if `claire`, Claire sitting on it, yelling once it runs faster than SLEDGE_OFF_YELL_SPEED px/s. */
void draw_sledge_at(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fx *fx, int cx, int cy, bool riders, bool claire, float speed);

/* Whether the last drawn sledge touched the picture's box edge (for the border test). */
bool draw_sledge_touched_edge(void);

#endif /* BERNIE_DRAW_SLEDGE_H */

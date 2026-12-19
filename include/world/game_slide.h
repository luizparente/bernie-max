/*
 * game_slide.[ch] - The rule of a level of Glacier Slide (the user's brief, 2026-12-18): Bernie and Claire ride a battered sledge down a snow
 * mountain. There are no creatures: only the mountain, the speed and what the Baron strewed on it.
 *
 * In a slide level (LEVEL_THEME_SLIDE) none of the walking rules apply and `game_update` hands the whole tick to `game_update_slide`, as it does in the
 * sky: the sledge (sledge.h) rides the course (slide_course.h); a hop, or a throw of a snowball, is all his hands do (whatever the buttons: jump or up
 * hops, snow, fire or punch throws); an obstacle that reaches the runners costs speed, never a life (stones and rocks stay, ice blocks shatter,
 * snowmen burst); a snowball sets a snowman off early and does nothing to the rest; coins and gift boxes go into the money; and the avalanche is a
 * script on his progress, so it reads the same on every run (it hurts nothing: it is the reason to hurry). Passing the finish pole ends the stage as
 * any pole does (game_stage_clear.h): the camera stays where the pole shows and the sledge slides out of the screen.
 *
 * His body is seated on the sledge every tick (game_slide_seat_player), still and snowless, so whatever watches him (his blink, the fireworks)
 * follows the sledge with no special case. Claire rides behind him whether she has been met or not: she is not a second body here.
 */
#ifndef BERNIE_GAME_SLIDE_H
#define BERNIE_GAME_SLIDE_H

#include <stdbool.h>

#include "core/input.h"
#include "world/game.h"

/* True in a level of the slide. */
bool game_sliding(const Game *game);

/* A fresh run: the sledge at the start, the camera on it (a NULL course: nothing). */
void slide_reset(Slide *slide, int view_w);

/* Puts his body on the sledge (the finale's pole: at the pole once the run is won). */
void game_slide_seat_player(Game *game);

/* One tick of a slide level. */
void game_update_slide(Game *game, const Input *input);

/* The x of the avalanche's body when the sledge is at x (scripted on progress: slide.h). */
float slide_avalanche_front(const SlideCourse *course, float x);

#endif /* BERNIE_GAME_SLIDE_H */

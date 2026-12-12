/*
 * tumble.[ch] - A struck enemy goes off the screen spinning, the way a thrown penguin does: end over end, a quarter turn at a time (FLING_TUMBLE_RATE).
 *
 * The creatures that are painted pixel by pixel (the soldiers, grunts, crushers, jack-in-the-boxes, locomotives and snipers) draw upright through draw_util's fill_square
 * and fill_row. Between tumble_begin and tumble_end those two put every rectangle where it lands when the whole picture is turned a number of quarter turns clockwise about
 * a pivot (a pixel corner, so a turn moves whole pixels onto whole pixels: nothing is resampled, smoothed or left with a hole). It works the way frost.h does: a state
 * that is begun round a painter. Presentation only; the engine's creatures know nothing of it.
 */
#ifndef BERNIE_TUMBLE_H
#define BERNIE_TUMBLE_H

#include <SDL.h>
#include <stdbool.h>

/* Turns what is drawn from here to tumble_end by `quarters` (0..3, clockwise) about the pixel corner (pivot_x, pivot_y). */
void tumble_begin(int pivot_x, int pivot_y, int quarters);
void tumble_end(void);
bool tumble_active(void);

/* Where `rect` lands under the turn in force (itself when there is none). */
SDL_Rect tumble_rect(SDL_Rect rect);

/* How many quarter turns (0..3) a creature that has flown for `seconds` has made: FLING_TUMBLE_RATE a second, the way it was thrown (`vel_x` < 0: left, which turns it anticlockwise). */
int tumble_quarters(float seconds, float vel_x);

#endif /* BERNIE_TUMBLE_H */

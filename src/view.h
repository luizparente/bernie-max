/*
 * view.h - Fits the game's logical screen to a physical display.
 *
 * The picture is always scaled by a whole factor, so every game pixel is an
 * exact square of screen pixels and nothing is stretched or blurred. Instead
 * of leaving black bars at the sides of a wide screen, the logical width grows
 * to fill it: a wider display simply shows more of the world.
 */
#ifndef BERNIE_VIEW_H
#define BERNIE_VIEW_H

typedef struct ViewSize {
    int scale;      /* screen pixels per game pixel (always a whole number) */
    int width;      /* logical width in game pixels; the height is SCREEN_H */
} ViewSize;

/*
 * Picks the largest whole scale at which SCREEN_H x MIN_SCREEN_W still fits a
 * display of `screen_w` x `screen_h` pixels, then widens the logical screen to
 * cover the full display width (at most a few unused pixels remain, fewer
 * than `scale`). The width is clamped to [MIN_SCREEN_W, MAX_SCREEN_W].
 */
ViewSize view_fit(int screen_w, int screen_h);

#endif /* BERNIE_VIEW_H */

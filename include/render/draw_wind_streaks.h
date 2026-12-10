/*
 * draw_wind_streaks.[ch] - Thin streaks of air rushing past, so speed is seen: a few pale lines that slide back across the screen, more of them and
 *   faster the harder the plane flies forward, none at a crawl. Behind the plane, over the sky.
 */
#ifndef BERNIE_DRAW_WIND_STREAKS_H
#define BERNIE_DRAW_WIND_STREAKS_H

#include <SDL.h>

#define WIND_STREAKS 9

/* `throttle`: the plane's forward speed as a share of the fastest (negative when throttled back: none). How many streaks show at that throttle, exposed for the tests. */
int wind_streaks_showing(float throttle);

void draw_wind_streaks(SDL_Renderer *renderer, int view_w, float throttle, float time);

#endif /* BERNIE_DRAW_WIND_STREAKS_H */

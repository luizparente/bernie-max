/*
 * draw_night_peaks.[ch] - A range of snow mountains under the moon: jagged peaks, each with a lit face and a shaded one and a cap of snow running down its gullies.
 */
#ifndef BERNIE_DRAW_NIGHT_PEAKS_H
#define BERNIE_DRAW_NIGHT_PEAKS_H

#include <SDL.h>
#include <stdint.h>

typedef struct PeakLook {
    uint32_t rock_lit, rock, snow_lit, snow;
} PeakLook;

/* The range standing on `base`, its peaks `tall` high and `apart` from each other, scrolled by `off`. */
void draw_night_peaks(SDL_Renderer *renderer, int view_w, int off, int base, int tall, int apart, const PeakLook *look, uint32_t seed);

#endif /* BERNIE_DRAW_NIGHT_PEAKS_H */

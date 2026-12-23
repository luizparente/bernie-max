/*
 * hot_puff.[ch] - The Hot Springs' one way of painting steam: a lumpy puff in three tones (lit from the upper right) whose edge and body are Bayer-dithered, so it is layered, never flat white,
 * and what stands behind it can still be made out. The vents, the kettle's cone, the geysers, the fog banks and the creatures' own curls are all made of these.
 */
#ifndef BERNIE_HOT_PUFF_H
#define BERNIE_HOT_PUFF_H

#include <SDL.h>
#include <stdint.h>

/* The tones of a puff, upper right to lower left, and how opaque its pixels are (0..255). */
typedef struct HotPuffTones {
    uint32_t lit;
    uint32_t mid;
    uint32_t shade;
    uint8_t alpha;
} HotPuffTones;

extern const HotPuffTones k_hot_steam;      /* fresh white-peach steam */
extern const HotPuffTones k_hot_haze;       /* thin, far steam: lavender, mostly seen through */
extern const HotPuffTones k_hot_fog;        /* a fog bank: cool rose-grey, mostly one flat veil that layers where its puffs cross... */
extern const HotPuffTones k_hot_bank;       /* ...and its deeper puffs */
extern const HotPuffTones k_hot_scald;      /* the warm steam off scalding water */

/*
 * A puff `r` px round at screen pixel (cx, cy), `squash` (0..1, 1 round) flattening it; `density` 0..1 is how much of it is there (its pixels are dithered away as it thins);
 * `seed` gives it its own lumps. The dither is tied to the screen's pixel grid. Nothing is drawn for r < 1 or density <= 0.
 */
void hot_puff(SDL_Renderer *renderer, int cx, int cy, float r, float squash, float density, const HotPuffTones *tones, uint32_t seed);

#endif /* BERNIE_HOT_PUFF_H */

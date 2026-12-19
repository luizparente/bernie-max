/*
 * wreck_art.[ch] - The shared helper of the Icebound Wreck's small hand-pixelled things (barrels, rings, hooks, props): a picture is rows of characters, a key table says what colour each is,
 * '.' is clear. One place for it, so no painter keeps its own copy.
 */
#ifndef BERNIE_WRECK_ART_H
#define BERNIE_WRECK_ART_H

#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct WreckKey {
    char key;
    uint32_t rgb;
} WreckKey;

/* Draws `rows` (`height` rows of equal width) with its top left at (x, y), mirrored when `flip`. `keys` ends with a key of 0. */
void wreck_art_draw(SDL_Renderer *renderer, int x, int y, const char *const *rows, int height, bool flip, const WreckKey *keys);

/* The same with a one-pixel outline of `ink` round every solid pixel (a picture that stands against a bright sky or a glow). */
void wreck_art_draw_inked(SDL_Renderer *renderer, int x, int y, const char *const *rows, int height, bool flip, const WreckKey *keys, uint32_t ink);

#endif /* BERNIE_WRECK_ART_H */

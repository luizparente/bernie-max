/*
 * sprite_art.[ch] - What every painter and hand-drawn sprite builds on: the
 *   palette (one colour per art glyph), the ASCII bitmaps, and the definition of
 *   a sprite as a stack of bitmaps or a paint function.
 */
#ifndef BERNIE_SPRITE_ART_H
#define BERNIE_SPRITE_ART_H

#include "render/sprites.h"

typedef struct Bitmap {
    int rows;
    const char *const *lines;   /* all the same length */
} Bitmap;

#define BITMAP(name, ...)                                                    \
    static const char *const name##_lines[] = { __VA_ARGS__ };               \
    static const Bitmap name = {                                             \
        (int)(sizeof name##_lines / sizeof name##_lines[0]), name##_lines }

/* The same, visible to other files (declared extern in the header of the file that owns it). */
#define BITMAP_PUBLIC(name, ...)                                             \
    static const char *const name##_lines[] = { __VA_ARGS__ };               \
    const Bitmap name = {                                                    \
        (int)(sizeof name##_lines / sizeof name##_lines[0]), name##_lines }

#define MAX_LAYERS 8

typedef struct Layer {
    const Bitmap *bitmap;
    int x;
    int y;
    bool swap_legs;     /* exchange the near and far leg's colours */
} Layer;

/* Paints one sprite whose top-left cell is (x, y) in the atlas. */
typedef void (*PaintFn)(SDL_Surface *s, int x, int y, int arg);

typedef struct SpriteDef {
    int w;
    int h;
    int layer_count;
    Layer layers[MAX_LAYERS];
    PaintFn paint;      /* used instead of the layers when set */
    int arg;
} SpriteDef;

/* A hand-drawn sprite made of a single bitmap. */
#define SINGLE(bitmap, w_, h_)                                               \
    { (w_), (h_), 1, { { &(bitmap), 0, 0, false } }, NULL, 0 }

bool palette_lookup(char key, uint32_t *rgb);

/* Defines a painted sprite: `w` x `h` cells, drawn by `paint` with `arg`. */
void sprite_define(SpriteDef *defs, SpriteId id, int w, int h, PaintFn paint,
                   int arg);

#endif /* BERNIE_SPRITE_ART_H */

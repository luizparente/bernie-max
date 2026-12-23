/*
 * room_pen.[ch] - What every piece of the living room is painted with: a pen on the piece's
 *   own box (a few pixel shapes, shaded the way the rest of the game is: lit from the upper
 *   right, a dark shade on the lower left), and the list of lights that blink.
 *
 * A pen never draws outside its box, whatever the shape: a painter can run over the edge and the
 * room stays as it was.
 *
 * A painter lays its piece out at the size it was DESIGNED at (`w` x `h`); the pen draws it at the
 * size the piece has in the room (`rw` x `rh`), smaller by the room's scale (Bernie is small, so the
 * furniture is shrunk to suit him). Every shape is mapped by its corners, never resampled, so edges
 * stay crisp, a shape never vanishes (it is at least a pixel) and bands, speckle and dithering
 * are made at the final resolution. When the two sizes are the same nothing is changed. The lights are only recorded here (where, what colour, how fast); the
 * painter leaves them out of the picture and render/draw_room.c blinks them on top of it.
 */
#ifndef BERNIE_ROOM_PEN_H
#define BERNIE_ROOM_PEN_H

#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

/* One bulb that blinks: a string light on the window, a light on the tree. The bulbs of a string
 * blink in waves that run along it (their phase follows where they are), half of them in
 * the opposite beat, so the string chases instead of flickering at random. */
typedef struct RoomLight {
    int x;                  /* in the room, in pixels */
    int y;
    uint32_t rgb;           /* its colour when lit */
    float phase;            /* where in its blink it starts, in radians */
    float rate;             /* radians a second */
    bool glow;              /* not a bulb but a colourful glow that cycles its colours: the tree's star */
} RoomLight;

enum { ROOM_MAX_LIGHTS = 192 };

typedef struct RoomLights {
    RoomLight items[ROOM_MAX_LIGHTS];
    int count;
} RoomLights;

typedef struct RoomPen {
    SDL_Surface *surface;   /* what is painted on */
    int ox;                 /* where the piece's top left is on it */
    int oy;
    int w;                  /* the size the piece is designed at: what the painter lays out */
    int h;
    int wx;                 /* where the piece's top left is in the room (the lights' coordinates) */
    int wy;
    RoomLights *lights;
    int rw;                 /* the size it is drawn at, in the room: nothing is painted outside it */
    int rh;
    bool flip;              /* drawn as in a mirror: left and right swapped (the colours are not) */
} RoomPen;

/* One pixel; (x, y) are the piece's own coordinates. */
void pen_dot(const RoomPen *pen, int x, int y, uint32_t rgb);

/* A box, and a horizontal / vertical run (both ends included). */
void pen_box(const RoomPen *pen, int x, int y, int w, int h, uint32_t rgb);
void pen_run(const RoomPen *pen, int x0, int x1, int y, uint32_t rgb);
void pen_col(const RoomPen *pen, int x, int y0, int y1, uint32_t rgb);

/* A box with its four corners cut by a pixel, and a stroke 1 pixel wide from a point to a point. */
void pen_round(const RoomPen *pen, int x, int y, int w, int h, uint32_t rgb);
void pen_line(const RoomPen *pen, int x0, int y0, int x1, int y1, uint32_t rgb);

/* A stroke `width` pixels thick (a table's leg, a lamp's arm): discs along the line. */
void pen_stroke(const RoomPen *pen, int x0, int y0, int x1, int y1, int width, uint32_t rgb);

/* A filled ellipse; the part towards the upper right is `lit`, the rest `shade`. */
void pen_disc(const RoomPen *pen, int cx, int cy, int rx, int ry, uint32_t lit, uint32_t shade);

/* A box whose colour runs from `top` to `bottom` in `steps` bands, dithered where they meet. */
void pen_ramp(const RoomPen *pen, int x, int y, int w, int h, uint32_t top, uint32_t bottom,
              int steps);

/* Scatters a pixel in about `per256` of every 256 of the box's, where the hash of `salt` says. */
void pen_speckle(const RoomPen *pen, int x, int y, int w, int h, uint32_t rgb, int per256,
                 uint32_t salt);

/* Records a light blinking at (x, y) of the piece. */
void pen_light(const RoomPen *pen, int x, int y, uint32_t rgb);

/* Records a glow, cycling through colours, around (x, y) of the piece (draw_room draws it). */
void pen_glow(const RoomPen *pen, int x, int y);

/* Records a lamp that burns steadily at (x, y) of the piece (draw_room sheds its glow). */
void pen_lamp(const RoomPen *pen, int x, int y, uint32_t rgb);

/* The light a lamp throws on the wall: the game's glow (soft_glow.h), an ellipse `rx` by `ry` round (cx, cy), from row `top` of the piece down; what is under it is mixed towards `light`, `peak` of 255 at the middle. */
void pen_pool(const RoomPen *pen, int cx, int cy, float rx, float ry, int top, uint32_t light, float peak);

/* The colour of the pixel at (x, y) of the piece (what is there now), for a painter that tints it. */
uint32_t pen_peek(const RoomPen *pen, int x, int y);

#endif /* BERNIE_ROOM_PEN_H */

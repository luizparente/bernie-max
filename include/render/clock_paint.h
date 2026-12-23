/*
 * clock_paint.[ch] - The shared brush of the tower's moving works (gears, pendulums, hands, platforms): a part is a predicate "is this point in it?", painted per pixel into the shape canvas with
 * a bevel lit from the upper right. The LIGHT stays where it is while the shape turns, so a wheel reads as turning metal and not as a spun picture. One place for the metals, so no painter
 * keeps its own.
 */
#ifndef BERNIE_CLOCK_PAINT_H
#define BERNIE_CLOCK_PAINT_H

#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

typedef enum ClockMetal {
    METAL_BRASS,
    METAL_GOLD,
    METAL_BRONZE,
    METAL_STEEL,
    METAL_BLUED,
    METAL_IRON,
    METAL_WALNUT,
    METAL_TEAL,
    METAL_CRIMSON,
    METAL_CREAM,
    METAL_STONE,
    METAL_SNOW,
    METAL_COUNT
} ClockMetal;

enum { TONE_GLINT, TONE_LIT, TONE_MID, TONE_SHADE, TONE_DEEP, TONE_COUNT };

typedef bool (*ClockInside)(float x, float y, const void *shape);     /* canvas pixels from the middle */

typedef struct ClockDisc { float x, y, r; } ClockDisc;
typedef struct ClockBar { float x0, y0, x1, y1, w0, w1; } ClockBar;    /* a thick line, its width running from w0 to w1, round ended */
typedef struct ClockBox { float x0, y0, x1, y1; } ClockBox;

bool clock_in_disc(float x, float y, const void *disc);
bool clock_in_bar(float x, float y, const void *bar);
bool clock_in_box(float x, float y, const void *box);

uint32_t clock_tone(ClockMetal metal, int tone);

/* Paints the part inside `inside` within the pixel bounds, bevelled. */
void clock_fill(ClockInside inside, const void *shape, ClockBox bounds, ClockMetal metal, int depth, int group);

void clock_disc(float x, float y, float r, ClockMetal metal, int depth, int group);
void clock_bar(float x0, float y0, float x1, float y1, float w0, float w1, ClockMetal metal, int depth, int group);
void clock_box(float x0, float y0, float x1, float y1, ClockMetal metal, int depth, int group);
/* One pixel. */
void clock_dot(float x, float y, ClockMetal metal, int tone, int depth, int group);

/* An iron post (or hanger) 5 px wide from screen row y0 down to y1, its middle on column x: what holds a thing up. */
void clock_post(SDL_Renderer *renderer, int x, int y0, int y1);

#endif /* BERNIE_CLOCK_PAINT_H */

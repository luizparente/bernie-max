/*
 * text_small.[ch] - The bitmap font (ui/font.h) at half its size: every pixel of a letter is half a screen-art pixel, so a line stands half as tall and half as wide as text.h's smallest.
 * It is for what has to be said over the action without covering it (the boss bar; the user, 2026-12-23: "reduce font size by half"). The window shows each art pixel as `scale` screen
 * pixels, and a letter's pixel takes half of them, rounded down and never less than one: on a surface at 1x (the headless shots) there is nothing to halve, so it is full size there.
 */
#ifndef BERNIE_TEXT_SMALL_H
#define BERNIE_TEXT_SMALL_H

#include <SDL.h>
#include <stdint.h>

/* The width of `text` in art pixels as it will be drawn. */
float text_small_width(SDL_Renderer *renderer, const char *text);

/* A line with its top-left at (x, y) in art pixels: `face` letters, `top` on their upper edges, an `ink` outline. */
void text_small_draw(SDL_Renderer *renderer, const char *text, float x, float y, uint32_t ink, uint32_t face, uint32_t top);

#endif /* BERNIE_TEXT_SMALL_H */

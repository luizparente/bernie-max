/*
 * menu_style.[ch] - What the screens that are not the game (the start menu, the
 * pause menu, the world map) draw with in common: the colours of the arcade's
 * frames and text, a filled rectangle with an alpha, a bordered panel, the
 * gold-gradient text style, and the small timing helpers of their animations.
 */
#ifndef BERNIE_MENU_STYLE_H
#define BERNIE_MENU_STYLE_H

#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

#include "render/text.h"

#define MENU_INK        0x0a1230u
#define MENU_GOLD       0xffd23fu
#define MENU_CREAM      0xfff6e9u
#define MENU_CYAN       0x3ff2ffu
#define MENU_RED        0xc4122fu
#define MENU_DARK_RED   0x6e0a22u

/* The rows of the gold lettering used for headings, top to bottom. */
extern const uint32_t k_menu_gold_rows[FONT_H];

/* A filled rectangle of whole pixels; `alpha` below 255 blends it over what is there. */
void menu_fill(SDL_Renderer *renderer, int x, int y, int w, int h, uint32_t rgb,
               int alpha);

/* Fraction of `seconds` since `start` has passed, 0..1. */
float menu_progress(float now, float start, float seconds);

/* A blinking thing is on for half of each `period`. */
bool menu_blink_on(float time, float period);

/* Fills a style's rows from the top colour to the bottom one. */
TextStyle menu_gradient(const uint32_t rows[FONT_H], uint32_t outline,
                        uint32_t extrude, int depth);

/* A page's line of keys, blinking, in the middle of a screen `view_w` wide. */
void menu_hint(SDL_Renderer *renderer, const char *text, int view_w, int y, float time);

/* A bordered panel: a gold line, a dark one and a red one outside, like the arcade's. */
void menu_panel(SDL_Renderer *renderer, int x, int y, int w, int h);

#endif /* BERNIE_MENU_STYLE_H */

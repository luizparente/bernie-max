/*
 * render_menu.h - Draws the start menu: its world (the game's own renderer) and
 * the title, the labels on the slabs and the controls page.
 */
#ifndef BERNIE_RENDER_MENU_H
#define BERNIE_RENDER_MENU_H

#include <SDL.h>

#include "presentation/fx.h"
#include "ui/menu.h"
#include "ui/pause.h"
#include "render/sprites.h"
#include "ui/title.h"

/*
 * What the menu draws that is not in the sprite atlas: the logo (title.h), one
 * texture for each letter, rebuilt in place while the shine passes over it.
 */
typedef struct MenuArt {
    Title title;
    SDL_Texture *letters[TITLE_MAX_LETTERS];
    bool lit[TITLE_MAX_LETTERS];        /* the texture shows the shine now */
    uint32_t *scratch;                  /* a letter's pixels, while the shine is on */
    int view_w;
} MenuArt;

/* Paints the logo for a screen `view_w` pixels wide. False on failure (nothing owned). */
bool menu_art_create(MenuArt *art, SDL_Renderer *renderer, int view_w);
void menu_art_destroy(MenuArt *art);

/*
 * Clears and draws one complete menu frame (without presenting it). `fx` is the
 * effects of the menu's world (fx_update() it after each menu_update()). Only
 * reads the menu (the art's textures are touched up for the shine).
 */
void render_menu(SDL_Renderer *renderer, const SpriteSheet *sheet, const Menu *menu,
                 const Fx *fx, MenuArt *art);

/*
 * The pause menu over a game frame that has just been drawn (render_game): the
 * scene dimmed, a panel with PAUSED and its entries (or the options, when they are open). Time is the pause's own
 * tick count, since the game's effects are frozen.
 */
void render_pause(SDL_Renderer *renderer, const SpriteSheet *sheet, const Pause *pause);

/* Fades the whole screen to black by `amount`, 0 (not at all) to 1 (black). */
void render_fade(SDL_Renderer *renderer, int view_w, float amount);

#endif /* BERNIE_RENDER_MENU_H */

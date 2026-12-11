/*
 * draw_icon.[ch] - Bernie as the game's icon: his head (the sprite he looks out of the biplane with) at a whole-number scale, nearest neighbour,
 * on a rounded plate of the winter dusk sky, so it reads on a light or a dark taskbar. Painted from the code like everything else: there is no
 * icon file in the repository. main.c gives it to the window (the taskbar, Alt-Tab, the window's corner), and tools/make_icon.c writes the same
 * picture at several sizes into a Windows .ico that the Windows build links into the executable (the icon Explorer shows for the file).
 */
#ifndef BERNIE_DRAW_ICON_H
#define BERNIE_DRAW_ICON_H

#include <SDL.h>

#define ICON_WINDOW_SIZE 64     /* what the window gets */
#define ICON_MIN_SIZE 16

/* An RGBA surface `size` x `size` (at least ICON_MIN_SIZE) with Bernie on it, or NULL if a surface cannot be made. Free it with SDL_FreeSurface. */
SDL_Surface *draw_icon_create(int size);

#endif /* BERNIE_DRAW_ICON_H */

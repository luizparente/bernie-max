/*
 * draw_room.[ch] - The room behind the action: the picture of the room (room_art.h) for
 *   the part the camera shows, and on it the lights that blink: the string on the window and
 *   the lights of the tree (in the living room; the other rooms have their own).
 */
#ifndef BERNIE_DRAW_ROOM_H
#define BERNIE_DRAW_ROOM_H

#include <SDL.h>

#include "render/sprites.h"

/* The room `room` of the house; `camera_px` is the camera's whole-pixel position; `time` the seconds the blinking runs on. */
void draw_room(SDL_Renderer *renderer, const SpriteSheet *sheet, HouseRoom room, int camera_px, float time);

/* What stands in front of Bernie (a banister he walks behind): drawn after him, over him; nothing when the room has none. */
void draw_room_front(SDL_Renderer *renderer, const SpriteSheet *sheet, HouseRoom room, int camera_px);

#endif /* BERNIE_DRAW_ROOM_H */

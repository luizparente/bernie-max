/*
 * room_art.h - A room of the house, painted: the whole room in one texture, built at start-up from
 *   the pieces of its world/room_<name>.c (house.h), each by its own painter (room_<thing>.c), back to front.
 *
 * Most pieces are outlined in a dark shade of their own colours, like the map's props; the wall,
 * the floor, the rugs and the ceiling lights (which paint light onto what is under them) are not.
 * Only the lights that blink are drawn at run time (draw_room.c), the rest is this picture. What is in front of
 * Bernie (a banister he walks behind) is a second picture, transparent where nothing is, drawn after him.
 */
#ifndef BERNIE_ROOM_ART_H
#define BERNIE_ROOM_ART_H

#include <SDL.h>
#include <stdbool.h>

#include "render/room_pen.h"
#include "world/house.h"

typedef struct RoomArt {
    SDL_Texture *texture;       /* the room: its cols * TILE_SIZE wide, a screen high */
    SDL_Texture *front;         /* what is painted in front of Bernie (RoomPiece.front), transparent elsewhere; NULL if nothing is */
    int width;
    int height;
    RoomLights lights;          /* what blinks: where, in what colour */
} RoomArt;

/*
 * Paints a room into a new surface (the caller frees it) and fills `lights`. NULL, after printing why,
 * when a surface cannot be made or `which` is not a room.
 */
SDL_Surface *room_art_paint(HouseRoom which, RoomLights *lights);

/* Which pieces of a list are painted: those behind Bernie, those in front of him, or all of them in order. */
typedef enum RoomLayer {
    ROOM_LAYER_BACK,
    ROOM_LAYER_FRONT,
    ROOM_LAYER_ALL
} RoomLayer;

/* The same for any list of `count` pieces on a room `cols` tiles wide (NULL too when a piece has no painter). */
SDL_Surface *room_art_paint_pieces(const RoomPiece *pieces, int count, int cols, RoomLayer layer, RoomLights *lights);

/* The texture(s) and the lights of a room; false (nothing left allocated) when it cannot be made. */
bool room_art_create(RoomArt *art, SDL_Renderer *renderer, HouseRoom which);

/* The same for any list of pieces. */
bool room_art_create_from(RoomArt *art, SDL_Renderer *renderer, const RoomPiece *pieces, int count, int cols);
void room_art_destroy(RoomArt *art);

#endif /* BERNIE_ROOM_ART_H */

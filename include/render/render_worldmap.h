/*
 * render_worldmap.h - Draws the world map: a framed board of moonlit snow under
 * the night sky, the paths across it as candy-cane trails, each stage a brick
 * slab with its number (a flag when it is cleared, a padlock while it is
 * closed), Bernie on his node or walking between two, the world's name above
 * and what the node under him is called below.
 */
#ifndef BERNIE_RENDER_WORLDMAP_H
#define BERNIE_RENDER_WORLDMAP_H

#include <SDL.h>
#include <stdbool.h>

#include "presentation/fx.h"
#include "render/sprites.h"
#include "ui/worldmap.h"

/* What the map draws that is not in the sprite atlas: the snow of the board. */
typedef struct WorldMapArt {
    SDL_Texture *board;
    int board_w;
    int board_h;
} WorldMapArt;

/* Paints the board. False on failure (nothing owned). */
bool worldmap_art_create(WorldMapArt *art, SDL_Renderer *renderer);
void worldmap_art_destroy(WorldMapArt *art);

/*
 * Clears and draws one complete map frame (without presenting it). `fx` is the
 * effects of the map's world (fx_update() it after each worldmap_update()).
 */
void render_worldmap(SDL_Renderer *renderer, const SpriteSheet *sheet,
                     const WorldMap *map, const Fx *fx, const WorldMapArt *art);

#endif /* BERNIE_RENDER_WORLDMAP_H */

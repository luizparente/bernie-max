/*
 * render_worldmap.h - Draws the world map, in the manner of Super Mario World's
 * overworld: an island of snow in a sparkling sea, a cliff along its south side,
 * a landmark for every stage, tan roads between round level markers (gold to
 * play, green with a flag when cleared, grey while the level is not built yet,
 * a dark, dim one while closed), and Bernie as a little half-size walker
 * who faces the way he goes. The world's name is on top and what the marker
 * under him is called is in a panel below.
 */
#ifndef BERNIE_RENDER_WORLDMAP_H
#define BERNIE_RENDER_WORLDMAP_H

#include <SDL.h>
#include <stdbool.h>

#include "presentation/fx.h"
#include "render/map_bernie.h"
#include "render/map_land.h"
#include "render/map_props.h"
#include "render/map_scenery.h"
#include "render/sprites.h"
#include "ui/worldmap.h"

/* What the map draws that is not in the sprite atlas: its land, its props, its little Bernie. */
typedef struct WorldMapArt {
    SDL_Texture *land;              /* the sea and the island, as wide as the screen */
    SDL_Texture *atlas;             /* the props and markers, then the mini Bernie frames */
    MapPropRect props[MAP_PROP_COUNT];
    SDL_Rect mini[MINI_FRAMES];
    MapPlacement scenery[MAP_SCENERY_MAX];
    int scenery_count;
    MapSparkle sparkles[MAP_SEA_SPARKLES];
    int view_w;
} WorldMapArt;

/* Paints everything for `world` on a screen `view_w` wide. False on failure (nothing owned). */
bool worldmap_art_create(WorldMapArt *art, SDL_Renderer *renderer, const WorldDef *world,
                         int view_w);
void worldmap_art_destroy(WorldMapArt *art);

/*
 * Clears and draws one complete map frame (without presenting it). `fx` is the
 * effects of the map's world (fx_update() it after each worldmap_update()).
 */
void render_worldmap(SDL_Renderer *renderer, const SpriteSheet *sheet,
                     const WorldMap *map, const Fx *fx, const WorldMapArt *art);

#endif /* BERNIE_RENDER_WORLDMAP_H */

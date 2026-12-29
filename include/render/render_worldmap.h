/*
 * render_worldmap.h - Draws the world map, in the manner of Super Mario World's
 * overworld: an island of snow in a sparkling sea, a cliff along its south side,
 * a landmark for every stage, tan roads between round level markers (gold to
 * play, green with a flag when cleared, grey while the level is not built yet,
 * a dark, dim one while closed), and Bernie as a little half-size walker
 * who faces the way he goes. The world's name is on a ribbon on top and what the marker
 * under him is called is in a panel below. It is alive: northern lights drift over it, the sea's crests roll, glints
 * run along the open roads, the cleared stages' flags wave, an arrow bobs over the stage he stands on, a
 * glint sweeps the title; and it is busy: gulls cross it, a whale spouts and a penguin drifts on a floe in the sea,
 * skaters circle the lake, elves trot along the roads, stars flash on the ice, a shooting star falls now and then,
 * cloud shadows drift over it, a pillar of light stands over the next stage, he kicks up snow as he walks (draw_map_*.h).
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
    SDL_Texture *aurora;            /* the northern lights: two periods side by side (map_aurora.h) */
    SDL_Texture *atlas;             /* the props and markers */
    SDL_Texture *bernie;            /* the mini Bernie's frames, in a row */
    MapPropRect props[MAP_PROP_COUNT];
    SDL_Rect mini[MINI_FRAMES];
    MapPlacement scenery[MAP_SCENERY_MAX];
    int scenery_count;
    MapSparkle sparkles[MAP_SEA_SPARKLES];
    MapSeaSpot sea_spots[MAP_SEA_SPOTS];        /* where whales and floes live */
    int view_w;
} WorldMapArt;

/* Paints everything for `world` on a screen `view_w` wide. False on failure (nothing owned). */
bool worldmap_art_create(WorldMapArt *art, SDL_Renderer *renderer, const WorldDef *world,
                         int view_w);
void worldmap_art_destroy(WorldMapArt *art);

/* Paints the little Bernie in `outfit` (worldmap_art_create() leaves him in his own clothes). False when it could not be done: he is as he was. */
bool worldmap_art_dress(WorldMapArt *art, SDL_Renderer *renderer, const Outfit *outfit);

/*
 * Clears and draws one complete map frame (without presenting it). `fx` is the
 * effects of the map's world (fx_update() it after each worldmap_update()).
 */
void render_worldmap(SDL_Renderer *renderer, const SpriteSheet *sheet,
                     const WorldMap *map, const Fx *fx, const WorldMapArt *art);

#endif /* BERNIE_RENDER_WORLDMAP_H */

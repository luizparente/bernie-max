/*
 * backdrop_workshop.[ch] - The scenery behind the Elf Workshop: the forest's own backdrop in the toy factory's night (the same painters for the sky and the
 *   mist, the same parallax strips, the same light from the upper right), three depths as the brief asks:
 *   far:  the night factory hall, a deep indigo wall under roof trusses with frosted skylights letting in cold moonlight;
 *   mid:  silhouettes of machines, boilers, stacks and shelves of toys with a few amber windows, and slowly turning brass cogs;
 *   near: brass pipes with pressure gauges, valve wheels and a string of coloured lights that twinkle.
 *   The factory warms toward the boiler hall (`heat`: every layer is tinted toward amber, in steps), the way the village dims toward its foundry.
 */
#ifndef BERNIE_BACKDROP_WORKSHOP_H
#define BERNIE_BACKDROP_WORKSHOP_H

#include <SDL.h>
#include <stdbool.h>

#include "render/backdrop.h"
#include "render/lighting.h"

enum {
    WORKSHOP_BACKDROP_LAYERS = 5,
    WORKSHOP_COG_KINDS = 2,         /* a big cog and a small one */
    WORKSHOP_COG_FRAMES = 6,        /* each turned through one tooth in this many steps */
    WORKSHOP_COGS = 6,              /* on the machines' strip */
    WORKSHOP_BULBS = 40             /* the string of lights on the pipes' strip */
};

/* How much of the camera's movement the machines follow. */
#define WORKSHOP_MACHINES_LAYER_PERCENT 28

typedef struct WorkshopBackdrop {
    SDL_Texture *sky;                                       /* the whole screen: the hall's wall */
    ParallaxLayer layers[WORKSHOP_BACKDROP_LAYERS];         /* skylights, mist, machines, steam, pipes */
    SDL_Texture *cogs[WORKSHOP_COG_KINDS][WORKSHOP_COG_FRAMES];
    int cog_x[WORKSHOP_COGS];                               /* on the machines' strip: the middle, and... */
    int cog_y[WORKSHOP_COGS];
    int cog_kind[WORKSHOP_COGS];
    int cog_dir[WORKSHOP_COGS];                             /* ...which way it turns */
    int bulb_x[WORKSHOP_BULBS];                             /* on the pipes' strip */
    int bulb_y[WORKSHOP_BULBS];
    int bulb_count;
    int view_w;
} WorkshopBackdrop;

/* Paints it for a screen `view_w` wide. On failure nothing is left allocated. */
bool backdrop_workshop_create(WorkshopBackdrop *backdrop, SDL_Renderer *renderer, int view_w);
void backdrop_workshop_destroy(WorkshopBackdrop *backdrop);

/* Draws it all: `heat` 0 (the loading dock) to 100 (the boiler hall) tints it toward amber; `lamps` 1 (lit) .. 0 (out) scales the glow of its bulbs (the machinery winding down). */
void backdrop_workshop_draw(SDL_Renderer *renderer, const WorkshopBackdrop *backdrop, const Lighting *lighting, int camera_px, float time, int heat, float lamps);

#endif /* BERNIE_BACKDROP_WORKSHOP_H */

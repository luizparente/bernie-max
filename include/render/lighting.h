/*
 * lighting.h - Soft light, kept pixel-art: glows and the screen vignette.
 *
 * A glow is a radial falloff quantised to a handful of brightness bands with
 * ordered dithering where they meet, drawn additively, so a moon or a window
 * seems to bloom without a single smooth gradient on screen. The vignette
 * darkens the corners the same way.
 */
#ifndef BERNIE_LIGHTING_H
#define BERNIE_LIGHTING_H

#include <SDL.h>
#include <stdbool.h>

typedef enum GlowKind {
    GLOW_MOON,      /* big, cool: the moon's halo */
    GLOW_WARM,      /* lit windows */
    GLOW_GOLD,      /* the goal's star */
    GLOW_ICE,       /* a flying snowball */
    GLOW_PRESENT_0, /* a floating present: one per wrapping (PRESENT_VARIANTS) */
    GLOW_PRESENT_1,
    GLOW_PRESENT_2,
    GLOW_EVIL_EYE,  /* a snowman's glaring eye, and the ball it has thrown */
    GLOW_EVIL_AURA, /* the red cast of both on the snow around its face */
    GLOW_EMBER,     /* a crack in the cave's rock, an ember: small, orange */
    GLOW_FIRE,      /* the Fire Lantern's fireball and what it lights: bright, orange-gold */
    GLOW_LAVA,      /* a lake of lava: wide, red-orange */
    GLOW_SPIRIT,    /* the Winter Staff's smouldering light: cyan, wide, soft */
    GLOW_GHOST,     /* the Ghost Bow and its arrow: exactly a present's glow, in ghostly green */
    GLOW_LAMP_OUTER, /* a small flame's light (draw_flame_light), the radius the old lamp glow had: an ember-red rim... */
    GLOW_LAMP_MID,   /* ...an amber body... */
    GLOW_LAMP_CORE,  /* ...and a white-gold heart (eight brightness steps each, finer than the others) */
    GLOW_TORCH_OUTER, /* the same three layers at the torch's radius (the old fire glow's) */
    GLOW_TORCH_MID,
    GLOW_TORCH_CORE,
    GLOW_COUNT
} GlowKind;

typedef struct Lighting {
    SDL_Texture *glow[GLOW_COUNT];
    int glow_radius[GLOW_COUNT];
    SDL_Texture *vignette;
} Lighting;

/* Builds the textures; `view_w` is the logical screen width. */
bool lighting_create(Lighting *lighting, SDL_Renderer *renderer, int view_w);
void lighting_destroy(Lighting *lighting);

/* Adds a glow centred on (x, y); `strength` 0..255. */
void lighting_glow(SDL_Renderer *renderer, const Lighting *lighting,
                   GlowKind kind, int x, int y, int strength);

/*
 * Darkens the screen's corners. Draw it over the backdrop and under the
 * characters: its dither is fixed to the screen, so on top of a sprite it
 * would show as spots on whatever walks near an edge.
 */
void lighting_vignette(SDL_Renderer *renderer, const Lighting *lighting);

#endif /* BERNIE_LIGHTING_H */

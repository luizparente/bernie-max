/*
 * config.h - Global, compile-time constants shared by every module.
 */
#ifndef BERNIE_CONFIG_H
#define BERNIE_CONFIG_H

#define GAME_TITLE "Bernie Max and the Rescue of Santa Claus"

enum {
    /*
     * Logical resolution, similar to 80's arcade boards. The height is fixed;
     * the width grows with the screen's aspect ratio (see view.h) but never
     * drops below MIN_SCREEN_W.
     */
    SCREEN_H = 224,
    MIN_SCREEN_W = 256,
    MAX_SCREEN_W = 1024,
    TILE_SIZE = 16,         /* world grid cell, in pixels */
    TICKS_PER_SECOND = 60   /* fixed simulation rate */
};

/* Duration of one simulation tick, in seconds. */
#define TICK_DT (1.0f / (float)TICKS_PER_SECOND)

#endif /* BERNIE_CONFIG_H */

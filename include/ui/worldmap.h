/*
 * worldmap.h - The map screen: Bernie walks between the stages of a world.
 *
 * The map is drawn from a WorldDef (worlds.h, the graph) and the player's
 * Progress (progress.h, what is open). Bernie stands on a node; Left, Right, Up
 * and Down walk him along the path that leaves it that way, if it is open, and
 * he can turn back half way. Enter, jump or punch on a node that carries a stage
 * chooses it: he hops, the screen fades, and the outcome becomes
 * WORLDMAP_OUTCOME_ENTER with worldmap_stage() saying which. Esc goes back to the
 * start menu. Nothing else is on the map: no keys that the menu does not have.
 *
 * Bernie is the game's own Player in a Game of blank tiles (so the hop for joy
 * and its sound and dust are the real ones), but here his position is set by the
 * map, not by physics: game_update() is never run on it. The map draws him as
 * the little half-size Bernie, facing the way he walks (worldmap_heading). The
 * board is MAP_BOARD_W wide and sits centred on the screen; the sea runs on to
 * the edges of a wider one.
 *
 * Bends (worlds.h) are walked through without stopping. A stage that is
 * `coming_soon` can be walked to but not chosen.
 *
 * When he comes back from a stage the caller says what happened
 * (worldmap_stage_cleared): the node turns to "cleared" and the paths it opens
 * draw themselves in, after a short pause. No SDL.
 */
#ifndef BERNIE_WORLDMAP_H
#define BERNIE_WORLDMAP_H

#include <stdbool.h>

#include "core/geometry.h"
#include "core/input.h"
#include "world/game.h"
#include "world/progress.h"
#include "world/stage.h"
#include "world/worlds.h"

typedef enum WorldMapOutcome {
    WORLDMAP_OUTCOME_NONE,      /* still choosing */
    WORLDMAP_OUTCOME_ENTER,     /* a stage was chosen: worldmap_stage() */
    WORLDMAP_OUTCOME_MENU       /* back to the start menu */
} WorldMapOutcome;

/* What happened in the last update (bits of WorldMap.events), for the sounds. */
enum {
    WORLDMAP_EVENT_STEP = 1,        /* he sets off along a path */
    WORLDMAP_EVENT_ARRIVE = 2,      /* ...and reaches a node */
    WORLDMAP_EVENT_BLOCKED = 4,     /* a path that is still closed, or a stage not built yet */
    WORLDMAP_EVENT_ENTER = 8,       /* a stage was chosen */
    WORLDMAP_EVENT_BACK = 16,       /* Esc: leaving for the menu */
    WORLDMAP_EVENT_UNLOCK = 32      /* a path starts to open */
};

enum {
    WORLDMAP_REVEAL_DONE = 1 << 20  /* WorldMap.reveal of a node that shows in full */
};

typedef struct WorldMap {
    const WorldDef *def;
    StageList stages;
    Progress progress;
    bool open[MAP_MAX_NODES];       /* world_open_nodes() of the progress */
    int reveal[MAP_MAX_NODES];      /* ticks since the node opened (negative: not yet),
                                     * or WORLDMAP_REVEAL_DONE once it shows in full */

    Game world;                     /* Bernie, in blank tiles */
    int view_w;
    int offset_x;                   /* screen x of the board's left edge */

    MapDir heading;                 /* the way he last walked (down while he has not) */
    int node;                       /* where he stands, or the node he set off from */
    int to;                         /* the node he is walking to, or MAP_NO_NODE */
    float walked;                   /* px along the path to `to` */
    float path_length;
    int hop_ticks;                  /* since he hopped for joy at choosing (0: not) */

    int ticks;                      /* since the map opened */
    int wait_ticks;                 /* ticks before it takes any key (just back from a stage) */
    int leaving_ticks;              /* since a stage was chosen, or Esc (0: not yet) */
    WorldMapOutcome leaving;
    WorldMapOutcome outcome;        /* NONE until the fade is over */
    int chosen;                     /* the node a stage was chosen on */
    unsigned events;                /* WORLDMAP_EVENT_* of the last update */
} WorldMap;

/*
 * Builds the map of `def` for a screen `view_w` wide with `progress`. Bernie
 * waits on the node of the last stage played, or else the world's start.
 * False on failure (nothing owned). `def` and the stage list must outlive it.
 */
bool worldmap_init(WorldMap *map, const WorldDef *def, const StageList *stages,
                   const Progress *progress, int view_w);
void worldmap_free(WorldMap *map);

/* One tick. `escape`: Esc went down. */
void worldmap_update(WorldMap *map, const Input *input, bool escape);

/* The stage chosen, once the outcome is ENTER. */
int worldmap_stage(const WorldMap *map);

/* Back on the map after a stage that was not cleared (left from the pause menu). */
void worldmap_resume(WorldMap *map);

/*
 * He flew on from the stage he chose into `stage` (the lake's plane carries him into Aurora Ridge, housewalk.h): from now on he is
 * standing on ITS node, when he comes back to the map (worldmap_resume, worldmap_stage_cleared). A stage that is not on the map changes nothing.
 */
void worldmap_stage_reached(WorldMap *map, int stage);

/*
 * Back on the map after clearing `stage`: it is marked cleared, Bernie stands on
 * its node, and the nodes and paths it opens draw themselves in once the pause
 * is over. Also does what worldmap_resume() does.
 */
void worldmap_stage_cleared(WorldMap *map, int stage);

/*
 * The money he has, shown in the corner of the map: it is the money of the map's own game (`world.money`), which
 * effects and the renderer read like any other game's. Set it when the map opens and after every stage played.
 */
void worldmap_set_money(WorldMap *map, int money);

/* What the player has done so far (to save). */
const Progress *worldmap_progress(const WorldMap *map);

/* Where a node's feet are, in world (= screen, the camera never moves) pixels. */
Vec2 worldmap_node_feet(const WorldMap *map, int node);

/* Where Bernie's feet are now: on a node, or part way along a path. */
Vec2 worldmap_bernie_feet(const WorldMap *map);

/* The way he walks now, or last walked: the little Bernie faces that way. */
MapDir worldmap_heading(const WorldMap *map);

/*
 * The node the screen's caption is about: where he stands, or the stage he is
 * heading for (bends on the way are looked through).
 */
int worldmap_focus_node(const WorldMap *map);

/* How much of a node (and of the path that leads to it) shows, 0..1. */
float worldmap_reveal(const WorldMap *map, int node);

bool worldmap_standing(const WorldMap *map);

/* 0 (clear) .. 1 (black): the fade as the map is left. */
float worldmap_fade(const WorldMap *map);

/*
 * The sounds of a tick's events (WORLDMAP_EVENT_* bits); a hop's own jump
 * sound comes from sfx.h, which hears it from the map's world. Writes at most
 * `capacity` to `out` and returns how many.
 */
struct SoundEvent;
int worldmap_event_sounds(unsigned events, struct SoundEvent *out, int capacity);

#endif /* BERNIE_WORLDMAP_H */

/*
 * witch.h - The witch on her broom, at the very end of Aurora Ridge (the user, 2026-12-10: "a witch flying on her broom at the very end. She passes
 * by, gives her evil laugh, and flies off, not attacking Bernie").
 *
 * She is a scene, not a foe: nothing she does touches the plane. When the screen's right edge comes WITCH_LEAD_PX before the finish gate she
 * starts, and she follows a script in the screen's own coordinates (so it is the same whatever the plane's throttle): in from beyond the right
 * edge, small and far off, swooping down and towards the camera across the sky, a loop-the-loop right in front of the plane as she cackles, and
 * away up and out at the left, small again. Her size grows to WITCH_SCALE_NEAR as she passes and shrinks again (she flies towards us and away).
 * `witch_path` is that script, a pure function of the time; the pose (how far her head is thrown back, her mouth, the heaving of her shoulders)
 * comes from the laugh's own clock (WITCH_LAUGH_*, WITCH_HA_*), which the voice is made to match. No SDL.
 */
#ifndef BERNIE_WITCH_H
#define BERNIE_WITCH_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"

/* What happened in the last tick (bits of Witch.events), for the effects and the sounds. */
enum {
    WITCH_EVENT_ENTER = 1,      /* she shows at the right edge on her broom: a whoosh */
    WITCH_EVENT_PASS = 2,       /* she is closest, flying by the plane: a whoosh */
    WITCH_EVENT_LAUGH = 4,      /* the laugh begins */
    WITCH_EVENT_HA = 8,         /* one "ha" of it: her head snaps back, her shoulders heave, a spray of sparks */
    WITCH_EVENT_GONE = 16       /* she has flown off at the left */
};

typedef struct Witch {
    bool started;
    bool gone;
    float time;             /* seconds since she started */
    Vec2 pos;               /* her middle, in screen pixels (from the screen's left edge, from its top) */
    float heading;          /* radians, the way she flies, not wrapped (a loop turns it all the way round and on) */
    float scale;            /* 1 is a broom about 50 px long */
    float laugh;            /* 0 .. 1: how far into the laugh she is gone (head thrown back, mouth wide) */
    float ha;               /* 0 .. 1: the heave of the last "ha", dying away */
    int has;                /* "ha"s so far */
    uint8_t events;
} Witch;

/* Where she is on the script `seconds` into it, for a screen `view_w` wide: her middle in screen pixels, the way she flies (radians, wrapped) and her size. */
typedef struct WitchPath {
    Vec2 pos;
    float heading;
    float scale;
} WitchPath;

WitchPath witch_path(float seconds, float view_w);

/* Waiting at the end of the sky. */
void witch_init(Witch *witch);

/* She sets off (once: a witch that has started or has gone does not start again). */
void witch_start(Witch *witch);

/* One tick of her pass, for a screen `view_w` wide. */
void witch_update(Witch *witch, float view_w);

/* True from her start to her going. */
bool witch_flying(const Witch *witch);

/*
 * A point `(dx, dy)` of her picture (it faces right, y down, the middle of the broom at 0, 0, at her size 1) in screen pixels now: scaled, turned the
 * way she flies and mirrored so that she flies upright to the left (the painter and the effects both place things by it).
 */
Vec2 witch_point(const Witch *witch, float dx, float dy);

/* Seconds since the laugh began (negative before it, past WITCH_LAUGH_SECONDS after it). */
float witch_laugh_clock(const Witch *witch);

#endif /* BERNIE_WITCH_H */

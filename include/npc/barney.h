/*
 * barney.[ch] - Barney, Bernie's jack russell (the user, 2026-12-31): one of the dogs shut in the Snow Fort's cells, and from then on his companion for good, as Claire is.
 *
 * The computer plays him, like her, but he is no `Player`: a small dog who knows the way (npc/dog_path.h) and takes it, along the ground, up a ladder, or in a leap. He is after coins:
 * any coin in the level that he can be at before it is gone, on the screen or far off it ("he goes after them wherever they are, and goes as far as he needs to catch them"), the one he
 * can have soonest first; the money is Bernie's. With none about he comes back and keeps beside Bernie, trotting when he is near and galloping when he is not. Where there is no way to
 * Bernie, or he has fallen out of the world, he comes back as she does (npc/companion.h): running in from the edge of the screen, or hopping in beside him if he is in sight.
 * Creatures do not mind him nor he them, and nothing hurts him.
 *
 * Until the two have talked (world/game_barney_talk.h) he stays where he was set free. No SDL.
 */
#ifndef BERNIE_BARNEY_H
#define BERNIE_BARNEY_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "items/coins.h"
#include "npc/companion.h"
#include "npc/dog_path.h"
#include "world/tilemap.h"

enum {
    BARNEY_EVENT_YIP = 1,       /* he has seen a coin and is off after it */
    BARNEY_EVENT_LEAP = 2,
    BARNEY_EVENT_LAND = 4,
    BARNEY_EVENT_REJOIN = 8     /* he has just hopped in beside Bernie */
};

typedef enum BarneyMotion {
    BARNEY_GROUND,              /* standing or running */
    BARNEY_CLIMB,               /* on a ladder */
    BARNEY_LEAP,                /* on the arc of a leap */
    BARNEY_DROP,                /* falling: the floor has gone from under him, or he is set down in the air */
    BARNEY_SEAT                 /* in Santa's sleigh: the scene moves him */
} BarneyMotion;

typedef struct Barney {
    bool present;               /* he is in this level, out of the cell */
    bool met;                   /* they have talked: he is Bernie's for good (carry.h) */
    float free_time;            /* seconds since the cell broke, until they talk */
    Vec2 feet;                  /* bottom middle */
    Facing facing;
    BarneyMotion motion;
    float speed;                /* px/s along the ground */
    float vel_y;                /* px/s, in the air */
    DogPath path;               /* the way he is taking... */
    int step;                   /* ...and the step he is at */
    Vec2 leap_from, leap_to;
    float leap_rise, leap_time;
    float think;                /* seconds to his next look round */
    Vec2 leader;                /* where Bernie's feet last stood on something */
    bool chasing;               /* after a coin */
    bool following;             /* on his way to Bernie */
    bool galloping;
    float lost_time;            /* seconds there has been no way to Bernie */
    float yip_gap, yip_time;
    float ran;                  /* px covered so far: his legs go by it */
    float idle;                 /* seconds he has stood still */
    Vec2 from;                  /* where he was when he last hopped in (for the puff there) */
    uint32_t events;            /* BARNEY_EVENT_* of the last tick */
} Barney;

/* What he needs to know (the game fills it in). */
typedef struct BarneySenses {
    Vec2 leader_feet;           /* bottom middle of Bernie */
    int leader_facing;          /* -1 or +1 */
    bool leader_grounded;
    bool leader_out;            /* he is out of the game for now (a fall) */
    CompanionView view;
    const CoinPool *coins;
} BarneySenses;

/* His box, and the one he takes coins with: his head reaches out of the first. */
Rect barney_rect(const Barney *barney);
Rect barney_reach(const Barney *barney);

/* Sets him down with his feet at `feet`, standing still. `met`: they know each other. */
void barney_init(Barney *barney, Vec2 feet, Facing facing, bool met);

/* Sets him beside Bernie, on the side he is not facing if there is a floor there; with none about, in the air where Bernie is, to fall as he does. */
void barney_place(Barney *barney, const TileMap *map, const BarneySenses *senses);

/* One tick on his own. */
void barney_update(Barney *barney, const TileMap *map, const BarneySenses *senses);

/* He stands and looks at Bernie: until they have talked. */
void barney_wait(Barney *barney, float leader_x);

/* `u` (0..1) of a hop from where he stood when it began to his place in the sleigh; he sits there from 1 on. */
void barney_take_seat(Barney *barney, Vec2 seat, float hop_height, float u);

#endif /* BERNIE_BARNEY_H */

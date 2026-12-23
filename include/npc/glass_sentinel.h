/*
 * glass_sentinel.h - The Glass Sentinels of the Snow Queen's Halls: a towering statue of clear and frosted glass in a long coat of mail, a faceted helm, a glass halberd and a pale light in its chest.
 *
 * The tough one. It marches in slow heavy steps about the place it began (SENTINEL_PATROL_PX) and stands a moment at each end. When he is within SENTINEL_SIGHT_PX along its floor it turns to him and
 * plants its halberd for SENTINEL_PLANT_TIME while its chest brightens (the warning, a deep chime), then stamps: a ripple of cracks runs across the mirror floor from its foot (SENTINEL_RIPPLE_PX);
 * he jumps it. It takes SENTINEL_HITS blows: each but the last throws it back (harmless and shielded while it reels), the last flings it (fling.h). The Icy Sword freezes it. No SDL.
 */
#ifndef BERNIE_GLASS_SENTINEL_H
#define BERNIE_GLASS_SENTINEL_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum SentinelState {
    SENTINEL_MARCHING,
    SENTINEL_PLANTING,      /* the halberd planted, the chest brightening: the telegraph */
    SENTINEL_STAMPING,
    SENTINEL_RECOVERING,
    SENTINEL_IDLE,
    SENTINEL_HURT,
    SENTINEL_FLUNG
} SentinelState;

enum {
    SENTINEL_EVENT_STEP = 1,
    SENTINEL_EVENT_PLANT = 2,       /* the deep chime */
    SENTINEL_EVENT_STAMP = 4,       /* the stamp: the cracks start out */
    SENTINEL_EVENT_HURT = 8,
    SENTINEL_EVENT_STRUCK = 16,
    SENTINEL_EVENT_FROZEN = 32,
    SENTINEL_EVENT_THAWED = 64
};

/* The drawings, in the order of render/sentinel_art.c. */
enum {
    SENTINEL_FRAME_MARCH = 0, SENTINEL_MARCH_FRAMES = 6,
    SENTINEL_FRAME_PLANT = 6, SENTINEL_PLANT_FRAMES = 4,
    SENTINEL_FRAME_STAMP = 10, SENTINEL_STAMP_FRAMES = 5,
    SENTINEL_FRAME_RECOVER = 15,
    SENTINEL_FRAME_IDLE = 16, SENTINEL_IDLE_FRAMES = 2,
    SENTINEL_FRAME_HIT = 18, SENTINEL_HIT_FRAMES = 2,
    SENTINEL_FRAME_COUNT = 20
};

typedef struct GlassSentinel {
    bool active;
    SentinelState state;
    Body body;
    int facing;             /* -1 or +1 */
    float walk_distance;    /* px marched: the stride's phase */
    float timer;            /* seconds in the state, or flown (flung) */
    float ripple;           /* px the stamp's crack ripple has run from its foot (0: none) */
    float frozen;           /* seconds of ice left (freeze.h) */
    int hits_left;
    float home_x;
    float next_step;
    float rest;             /* seconds before it may plant again */
    uint8_t events;
} GlassSentinel;

typedef struct GlassSentinelField {
    FlingScreen screen;
    GlassSentinel items[MAX_GLASS_SENTINELS];
} GlassSentinelField;

void glass_sentinels_clear(GlassSentinelField *field);

/* Puts one with its feet at `feet`. False when the field is full. */
bool glass_sentinels_add(GlassSentinelField *field, Vec2 feet, Facing facing);

/* Sentinels along the floor from `first_col` to `last_col`, SENTINEL_GAP_MIN_COLS..MAX apart (times `gap_percent`/100), on flat firm floor with air for their height; added to those there. How many. */
int glass_sentinels_place(GlassSentinelField *field, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

/* One tick. `him` is his box. */
void glass_sentinels_update(GlassSentinelField *field, const TileMap *map, Rect him);

Rect glass_sentinel_rect(const GlassSentinel *sentinel);

/* A blow on every sentinel overlapping `area`: the first ones throw it back (HURT), the last flings (toward `dir`). How many were struck either way. */
int glass_sentinels_strike(GlassSentinelField *field, Rect area, int dir);
int glass_sentinels_freeze(GlassSentinelField *field, Rect area);

/* The first unfrozen sentinel (not reeling or flung) touching `body`, or whose crack ripple is under its feet; -1 for none. `push` (when not NULL) gets the way it shoves him. */
int glass_sentinels_touching(const GlassSentinelField *field, Rect body, int *push);
int glass_sentinels_count(const GlassSentinelField *field);

/* Which drawing it wears now (SENTINEL_FRAME_*). */
int glass_sentinel_frame(const GlassSentinel *sentinel);

/* How bright its chest burns, 0 .. 3. */
int glass_sentinel_glow(const GlassSentinel *sentinel);

#endif /* BERNIE_GLASS_SENTINEL_H */

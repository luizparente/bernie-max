/*
 * level_limits.c - What the jump can clear, so no generated size is ever
 *   impossible (declared in levelgen.h).
 */
#include <math.h>

#include "core/config.h"
#include "world/levelgen.h"

/* Adding a hair before floor/ceil keeps float noise from costing a tile. */
#define TILE_ROUNDING_SLACK 0.01f

/* A full-height jump from flat ground to flat ground keeps Bernie airborne this
 * long, covering this much ground at top speed. */
#define JUMP_AIR_TIME   (2.0f * PLAYER_JUMP_APEX_TIME)

#define JUMP_TRAVEL_PX  (PLAYER_MAX_SPEED * JUMP_AIR_TIME)

/* He can take off with his body hanging this far over the lip (the floor holds
 * him while any of him is on it), but a pit sized to that exact limit would
 * demand pixel-perfect timing. This much of it is kept in reserve. */
#define PIT_TIMING_RESERVE_PX 18.0f

/* Only this share of the jump height counts when judging what he can climb. */
#define CLIMB_SAFETY 0.8f

int level_limit_pit_cols(void)
{
    const float reach = JUMP_TRAVEL_PX + PLAYER_WIDTH - PIT_TIMING_RESERVE_PX;
    return (int)floorf(reach / (float)TILE_SIZE + TILE_ROUNDING_SLACK);
}

int level_limit_climb_rows(void)
{
    const float height = PLAYER_JUMP_HEIGHT * CLIMB_SAFETY;
    return (int)floorf(height / (float)TILE_SIZE + TILE_ROUNDING_SLACK);
}

int level_limit_recovery_cols(void)
{
    return (int)ceilf(JUMP_TRAVEL_PX / (float)TILE_SIZE - TILE_ROUNDING_SLACK);
}

#include "world/debris.h"

#include <math.h>
#include <stddef.h>

#include "core/config.h"

#define RNG_SEED 0x2545F491u

void debris_pool_clear(DebrisPool *pool)
{
    *pool = (DebrisPool){ .rng = { RNG_SEED } };    /* all slots inactive */
}

static Debris *find_free_slot(DebrisPool *pool)
{
    for (int i = 0; i < MAX_DEBRIS; i++) {
        if (!pool->items[i].active) {
            return &pool->items[i];
        }
    }
    return NULL;
}

int debris_burst_tile(DebrisPool *pool, int col, int row, TileType type)
{
    const float tile = (float)TILE_SIZE;
    const float piece = tile / (float)DEBRIS_GRID;
    int created = 0;

    if (type == TILE_PRESENT && pool->present_count < DEBRIS_PRESENT_LOG) {
        pool->presents[pool->present_count++] =
            (Vec2){ ((float)col + 0.5f) * tile, ((float)row + 0.5f) * tile };
    }
    for (int pr = 0; pr < DEBRIS_GRID; pr++) {
        for (int pc = 0; pc < DEBRIS_GRID; pc++) {
            Debris *d = find_free_slot(pool);
            if (d == NULL) {
                return created;
            }

            /* Offset of this piece's centre from the tile's centre. */
            const float off_x = ((float)pc + 0.5f) * piece - tile / 2.0f;
            const float off_y = ((float)pr + 0.5f) * piece - tile / 2.0f;

            d->active = true;
            d->source = DEBRIS_FROM_TILE;
            d->tile = type;
            d->piece_col = pc;
            d->piece_row = pr;
            d->pos.x = (float)col * tile + tile / 2.0f + off_x;
            d->pos.y = (float)row * tile + tile / 2.0f + off_y;
            /* Pieces fan outward; the upper ones are thrown highest. */
            d->vel.x = off_x * DEBRIS_SPREAD +
                       rng_float(&pool->rng, -DEBRIS_JITTER_X, DEBRIS_JITTER_X);
            d->vel.y = -DEBRIS_POP_SPEED + off_y * DEBRIS_POP_SLOPE +
                       rng_float(&pool->rng, -DEBRIS_JITTER_Y, DEBRIS_JITTER_Y);
            d->spin = rng_float(&pool->rng, DEBRIS_SPIN_MIN, DEBRIS_SPIN_MAX) *
                      (off_x < 0.0f ? -1.0f : 1.0f);
            d->age = 0.0f;
            created++;
        }
    }
    return created;
}

int debris_burst_cane(DebrisPool *pool, Vec2 centre)
{
    const float piece = (float)TILE_SIZE / (float)DEBRIS_GRID;
    const float width = piece * (float)CANE_PIECE_COLS;
    const float height = piece * (float)CANE_PIECE_ROWS;
    int created = 0;

    for (int pr = 0; pr < CANE_PIECE_ROWS; pr++) {
        for (int pc = 0; pc < CANE_PIECE_COLS; pc++) {
            Debris *d = find_free_slot(pool);
            if (d == NULL) {
                return created;
            }
            const float off_x = ((float)pc + 0.5f) * piece - width / 2.0f;
            const float off_y = ((float)pr + 0.5f) * piece - height / 2.0f;

            d->active = true;
            d->source = DEBRIS_FROM_CANE;
            d->tile = TILE_EMPTY;
            d->piece_col = pc;
            d->piece_row = pr;
            d->pos = (Vec2){ centre.x + off_x, centre.y + off_y };
            d->vel.x = off_x * DEBRIS_SPREAD * 1.6f +
                       rng_float(&pool->rng, -DEBRIS_JITTER_X, DEBRIS_JITTER_X);
            d->vel.y = -DEBRIS_POP_SPEED * 0.8f + off_y * DEBRIS_POP_SLOPE +
                       rng_float(&pool->rng, -DEBRIS_JITTER_Y, DEBRIS_JITTER_Y);
            d->spin = rng_float(&pool->rng, DEBRIS_SPIN_MIN, DEBRIS_SPIN_MAX) *
                      (off_x < 0.0f ? -1.0f : 1.0f);
            d->age = 0.0f;
            created++;
        }
    }
    return created;
}

int debris_take_present_breaks(DebrisPool *pool, Vec2 *out, int capacity)
{
    int taken = 0;
    for (; taken < pool->present_count && taken < capacity; taken++) {
        out[taken] = pool->presents[taken];
    }
    pool->present_count = 0;
    return taken;
}

int debris_pool_active_count(const DebrisPool *pool)
{
    int count = 0;
    for (int i = 0; i < MAX_DEBRIS; i++) {
        count += pool->items[i].active ? 1 : 0;
    }
    return count;
}

void debris_pool_update(DebrisPool *pool)
{
    for (int i = 0; i < MAX_DEBRIS; i++) {
        Debris *d = &pool->items[i];
        if (!d->active) {
            continue;
        }

        d->age += TICK_DT;
        if (d->age >= DEBRIS_LIFETIME) {
            d->active = false;
            continue;
        }

        /* Constant acceleration, integrated exactly: x += v*dt + g*dt^2 / 2. */
        d->pos.x += d->vel.x * TICK_DT;
        d->pos.y += d->vel.y * TICK_DT +
                    0.5f * GRAVITY * TICK_DT * TICK_DT;
        d->vel.y += GRAVITY * TICK_DT;
    }
}

int debris_quarter_turns(const Debris *debris)
{
    const int turns = (int)floorf(debris->age * debris->spin);
    return ((turns % 4) + 4) % 4;
}

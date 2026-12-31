/*
 * villager.[ch] - The gingerbread folk of Gingerbread Village (see villager.h).
 */
#include "npc/villager.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"

#define VILLAGER_STREAM 0x51B1A6E3u
#define HOP_TIME        0.45f      /* seconds a cheer lasts */

void villagers_clear(VillagerField *villagers)
{
    memset(villagers, 0, sizeof *villagers);
}

bool villagers_add(VillagerField *villagers, Vec2 feet, int variant)
{
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        Villager *villager = &villagers->items[i];
        if (!villager->active) {
            *villager = (Villager){ .active = true, .state = VILLAGER_ICED, .feet = feet, .variant = variant % VILLAGER_VARIANTS };
            return true;
        }
    }
    return false;
}

Rect villager_rect(const Villager *villager)
{
    const float width = villager->barney ? BARNEY_CELL_WIDTH : VILLAGER_WIDTH;
    return (Rect){ villager->feet.x - width / 2.0f, villager->feet.y - VILLAGER_HEIGHT, width, VILLAGER_HEIGHT };
}

/* ---- Placement ---------------------------------------------------------- */

static int street_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_get(map, col, row) == TILE_GROUND || tilemap_get(map, col, row) == TILE_BRICK) {
            return row;
        }
    }
    return -1;
}

static bool spot_is_good(const TileMap *map, int col, int *surface)
{
    const int row = street_row(map, col);
    if (row < 0) {
        return false;
    }
    for (int dc = -1; dc <= 1; dc++) {
        if (street_row(map, col + dc) != row) {
            return false;
        }
        for (int up = 1; up <= VILLAGER_AIR_ROWS; up++) {
            if (row - up < 0 || tilemap_get(map, col + dc, row - up) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *surface = row;
    return true;
}

int villagers_place(VillagerField *villagers, const TileMap *map, uint32_t seed, int first_col, int last_col, int count)
{
    villagers_clear(villagers);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ VILLAGER_STREAM));
    int placed = 0;
    const int span = (last_col - first_col + 1) / (count > 0 ? count : 1);
    for (int part = 0; part < count && span > 0; part++) {
        const int low = first_col + part * span;
        const int middle = low + span / 2;
        for (int step = 0; step < span; step++) {
            const int col = middle + (step % 2 == 0 ? step / 2 : -(step + 1) / 2);
            int row;
            if (col >= low && col < low + span && spot_is_good(map, col, &row)) {
                if (villagers_add(villagers, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) }, rng_range(&rng, 0, VILLAGER_VARIANTS - 1))) {
                    placed++;
                }
                break;
            }
        }
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

void villagers_update(VillagerField *villagers)
{
    villagers->reward_event = false;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        Villager *villager = &villagers->items[i];
        if (!villager->active) {
            continue;
        }
        villager->events = 0;
        villager->timer += TICK_DT;
        if (villager->state == VILLAGER_CRACKING && villager->timer >= VILLAGER_CRACK_TIME) {
            villager->state = VILLAGER_FREE;
            villager->timer = 0.0f;
            villager->events |= VILLAGER_EVENT_FREED;
        } else if (villager->state == VILLAGER_FREE && !villager->barney && villager->timer >= VILLAGER_CHEER_GAP) {
            villager->timer = 0.0f;
            villager->events |= VILLAGER_EVENT_CHEER;
        }
    }
}

int villagers_swirl(VillagerField *villagers, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        Villager *villager = &villagers->items[i];
        if (villager->active && villager->state == VILLAGER_ICED && rect_overlaps(villager_rect(villager), area)) {
            villager->state = VILLAGER_CRACKING;
            villager->timer = 0.0f;
            villager->events |= VILLAGER_EVENT_CRACK;
            count++;
        }
    }
    return count;
}

int villagers_count(const VillagerField *villagers)
{
    int count = 0;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        count += villagers->items[i].active ? 1 : 0;
    }
    return count;
}

int villagers_freed(const VillagerField *villagers)
{
    int count = 0;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        count += villagers->items[i].active && villagers->items[i].state != VILLAGER_ICED ? 1 : 0;
    }
    return count;
}

bool villagers_all_freed(const VillagerField *villagers)
{
    const int total = villagers_count(villagers);
    return total > 0 && villagers_freed(villagers) == total;
}

VillagerPose villager_pose(const Villager *villager)
{
    VillagerPose pose = { villager->state, 0.0f, 0.0f, villager->variant };
    if (villager->state == VILLAGER_CRACKING) {
        pose.crack = clampf(villager->timer / VILLAGER_CRACK_TIME, 0.0f, 1.0f);
    } else if (villager->state == VILLAGER_FREE && villager->timer < HOP_TIME) {
        const float u = villager->timer / HOP_TIME;
        pose.hop = VILLAGER_HOP_SPEED * HOP_TIME / 2.0f * 4.0f * u * (1.0f - u) * 0.25f;     /* a small arc */
    }
    return pose;
}

/*
 * lava_spit.[ch] - The fire the lakes of the cave throw up.
 */
#include "world/lava_spit.h"

#include "core/config.h"

void lava_spits_clear(LavaSpitField *field, uint32_t seed)
{
    for (int i = 0; i < MAX_LAVA_SPITS; i++) {
        field->items[i].active = false;
    }
    rng_seed(&field->rng, rng_hash(seed ^ LAVA_SPIT_SEED));
    field->percent = LAVA_SPIT_PERCENT_PER_TICK;
    field->wait = 0;
    field->launches = 0;
    field->last_x = 0.0f;
}

bool lava_spits_launch(LavaSpitField *field, float x, float speed_t, float drift_t)
{
    for (int i = 0; i < MAX_LAVA_SPITS; i++) {
        LavaSpit *spit = &field->items[i];
        if (spit->active) {
            continue;
        }
        spit->active = true;
        spit->pos = (Vec2){ x - LAVA_SPIT_SIZE / 2.0f, LAVA_SURFACE_Y - LAVA_SPIT_SIZE };
        spit->vel = (Vec2){ drift_t * LAVA_SPIT_DRIFT,
                            -(LAVA_SPIT_SPEED_MIN + (LAVA_SPIT_SPEED_MAX - LAVA_SPIT_SPEED_MIN) * speed_t) };
        spit->age = 0.0f;
        field->launches++;
        field->wait = (int)(LAVA_SPIT_MIN_GAP * (float)TICKS_PER_SECOND + 0.5f);
        field->last_x = x;
        return true;
    }
    return false;
}

void lava_spits_update(LavaSpitField *field)
{
    if (field->wait > 0) {
        field->wait--;
    }
    for (int i = 0; i < MAX_LAVA_SPITS; i++) {
        LavaSpit *spit = &field->items[i];
        if (!spit->active) {
            continue;
        }
        spit->vel.y += LAVA_SPIT_GRAVITY * TICK_DT;
        spit->pos.x += spit->vel.x * TICK_DT;
        spit->pos.y += spit->vel.y * TICK_DT;
        spit->age += TICK_DT;
        if (spit->vel.y > 0.0f && spit->pos.y + LAVA_SPIT_SIZE >= LAVA_SURFACE_Y) {
            spit->active = false;           /* back in the lake */
        }
    }
}

Rect lava_spit_rect(const LavaSpit *spit)
{
    return (Rect){ spit->pos.x, spit->pos.y, LAVA_SPIT_SIZE, LAVA_SPIT_SIZE };
}

int lava_spits_touching(const LavaSpitField *field, Rect box)
{
    for (int i = 0; i < MAX_LAVA_SPITS; i++) {
        if (field->items[i].active && rect_overlaps(lava_spit_rect(&field->items[i]), box)) {
            return i;
        }
    }
    return -1;
}

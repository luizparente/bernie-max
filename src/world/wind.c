/*
 * wind.[ch] - Blizzard Pass's wind (see wind.h).
 */
#include "world/wind.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"

/* The moment (seconds) the push of gust `n` reaches its peak: the n-th beat of the cycle, early or late by a hash of its number. */
static float onset_of(const Wind *wind, int n)
{
    const float unit = (float)(rng_hash(wind->seed ^ (uint32_t)n * 2654435761u) % 2001u) / 1000.0f - 1.0f;     /* -1 .. +1 */
    return (float)(n + 1) * WIND_GUST_PERIOD + unit * WIND_GUST_JITTER;
}

static float smooth(float u)
{
    const float c = clampf(u, 0.0f, 1.0f);
    return c * c * (3.0f - 2.0f * c);
}

/* The push of one gust (0 .. 1) `d` seconds after its peak begins. */
static float envelope(float d)
{
    if (d < -WIND_GUST_RISE_TIME) {
        return 0.0f;
    }
    if (d < 0.0f) {
        return smooth((d + WIND_GUST_RISE_TIME) / WIND_GUST_RISE_TIME);
    }
    if (d < WIND_GUST_HOLD_TIME) {
        return 1.0f;
    }
    return 1.0f - smooth((d - WIND_GUST_HOLD_TIME) / WIND_GUST_FALL_TIME);
}

/* The howl of one gust: it climbs before the push starts, then stays through the peak and goes with the push. */
static float howl_of(float d)
{
    if (d < -WIND_GUST_RISE_TIME) {
        return smooth((d + WIND_GUST_RISE_TIME + WIND_GUST_WARN_TIME) / WIND_GUST_WARN_TIME);
    }
    return d < WIND_GUST_HOLD_TIME ? 1.0f : envelope(d);
}

void wind_init(Wind *wind, uint32_t seed)
{
    memset(wind, 0, sizeof *wind);
    wind->seed = seed;
    wind->fade = 1.0f;
}

void wind_update(Wind *wind)
{
    wind->events = 0;
    const float before = wind->time;
    wind->time += TICK_DT;
    for (int n = (int)(before / WIND_GUST_PERIOD) - 1; n <= (int)(before / WIND_GUST_PERIOD) + 1; n++) {
        const float howl = onset_of(wind, n) - WIND_GUST_RISE_TIME - WIND_GUST_WARN_TIME;          /* where the warning begins */
        if (n >= 0 && before < howl && wind->time >= howl) {
            wind->events |= WIND_EVENT_GUST;
        }
    }
    wind_calm_tick(wind);
}

void wind_calm_tick(Wind *wind)
{
    wind->calm_left = maxf(wind->calm_left - TICK_DT, 0.0f);
}

/* The strongest of the gusts near `time`, by `shape`. */
static float strongest(const Wind *wind, float (*shape)(float))
{
    const int here = (int)(wind->time / WIND_GUST_PERIOD);
    float best = 0.0f;
    for (int n = here - 1; n <= here + 1; n++) {
        if (n >= 0) {
            best = maxf(best, shape(wind->time - onset_of(wind, n)));
        }
    }
    return best;
}

float wind_gust(const Wind *wind)
{
    return strongest(wind, envelope);
}

float wind_warning(const Wind *wind)
{
    return strongest(wind, howl_of) * wind->fade;
}

float wind_strength(const Wind *wind)
{
    return (WIND_BASE_PX + WIND_GUST_PX * wind_gust(wind)) * wind->fade;
}

bool wind_add_shelter(Wind *wind, float x0, float x1)
{
    if (wind->shelter_count >= MAX_SHELTERS) {
        return false;
    }
    wind->shelters[wind->shelter_count++] = (Shelter){ minf(x0, x1), maxf(x0, x1) };
    return true;
}

bool wind_add_lull(Wind *wind, float x0, float x1)
{
    if (wind->lull_count >= MAX_PASS_CREVASSES) {
        return false;
    }
    wind->lulls[wind->lull_count++] = (Shelter){ minf(x0, x1), maxf(x0, x1) };
    return true;
}

bool wind_in_lull(const Wind *wind, float x)
{
    for (int i = 0; i < wind->lull_count; i++) {
        if (x >= wind->lulls[i].x0 && x <= wind->lulls[i].x1) {
            return true;
        }
    }
    return false;
}

bool wind_sheltered(const Wind *wind, float x)
{
    if (wind->calm_left > 0.0f && fabsf(x - wind->calm_x) <= wind->calm_radius) {
        return true;
    }
    for (int i = 0; i < wind->shelter_count; i++) {
        if (x >= wind->shelters[i].x0 && x <= wind->shelters[i].x1) {
            return true;
        }
    }
    return false;
}

float wind_push_at(const Wind *wind, float x)
{
    if (wind_sheltered(wind, x)) {
        return 0.0f;
    }
    return wind_in_lull(wind, x) ? -WIND_BASE_PX * wind->fade : -wind_strength(wind);
}

void wind_calm(Wind *wind, float x, float y, float seconds)
{
    wind->calm_x = x;
    wind->calm_y = y;
    wind->calm_radius = BELL_CALM_RADIUS_PX;
    wind->calm_left = maxf(wind->calm_left, seconds);
}

void wind_calm_follow(Wind *wind, float x, float y)
{
    if (wind->calm_left > 0.0f) {
        wind->calm_x = x;
        wind->calm_y = y;
    }
}

bool wind_calm_covers(const Wind *wind, float x, float y)
{
    const float dx = x - wind->calm_x;
    const float dy = y - wind->calm_y;
    return wind->calm_left > 0.0f && dx * dx + dy * dy <= wind->calm_radius * wind->calm_radius;
}

void wind_set_fade(Wind *wind, float fade)
{
    wind->fade = clampf(fade, 0.0f, 1.0f);
}

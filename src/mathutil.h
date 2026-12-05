/*
 * mathutil.h - Small float helpers used by the simulation.
 */
#ifndef BERNIE_MATHUTIL_H
#define BERNIE_MATHUTIL_H

static inline float minf(float a, float b)
{
    return a < b ? a : b;
}

static inline float maxf(float a, float b)
{
    return a > b ? a : b;
}

static inline float clampf(float value, float lo, float hi)
{
    return minf(maxf(value, lo), hi);
}

/* Moves `value` toward `target` by at most `max_delta`, never overshooting. */
static inline float approachf(float value, float target, float max_delta)
{
    if (value < target) {
        return minf(value + max_delta, target);
    }
    return maxf(value - max_delta, target);
}

/* Returns -1, 0 or +1 according to the sign of `value`. */
static inline int signf(float value)
{
    return (value > 0.0f) - (value < 0.0f);
}

#endif /* BERNIE_MATHUTIL_H */

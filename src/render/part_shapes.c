/*
 * part_shapes.[ch] - The tests a creature painted from parts is built from (see part_shapes.h).
 */
#include "render/part_shapes.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/shape_tone.h"

bool part_in_rect(float x, float up, float x0, float up0, float x1, float up1)
{
    return x >= x0 && x <= x1 && up >= up0 && up <= up1;
}

bool part_in_ellipse(float x, float up, float cx, float cy, float rx, float ry)
{
    const float dx = (x - cx) / rx;
    const float dy = (up - cy) / ry;
    return dx * dx + dy * dy <= 1.0f;
}

bool part_near_stroke(float x, float up, float ax, float ay, float bx, float by, float half)
{
    const float vx = bx - ax;
    const float vy = by - ay;
    const float length2 = vx * vx + vy * vy;
    const float t = clampf(((x - ax) * vx + (up - ay) * vy) / length2, 0.0f, 1.0f);
    const float dx = x - (ax + vx * t);
    const float dy = up - (ay + vy * t);
    return dx * dx + dy * dy <= half * half;
}

uint32_t part_tone(uint32_t base, float x, float up, float cx, float cy, float rx, float ry)
{
    return tone(base, clampf((cy - up) / ry * 0.75f - (x - cx) / rx * 0.35f, -1.0f, 1.0f));
}

uint32_t part_tone_rect(uint32_t base, float x, float up, float x0, float up0, float x1, float up1)
{
    return part_tone(base, x, up, (x0 + x1) / 2.0f, (up0 + up1) / 2.0f, (x1 - x0) / 2.0f + 0.5f, (up1 - up0) / 2.0f + 0.5f);
}

uint32_t part_tone_facing(uint32_t base, float x, float up, float cx, float cy, float rx, float ry, int dir)
{
    return part_tone(base, cx + (x - cx) * (float)dir, up, cx, cy, rx, ry);
}

uint32_t part_tone_rect_facing(uint32_t base, float x, float up, float x0, float up0, float x1, float up1, int dir)
{
    const float mid = (x0 + x1) / 2.0f;
    return part_tone_rect(base, mid + (x - mid) * (float)dir, up, x0, up0, x1, up1);
}

#include "render/room_pen.h"

#include <math.h>
#include <stdlib.h>

#include "render/paint.h"
#include "render/soft_glow.h"

/* Floor division, so that a coordinate left of the box maps to the left of it. */
static int floor_div(int a, int b)
{
    return a >= 0 ? a / b : -((-a + b - 1) / b);
}

/* A design coordinate (or a length, which is the same sum) in the room's pixels. */
static int map_x(const RoomPen *pen, int x)
{
    return floor_div(x * pen->rw, pen->w);
}

static int map_y(const RoomPen *pen, int y)
{
    return floor_div(y * pen->rh, pen->h);
}

static bool inside(const RoomPen *pen, int rx, int ry)
{
    return rx >= 0 && ry >= 0 && rx < pen->rw && ry < pen->rh;
}

/* One pixel in the room's pixels. */
static void put(const RoomPen *pen, int rx, int ry, uint32_t rgb)
{
    rx = pen->flip ? pen->rw - 1 - rx : rx;
    if (inside(pen, rx, ry)) {
        paint_put(pen->surface, pen->ox + rx, pen->oy + ry, rgb, 255);
    }
}

/* A box of the design, as the room's pixels from (*x0, *y0) up to but not including (*x1, *y1): never empty. */
static void map_box(const RoomPen *pen, int x, int y, int w, int h, int *x0, int *y0, int *x1, int *y1)
{
    *x0 = map_x(pen, x);
    *y0 = map_y(pen, y);
    *x1 = map_x(pen, x + w);
    *y1 = map_y(pen, y + h);
    if (w > 0 && *x1 <= *x0) {
        *x1 = *x0 + 1;
    }
    if (h > 0 && *y1 <= *y0) {
        *y1 = *y0 + 1;
    }
}

static void fill(const RoomPen *pen, int x0, int y0, int x1, int y1, uint32_t rgb)
{
    for (int py = y0; py < y1; py++) {
        for (int px = x0; px < x1; px++) {
            put(pen, px, py, rgb);
        }
    }
}

void pen_dot(const RoomPen *pen, int x, int y, uint32_t rgb)
{
    put(pen, map_x(pen, x), map_y(pen, y), rgb);
}

void pen_box(const RoomPen *pen, int x, int y, int w, int h, uint32_t rgb)
{
    int x0, y0, x1, y1;
    map_box(pen, x, y, w, h, &x0, &y0, &x1, &y1);
    fill(pen, x0, y0, x1, y1, rgb);
}

void pen_run(const RoomPen *pen, int x0, int x1, int y, uint32_t rgb)
{
    pen_box(pen, x0, y, x1 - x0 + 1, 1, rgb);
}

void pen_col(const RoomPen *pen, int x, int y0, int y1, uint32_t rgb)
{
    pen_box(pen, x, y0, 1, y1 - y0 + 1, rgb);
}

void pen_round(const RoomPen *pen, int x, int y, int w, int h, uint32_t rgb)
{
    int x0, y0, x1, y1;
    map_box(pen, x, y, w, h, &x0, &y0, &x1, &y1);
    fill(pen, x0 + 1, y0, x1 - 1, y1, rgb);                 /* the corners are cut by a pixel */
    fill(pen, x0, y0 + 1, x1, y1 - 1, rgb);
}

void pen_line(const RoomPen *pen, int x0, int y0, int x1, int y1, uint32_t rgb)
{
    x0 = map_x(pen, x0);
    y0 = map_y(pen, y0);
    x1 = map_x(pen, x1);
    y1 = map_y(pen, y1);
    const int dx = abs(x1 - x0);
    const int dy = -abs(y1 - y0);
    const int sx = x0 < x1 ? 1 : -1;
    const int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        put(pen, x0, y0, rgb);
        if (x0 == x1 && y0 == y1) {
            return;
        }
        const int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void pen_stroke(const RoomPen *pen, int x0, int y0, int x1, int y1, int width, uint32_t rgb)
{
    x0 = map_x(pen, x0);
    y0 = map_y(pen, y0);
    x1 = map_x(pen, x1);
    y1 = map_y(pen, y1);
    const int thick = map_x(pen, width) < 1 ? 1 : map_x(pen, width);
    const int steps = abs(x1 - x0) > abs(y1 - y0) ? abs(x1 - x0) : abs(y1 - y0);
    for (int i = 0; i <= steps; i++) {
        const int x = steps == 0 ? x0 : x0 + (x1 - x0) * i / steps;
        const int y = steps == 0 ? y0 : y0 + (y1 - y0) * i / steps;
        fill(pen, x - thick / 2, y - thick / 2, x - thick / 2 + thick, y - thick / 2 + thick, rgb);
    }
}

void pen_disc(const RoomPen *pen, int cx, int cy, int rx, int ry, uint32_t lit, uint32_t shade)
{
    cx = map_x(pen, cx);
    cy = map_y(pen, cy);
    rx = map_x(pen, rx);
    ry = map_y(pen, ry);
    for (int y = cy - ry; y <= cy + ry; y++) {
        for (int x = cx - rx; x <= cx + rx; x++) {
            const float u = (float)(x - cx) / ((float)rx + 0.5f);
            const float v = (float)(y - cy) / ((float)ry + 0.5f);
            if (u * u + v * v <= 1.0f) {
                put(pen, x, y, (u - v) > -0.25f ? lit : shade);
            }
        }
    }
}

void pen_ramp(const RoomPen *pen, int x, int y, int w, int h, uint32_t top, uint32_t bottom,
              int steps)
{
    int x0, y0, x1, y1;
    map_box(pen, x, y, w, h, &x0, &y0, &x1, &y1);
    for (int py = y0; py < y1; py++) {
        const float f = y1 - y0 > 1 ? (float)(py - y0) / (float)(y1 - y0 - 1) : 0.0f;
        for (int px = x0; px < x1; px++) {
            const int level = dither_banded(f * (float)(steps - 1), pen->wx + px, pen->wy + py, 0.5f);
            const int t = level * 256 / (steps - 1);
            put(pen, px, py, rgb_mix(top, bottom, t));
        }
    }
}

void pen_speckle(const RoomPen *pen, int x, int y, int w, int h, uint32_t rgb, int per256,
                 uint32_t salt)
{
    int x0, y0, x1, y1;
    map_box(pen, x, y, w, h, &x0, &y0, &x1, &y1);
    for (int py = y0; py < y1; py++) {
        for (int px = x0; px < x1; px++) {
            if ((int)(hash2(pen->wx + px, pen->wy + py, salt) & 255u) < per256) {
                put(pen, px, py, rgb);
            }
        }
    }
}

/* Adds one light to the room's list (nothing when the list is full), at (x, y) of the piece. */
static void record(const RoomPen *pen, int x, int y, uint32_t rgb, float phase, float rate, bool glow)
{
    RoomLights *lights = pen->lights;
    if (lights->count >= ROOM_MAX_LIGHTS) {
        return;
    }
    x = map_x(pen, x);
    y = map_y(pen, y);
    x = pen->flip ? pen->rw - 1 - x : x;
    lights->items[lights->count++] = (RoomLight){ pen->wx + x, pen->wy + y, rgb, phase, rate, glow };
}

void pen_light(const RoomPen *pen, int x, int y, uint32_t rgb)
{
    const uint32_t salt = hash2(pen->wx + x, pen->wy + y, 0x11e5u);
    /* a wave running down and along the string, and half the bulbs a half beat apart */
    const float phase = (float)(pen->wy + y) * 0.16f + (float)(pen->wx + x) * 0.07f +
                        ((salt & 1u) != 0 ? 3.14159f : 0.0f) + (float)((salt >> 1) & 7u) * 0.05f;
    record(pen, x, y, rgb, phase, 2.4f, false);
}

void pen_glow(const RoomPen *pen, int x, int y)
{
    record(pen, x, y, 0xffffff, 0.0f, 1.0f, true);
}

void pen_lamp(const RoomPen *pen, int x, int y, uint32_t rgb)
{
    record(pen, x, y, rgb, 0.0f, 0.0f, false);
}

uint32_t pen_peek(const RoomPen *pen, int x, int y)
{
    uint32_t rgb = 0;
    int alpha;
    x = map_x(pen, x);
    y = map_y(pen, y);
    x = pen->flip ? pen->rw - 1 - x : x;
    if (inside(pen, x, y)) {
        (void)paint_get(pen->surface, pen->ox + x, pen->oy + y, &rgb, &alpha);
    }
    return rgb;
}

void pen_pool(const RoomPen *pen, int cx, int cy, float rx, float ry, int top, uint32_t light, float peak)
{
    for (int y = top; y < pen->h; y++) {
        for (int x = 0; x < pen->w; x++) {
            const float u = (float)(x - cx) / rx, v = (float)(y - cy) / ry;
            const int alpha = soft_glow_alpha(1.0f - sqrtf(u * u + v * v), peak, pen->wx + x, pen->wy + y);
            if (alpha > 0) {
                pen_dot(pen, x, y, rgb_mix(pen_peek(pen, x, y), light, alpha));
            }
        }
    }
}

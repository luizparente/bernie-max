/*
 * draw_clock_gear.[ch] - See draw_clock_gear.h.
 */
#include "render/draw_clock_gear.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/clock_art.h"
#include "render/clock_paint.h"
#include "render/draw_util.h"
#include "render/shape_canvas.h"

#define TEETH_PITCH  11.0f     /* px of rim per tooth */
#define TOOTH        CLOCK_GEAR_TOOTH_PX
#define SPOKES       4
#define TAU          6.2831853f

typedef struct Wheel {
    float r, turn;
    int teeth;
} Wheel;

static bool in_wheel(float x, float y, const void *shape)
{
    const Wheel *wheel = shape;
    const float d = sqrtf(x * x + y * y);
    const float body = wheel->r - TOOTH;
    if (d > wheel->r) {
        return false;
    }
    const float a = atan2f(y, x) - wheel->turn;
    const float step = TAU / (float)wheel->teeth;
    const float in_step = a - step * floorf(a / step);
    if (d > body) {                                                 /* a tooth: narrower at its tip */
        const float half = 0.30f - 0.12f * (d - body) / TOOTH;
        return fabsf(in_step / step - 0.5f) <= half;
    }
    const float rim = body - (wheel->r > 22.0f ? 5.0f : 3.5f);
    const float hub = wheel->r * 0.26f + 1.0f;
    if (d >= rim || d <= hub) {
        return true;
    }
    const float spoke = TAU / (float)SPOKES;
    float off = a - spoke * floorf(a / spoke + 0.5f);
    return fabsf(sinf(off)) * d <= wheel->r * 0.09f + 1.0f;
}

/* The level ledge bolted over the crown: it rides without tipping. Drawn into the canvas already begun, about the axle. */
static void ledge_parts(float radius)
{
    const float half = radius * CLOCK_GEAR_LEDGE_SHARE + CLOCK_GEAR_LEDGE_EXTRA;
    const float top = -radius - CLOCK_GEAR_LEDGE_UP;
    clock_box(-half, top + 2.0f, half, top + 7.0f, METAL_BRASS, 1, 5);
    clock_box(-half, top, half, top + 3.0f, METAL_TEAL, 0, 5);
    for (float x = -half + 3.0f; x < half - 1.0f; x += 7.0f) {
        clock_dot(x, top + 4.0f, METAL_BRASS, TONE_GLINT, 0, 5);
        clock_dot(x, top + 5.0f, METAL_BRASS, TONE_DEEP, 0, 5);
    }
    clock_box(-3.0f, top + 7.0f, 3.0f, -radius + 3.0f, METAL_IRON, 2, 6);
}

void draw_clock_gear_at(SDL_Renderer *renderer, int cx, int cy, float radius, float turn, ClockMetal metal, bool ledge)
{
    const int box = (int)radius + 16;
    shape_begin(box);
    const Wheel wheel = { radius, turn, (int)(TAU * radius / TEETH_PITCH + 0.5f) };
    clock_fill(in_wheel, &wheel, (ClockBox){ -radius, -radius, radius, radius }, metal, 4, 0);
    const float body = radius - TOOTH;
    const float rim_in = body - (radius > 22.0f ? 5.0f : 3.5f);
    for (int i = 0; i < 96; i++) {                                  /* the engraved groove round the rim: a dark line with a bright lip */
        const float a = TAU * (float)i / 96.0f;
        clock_dot(cosf(a) * (body - 1.8f), sinf(a) * (body - 1.8f), metal, sinf(a - 0.9f) > 0.0f ? TONE_GLINT : TONE_DEEP, 4, 0);
    }
    for (int i = 0; i < 8; i++) {                                   /* rivets */
        const float a = turn + TAU * ((float)i + 0.5f) / 8.0f;
        const float r = (body + rim_in) / 2.0f - 0.4f;
        clock_dot(cosf(a) * r, sinf(a) * r, metal, TONE_GLINT, 4, 0);
        clock_dot(cosf(a) * r - 1.0f, sinf(a) * r + 1.0f, metal, TONE_DEEP, 4, 0);
    }
    {                                                               /* the marked tooth: teal enamel on the safe side of the wheel */
        const float step = TAU / (float)wheel.teeth;
        const float a = turn + step * 0.5f;
        clock_bar(cosf(a) * (body - 1.0f), sinf(a) * (body - 1.0f), cosf(a) * (radius - 1.2f), sinf(a) * (radius - 1.2f), 4.0f, 3.0f, METAL_TEAL, 3, 0);
    }
    const float hub = radius * 0.26f + 1.0f;
    clock_disc(0.0f, 0.0f, hub * 0.72f, METAL_BRONZE, 2, 1);
    clock_disc(0.0f, 0.0f, hub * 0.34f + 0.6f, METAL_STEEL, 1, 2);
    clock_bar(cosf(turn * 1.0f) * hub * 0.3f, sinf(turn) * hub * 0.3f, -cosf(turn) * hub * 0.3f, -sinf(turn) * hub * 0.3f, 1.4f, 1.4f, METAL_IRON, 0, 2);
    if (ledge) {
        ledge_parts(radius);
    }
    shape_end(renderer, cx, cy, CLOCK_INK, 0);
}

void draw_clock_gear(SDL_Renderer *renderer, const ClockMachine *gear, int origin_x)
{
    const int cx = origin_x + to_pixel(gear->x);
    const int cy = to_pixel(gear->y);
    const float turn = clock_gear_turn(gear);
    const bool carried = !gear->bare && gear->footholds > 0;    /* its ledge is a foothold in the movers: painted where that is, apart from the wheel */
    draw_clock_gear_at(renderer, cx, cy, gear->size, turn, METAL_BRASS, !gear->bare && !carried);
    if (!carried) {
        return;
    }
    const float out = gear->size + CLOCK_GEAR_LEDGE_UP;
    const int dx = (int)lroundf(sinf(turn) * out);
    const int dy = (int)lroundf(out - cosf(turn) * out);        /* how far the ledge has come down from the crown */
    if (dx != 0 || dy != 0) {                                   /* gone round from the crown: an iron arm from the rim carries it */
        shape_begin((int)gear->size + 16);
        const float rim = gear->size - TOOTH - 1.0f;
        clock_bar(sinf(turn) * rim, -cosf(turn) * rim, sinf(turn) * out, -cosf(turn) * out + 3.5f, 4.0f, 3.0f, METAL_IRON, 2, 0);
        shape_end(renderer, cx, cy, CLOCK_INK, 0);
    }
    shape_begin((int)gear->size + 16);
    ledge_parts(gear->size);
    shape_end(renderer, cx + dx, cy + dy, CLOCK_INK, 0);
}

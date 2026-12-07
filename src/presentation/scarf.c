#include "presentation/scarf.h"

#include <math.h>

#define SCARF_DRAG        0.835f  /* share of speed kept each tick */
#define SCARF_SAG         0.075f  /* px/tick^2 pulling it down */
#define SCARF_ITERATIONS  4

void scarf_hang(ScarfNode *nodes, int count, Vec2 anchor)
{
    for (int i = 0; i < count; i++) {
        const Vec2 p = { anchor.x, anchor.y + (float)i * SCARF_SPACING };
        nodes[i].pos = p;
        nodes[i].prev = p;
    }
}

void scarf_step(ScarfNode *nodes, int count, Vec2 anchor, float flutter,
                float time, float push_x)
{
    nodes[0].prev = nodes[0].pos;
    nodes[0].pos = anchor;
    for (int i = 1; i < count; i++) {
        ScarfNode *n = &nodes[i];
        const Vec2 v = { (n->pos.x - n->prev.x) * SCARF_DRAG,
                         (n->pos.y - n->prev.y) * SCARF_DRAG };
        n->prev = n->pos;
        n->pos.x += v.x + push_x * (float)i / (float)count;
        n->pos.y += v.y + SCARF_SAG +
                    flutter * sinf(time * 19.0f + (float)i * 0.9f);
    }
    for (int pass = 0; pass < SCARF_ITERATIONS; pass++) {
        for (int i = 1; i < count; i++) {
            ScarfNode *a = &nodes[i - 1];
            ScarfNode *b = &nodes[i];
            const float sx = b->pos.x - a->pos.x;
            const float sy = b->pos.y - a->pos.y;
            const float len = sqrtf(sx * sx + sy * sy);
            if (len < 0.0001f) {
                continue;
            }
            const float pull = (len - SCARF_SPACING) / len;
            /* The first link is pinned at the neck; the rest share the error. */
            const float wa = i == 1 ? 0.0f : 0.5f;
            const float wb = i == 1 ? 1.0f : 0.5f;
            a->pos.x += sx * pull * wa;
            a->pos.y += sy * pull * wa;
            b->pos.x -= sx * pull * wb;
            b->pos.y -= sy * pull * wb;
        }
    }
}

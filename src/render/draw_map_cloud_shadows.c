#include "render/draw_map_cloud_shadows.h"

#include <math.h>

#include "render/menu_style.h"

enum {
    SHADOWS = 3
};

#define SHADOW_INK   0x1d2f6eu
#define SHADOW_ALPHA 34

typedef struct Cloud {
    int rx;                     /* half width and half height of the oval, px */
    int ry;
    float speed;                /* px a second to the right */
    int lane;                   /* its middle's height, px */
    float start;                /* where along its crossing it is at time 0 (0..1) */
} Cloud;

static const Cloud k_clouds[SHADOWS] = {
    { 38, 13, 3.4f, 70, 0.20f },
    { 26, 9, 2.6f, 128, 0.65f },
    { 46, 15, 2.1f, 176, 0.90f },
};

/* A flat oval, a row at a time: solid inside, the last two pixels of each row a checkerboard. */
static void draw_oval(SDL_Renderer *renderer, int cx, int cy, int rx, int ry)
{
    for (int dy = -ry; dy <= ry; dy++) {
        const float v = (float)dy / (float)ry;
        const int half = (int)(sqrtf(1.0f - v * v) * (float)rx);
        menu_fill(renderer, cx - half + 2, cy + dy, 2 * half - 3, 1, SHADOW_INK, SHADOW_ALPHA);
        const int odd = (cy + dy) & 1;
        menu_fill(renderer, cx - half + odd, cy + dy, 1, 1, SHADOW_INK, SHADOW_ALPHA);
        menu_fill(renderer, cx + half - 1 - odd, cy + dy, 1, 1, SHADOW_INK, SHADOW_ALPHA);
    }
}

void draw_map_cloud_shadows(SDL_Renderer *renderer, int view_w, float time)
{
    for (int c = 0; c < SHADOWS; c++) {
        const Cloud *cloud = &k_clouds[c];
        const float span = (float)(view_w + 2 * cloud->rx + 20);
        const float along = fmodf(cloud->start * span + time * cloud->speed, span);
        const int bob = (int)lroundf(sinf(time * 0.2f + (float)c) * 3.0f);
        draw_oval(renderer, (int)along - cloud->rx - 10, cloud->lane + bob, cloud->rx, cloud->ry);
    }
}

#include "core/camera.h"

#include <math.h>

#include "core/mathutil.h"
#include "core/tuning.h"

/* Keeps the view inside the world, or centres a world that is smaller. */
static float clamp_to_world(float x, int view_w, int world_w)
{
    if (world_w <= view_w) {
        return -(float)((view_w - world_w) / 2);
    }
    return clampf(x, 0.0f, (float)(world_w - view_w));
}

void camera_snap(Camera *camera, float target_x, int view_w, int world_w)
{
    const float right_edge = floorf((float)view_w * CAMERA_ZONE_RIGHT);
    camera->x = clamp_to_world(target_x - right_edge, view_w, world_w);
}

void camera_follow(Camera *camera, float target_x, int view_w, int world_w)
{
    const float left_edge = floorf((float)view_w * CAMERA_ZONE_LEFT);
    const float right_edge = floorf((float)view_w * CAMERA_ZONE_RIGHT);
    float x = camera->x;

    if (target_x - x < left_edge) {
        x = target_x - left_edge;
    } else if (target_x - x > right_edge) {
        x = target_x - right_edge;
    }
    camera->x = clamp_to_world(x, view_w, world_w);
}

/*
 * camera.h - Horizontal scrolling camera.
 *
 * `x` is the world position (in pixels) of the left edge of the view. The
 * camera follows a target through a dead zone and never shows anything beyond
 * the ends of the world. A world narrower than the view is centred, which
 * gives a negative `x`.
 */
#ifndef BERNIE_CAMERA_H
#define BERNIE_CAMERA_H

typedef struct Camera {
    float x;
} Camera;

/* Places the camera as if following `target_x` from the very start. */
void camera_snap(Camera *camera, float target_x, int view_w, int world_w);

/*
 * Scrolls just enough to keep `target_x` inside the dead zone. Because the
 * zone edges are whole pixels, the target keeps a constant whole-pixel
 * position on screen while the camera moves, with no shimmer.
 */
void camera_follow(Camera *camera, float target_x, int view_w, int world_w);

#endif /* BERNIE_CAMERA_H */

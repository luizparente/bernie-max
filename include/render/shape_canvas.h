/*
 * shape_canvas.[ch] - Where a creature painted per pixel from shapes (the evil birds, the witch) is put together before it is drawn: its parts, front to
 * back, each pixel with the colour, the depth and the group of the part in front there; then the outline is put round the whole and, on a THING (shape_end),
 * wherever a part in front passes over a different part behind it (the same rule the biplane's sprites are inked by), except where a limb joins its body
 * (shape_joint); shape_end_body (Santa) inks only round the whole and round its features. Then the pixels are drawn.
 *
 * It exists so that a creature drawn at any size or turn has a clean one pixel outline whatever the scale (an outline measured in the picture's units would
 * be one pixel here and two there). Square box, 2 * radius + 1 pixels across, at most SHAPE_MAX_RADIUS.
 */
#ifndef BERNIE_SHAPE_CANVAS_H
#define BERNIE_SHAPE_CANVAS_H

#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

#define SHAPE_MAX_RADIUS 96
#define SHAPE_NO_COLOUR (-1)
#define SHAPE_FEATURE (-1)      /* a group at or below this is a feature (a face, a held thing): it keeps its ink ring even on a body (shape_end_body) */
#define SHAPE_SEE_THROUGH (-2)  /* part of the body, left unpainted: what is behind the creature shows through (glass). It takes no ink, and neither does what is round it */

/* Clears the box: `radius` pixels either side of the middle (clamped to SHAPE_MAX_RADIUS). */
void shape_begin(int radius);

/* The part at box pixel (x, y) from the middle (each -radius .. radius; others are ignored): its colour (0xRRGGBB), depth (0 the front) and group (parts of one group have no outline between them). */
void shape_set(int x, int y, int colour, int depth, int group);

/* Leaves the line open at (x, y) if the part there is `group`: the gap where a limb joins its body (the user, 2026-12-23: every limb keeps its outline,
 * all but where it connects). The outline round the whole creature is not touched. Call it after shape_set. */
void shape_joint(int x, int y, int group);

/* Lets what is behind show through the part at (x, y): `alpha` 0..255 of it is left (the ink round it thins with it). */
void shape_fade(int x, int y, int alpha);

/* Inks and draws the box with its middle at screen pixel (cx, cy). `outline` is the ink; `rim` (0..256, 0 none) lights the top edge of every part that has nothing above it but the ink: a rim of sky light that rounds the thing (the light is from above). */
void shape_end(SDL_Renderer *renderer, int cx, int cy, uint32_t outline, int rim);

/* Santa's way (approved by the user, 2026-12-23): ink round the silhouette, a soft shadow and no line where one part of him crosses another, and a ring
 * round a feature (group <= SHAPE_FEATURE: an eye, a face, a held thing). Every other creature keeps its lines and opens them at the joints. */
void shape_end_body(SDL_Renderer *renderer, int cx, int cy, uint32_t outline, int rim);

/* True if anything of the last shape (its outline included) was on the box's outermost ring: the box was too small for the pose (for the border tests). */
bool shape_touched_edge(void);

/* How many pixels the last shape drew (for the tests). */
int shape_pixel_count(void);

#endif /* BERNIE_SHAPE_CANVAS_H */

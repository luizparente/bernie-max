/*
 * draw_toon.[ch] - The animator's brush for the finale's characters (the Witch, Santa, the ghosts and zombies, the reindeer): round, tapered and curved parts laid back to front into the
 * shape canvas, lit by the game's one light (shape_tone.h) from the upper left, with one line of ink round the whole and wherever a part passes over another.
 *
 * A figure is described in its own units, facing right, y down, round its own origin (usually between the feet). toon_begin sets where that origin is on the screen, which way the figure faces,
 * its size, and the squash and lean of the moment, so a pose is bent as a whole: the animator's squash and stretch costs a rig nothing.
 */
#ifndef BERNIE_DRAW_TOON_H
#define BERNIE_DRAW_TOON_H

#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct ToonPt {
    float x, y;
} ToonPt;

typedef struct ToonStance {
    int dir;            /* +1 faces right, -1 left */
    float scale;        /* 1: one unit is one pixel */
    float stretch;      /* 1: as drawn; more is taller and thinner, less is squashed and wider (the volume is kept) */
    float turn;         /* radians round the origin, clockwise: a lean, a tumble */
} ToonStance;

/* How a part takes the light. */
typedef enum ToonShade {
    TOON_ROUND,         /* a ball, a limb: lit on top, shaded underneath */
    TOON_FLAT           /* as it is: eyes, teeth, glints, ink details */
} ToonShade;

/* A part that shares its group with the one before has no ink between them. A TOON_FEATURE (a face and what is on it) keeps its ink even on a body
 * (toon_end_body), where every other part runs into the next. */
enum { TOON_JOIN = 0, TOON_NEW = 1, TOON_FEATURE = 2 };

ToonPt toon_pt(float x, float y);
ToonPt toon_mix(ToonPt a, ToonPt b, float t);
/* The point `length` from `from` at `angle` (radians, 0 ahead, + down): a joint. */
ToonPt toon_from(ToonPt from, float angle, float length);

/* Starts a figure: `radius` px either side of the middle of the box (at most SHAPE_MAX_RADIUS), the box's middle `rise` units above the origin. */
void toon_begin(int radius, float rise, ToonStance stance);

/* Every part that follows is in front of the ones before it. `group` is TOON_NEW to ink it off from what is behind, TOON_JOIN to run into the part before. */
void toon_ellipse(ToonPt at, float rx, float ry, float angle, uint32_t colour, ToonShade shade, int group);
void toon_ball(ToonPt at, float r, uint32_t colour, int group);
/* A limb: from a to b, half-widths wa and wb, round ended. */
void toon_limb(ToonPt a, ToonPt b, float wa, float wb, uint32_t colour, ToonShade shade, int group);
/* A lock of hair, a tail, a brim's curl: a tapered stroke along the cubic a, b, c, d. */
void toon_curve(ToonPt a, ToonPt b, ToonPt c, ToonPt d, float wa, float wd, uint32_t colour, ToonShade shade, int group);
/* A cape, a skirt, a hat: any outline of up to TOON_MAX_POINTS corners. */
#define TOON_MAX_POINTS 32
void toon_poly(const ToonPt *points, int count, uint32_t colour, ToonShade shade, int group);
/* One screen pixel at a figure point (a glint in an eye: it stays one pixel at any size). */
void toon_dot(ToonPt at, uint32_t colour, int group);
/* A part painted pixel by pixel: `rows` rows of characters, their first corner (x, y) from the figure's origin, facing right; '.' is nothing, any other character is looked up in `inks`
 * (which ends with a '\0' key). */
typedef struct ToonInk {
    char key;
    uint32_t colour;
} ToonInk;

typedef struct ToonStamp {
    int x, y, rows;
    const char *const *row;
    const ToonInk *inks;
} ToonStamp;

/* Puts a stamp down, moved by whole pixels to `shift`, flipped about its own anchor if `flip`, and mirrored with the figure. Pixels stay pixels: scale, stretch and turn do not bend it. */
void toon_stamp(const ToonStamp *stamp, ToonPt shift, bool flip, int group);
/* Thins what has been painted so far to nothing much: solid at `from` and behind it, fading smoothly toward `to`, where `least` of 255 is left (a ghost's tail). */
void toon_fade(ToonPt from, ToonPt to, int least);

/* Leaves the last part's line open within `r` of the figure point `at`: its joint (shape_joint). */
void toon_gap(ToonPt at, float r);

/* The same for a limb just laid from `joint` toward `next`, `half_width` wide there: only the tip of its round end is left open, so both its side lines
 * run a little way into the body and there is a small gap between them where it connects. */
void toon_gap_tip(ToonPt joint, ToonPt next, float half_width);

/* Inks and draws the figure with its origin at screen pixel (x, y). `outline` is the ink, `rim` 0..256 lights the top edges. */
void toon_end(SDL_Renderer *renderer, int x, int y, uint32_t outline, int rim);
/* Santa's way (shape_end_body). */
void toon_end_body(SDL_Renderer *renderer, int x, int y, uint32_t outline, int rim);

#endif /* BERNIE_DRAW_TOON_H */

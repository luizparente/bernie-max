/*
 * skeleton_break.[ch] - A struck skeleton BREAKING (the user, 2026-12-14: "skeletons are supposed to BREAK and COLLAPSE, like candy canes too, but pieces fall nearby, and after 3 seconds
 * it re-awakes. The animation must be epic"). One painter for the Bone Wanderer, Swordsman and Archer, driven by the seconds since the blow (npc/skeleton_fall.h's clock):
 *
 *   0 .. BREAK_FLASH_TIME     the whole figure flashes white (the hit);
 *   then                       the figure is gone and its bones are in the air: the skull (and the jaw, torn off it), the ribcage, the spine, the pelvis, the thigh and shin bones, the
 *                              arm bones, and what it carried (the wanderer's chain, the swordsman's helmet and sword, the archer's bow and quiver), each a real shape that tumbles, falls under
 *                              the world's gravity, bounces off the ground, slides and comes to rest a few px from where it stood. The skull rolls;
 *   lying                      the pieces lie as they fell; shortly before the end they rattle (a pixel's shake);
 *   the last SKELETON_REASSEMBLE_TIME   they leap back to their places on an arc, turning upright, and the figure snaps whole in a flash (BREAK_FLASH_TIME again).
 *
 * The pieces are a pure function of (seconds since the blow, a seed from where it stands): nothing is stored, nothing feeds back into the game. Pixels are in the skeleton's own frame, as
 * the painters use them: x ahead of its middle, up from its feet (the blow turned it the way the blow went, so the pieces fly ahead). Render-only.
 */
#ifndef BERNIE_SKELETON_BREAK_H
#define BERNIE_SKELETON_BREAK_H

#include <stdbool.h>
#include <stdint.h>

typedef enum BreakKind {
    BREAK_WANDERER,
    BREAK_SWORDSMAN,
    BREAK_ARCHER
} BreakKind;

#define BREAK_MAX_PIECES 14
#define BREAK_FLASH_TIME 0.09f      /* the white flash of the hit, and of the snap back together at the end */
#define BREAK_FLASH_WHITE 0xffffff

typedef struct SkeletonBreak {
    bool active;                    /* it was struck (else the figure is drawn as usual and nothing else here applies) */
    bool figure;                    /* the standing figure is drawn (in the flash of the hit, and in the flash of the end) */
    bool flash;                     /* ...in white */
    int count;
    uint8_t shape[BREAK_MAX_PIECES];
    float x[BREAK_MAX_PIECES];      /* where each piece is: x ahead of its middle... */
    float y[BREAK_MAX_PIECES];      /* ...and up from its feet */
    float angle[BREAK_MAX_PIECES];  /* radians */
} SkeletonBreak;

/* Works out where every piece is `fall` seconds after the blow (`fall` <= 0: not struck). `seed` varies the throw from one skeleton to the next (where it stands). */
void skeleton_break_begin(SkeletonBreak *broken, BreakKind kind, float fall, uint32_t seed);

/* The pixel at (`x`, `up`): true when the break decides it, `colour` being a piece's or SHAPE_NO_COLOUR (the figure is gone there); false when the figure paints it (then pass its colour through
 * skeleton_break_tint). */
bool skeleton_break_pixel(const SkeletonBreak *broken, float x, float up, int *colour, int *depth, int *group);

/* The figure's colour `colour`, white in the flashes. */
int skeleton_break_tint(const SkeletonBreak *broken, int colour);

#endif /* BERNIE_SKELETON_BREAK_H */

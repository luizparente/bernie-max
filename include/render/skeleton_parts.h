/*
 * skeleton_parts.[ch] - The bones the Baron's three skeleton kinds are built from (Bone Wanderer, Bone Swordsman, Bone Archer), painted per pixel through shape_canvas.h like the evil birds.
 * A figure about 30 px tall (Bernie is 22): a skull in profile with a heavy brow, a deep glowing socket, a cheekbone, a hollow nose, a cracked cranium and two rows of teeth with a jaw that
 * hangs and drops; a chest of ribs that curve down from the spine in dark-shadowed rows, a sternum and collar bones; a spine of single knuckles; a pelvis with its opening; arms and legs of
 * thick bone with ball joints, bony fingers and toes. All in the same bone white with a warm light from the upper right, a cold blue shadow, and the one outline of the shape canvas, so a
 * skeleton stands out against the dark snow at game scale. Each kind adds what it carries and wears (rags and manacles, a helmet and a cloak and a sword, a hood and a bow and a quiver) in its
 * own draw_*.c; the bones are here so none of them is copied.
 */
#ifndef BERNIE_SKELETON_PARTS_H
#define BERNIE_SKELETON_PARTS_H

#include <stdbool.h>
#include <stdint.h>

#define BONE_LIT   0xfaf5e4
#define BONE       0xe6e0cc
#define BONE_SHADE 0xaeb2c4          /* cold: the moon's shadow, not brown */
#define BONE_DARK  0x6d7396
#define BONE_DEEP  0x3f466e
#define BONE_GAP   0x1b2046          /* the dark between the ribs: shadow, not a hole (an outline would fill a hole in black) */
#define SOCKET     0x0a0a16

/* How tall the bones stand (the skull's top), and where the skull's middle is, in px up from the feet. */
#define SKELETON_TOP_UP   37.0f
#define SKELETON_SKULL_UP 31.5f      /* the eye's height: the skull's top is SKULL_TOP_ABOVE over it */
#define SKULL_TOP_ABOVE   5.5f
#define SKELETON_SHOULDER_UP 25.9f   /* the shoulder balls, where a pauldron or a quiver strap hangs from */

/* How a skeleton stands: all in px (x ahead of its middle, up from its feet). */
typedef struct Skeleton {
    float lean;             /* the upper body's lean ahead (px at the skull) */
    float step;             /* -1 .. 1: which foot is forward (0 standing) */
    float jaw;              /* 0 shut .. 1 open */
    uint32_t glow;          /* the sockets' colour when lit, 0 for dark ones */
    float glow_amount;      /* 0 .. 1 */
    float arm_a[2];         /* the leading (far) arm's hand, behind the ribs: x ahead, up. It holds the sword, the bow, the manacle */
    float arm_b[2];         /* the near arm's hand, from the back shoulder, in front */
} Skeleton;

/* The bones at (x, up): their colour and depth, or SHAPE_NO_COLOUR. `depth0` is the depth of the front-most bone; the rest are behind it. Gives the group too. */
int skeleton_bone_at(const Skeleton *k, float x, float up, int depth0, int *depth, int *group);

/* Is (x, up) where the near arm or leg joins the body? No line is put there (shape_joint). */
bool skeleton_joint_at(const Skeleton *k, float x, float up, int group);

/* Where the skull's middle is (for hoods, helmets and eyes). */
void skeleton_skull(const Skeleton *k, float *x, float *up);

/* How far ahead of the feet's line the body is at height `up` (the lean grows toward the head): where to hang a cloak, a quiver or a pauldron. */
float skeleton_sway(const Skeleton *k, float up);

#endif /* BERNIE_SKELETON_PARTS_H */

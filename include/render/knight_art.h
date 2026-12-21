/*
 * knight_art.[ch] - The Ice Knight's hand-pixelled frames: faceted ice armour, a plumed helm with a glowing eye slit, a tower shield with the Baron's gold sugar plum and a lance (60 x 42, facing right, soles on
 * row 40): on guard in two steps (the lance upright, its pennon streaming), the windup (crouched, the shield tipped forward and planted) and the charge in two steps (the lance levelled).
 * Each has a twin with the shield cracked by a first blow.
 */
#ifndef BERNIE_KNIGHT_ART_H
#define BERNIE_KNIGHT_ART_H

#include "render/shape_art.h"
#include "render/wreck_art.h"

enum { KNIGHT_FRAME_GUARD_A, KNIGHT_FRAME_GUARD_B, KNIGHT_FRAME_WINDUP, KNIGHT_FRAME_CHARGE_A, KNIGHT_FRAME_CHARGE_B, KNIGHT_FRAME_COUNT };

extern const ShapeArt art_knight_guard_a;
extern const ShapeArt art_knight_guard_a_cracked;
extern const ShapeArt art_knight_guard_b;
extern const ShapeArt art_knight_guard_b_cracked;
extern const ShapeArt art_knight_windup;
extern const ShapeArt art_knight_windup_cracked;
extern const ShapeArt art_knight_charge_a;
extern const ShapeArt art_knight_charge_a_cracked;
extern const ShapeArt art_knight_charge_b;
extern const ShapeArt art_knight_charge_b_cracked;
extern const ShapeArt *const art_knight_frames[2][KNIGHT_FRAME_COUNT];     /* [cracked][frame] */
extern const WreckKey k_knight_keys[];

#endif /* BERNIE_KNIGHT_ART_H */

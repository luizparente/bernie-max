/*
 * level_gauntlet.[ch] - The Elf Workshop's last stretch, made hard (the user, 2026-12-12: "that last final part leading to the finish pole: too easy... add a bunch of those little
 * soldiers there, maybe 500 of them, different colors, and a train, and make it a conveyor belt going backwards really, really fast").
 *
 * The final belt (level_workshop.c lays it) runs against him at BELT_FINAL_SPEED. On it WORKSHOP_GAUNTLET_SOLDIERS tin soldiers (npc/trundler.h) stand at random places from
 * WORKSHOP_GAUNTLET_FROM_COLS in to WORKSHOP_GAUNTLET_POLE_COLS short of the pole, every one in a coat of its own roll (all TRUNDLER_COATS) and marching left or right at random, and a
 * train (npc/chugger.h) charges up and down a rail of its own on it. (The user first said 500, then that 500 was a typo for 50, then settled on 25.) A soldier is struck like any other. Placed after
 * everything else, from a stream of its own, so adding it moved nothing; it is placed only where a final belt was laid. No SDL.
 */
#ifndef BERNIE_LEVEL_GAUNTLET_H
#define BERNIE_LEVEL_GAUNTLET_H

#include <stdint.h>

#include "world/levelgen.h"

/* Puts the soldiers and the train on the final belt of the workshop level `level`; how many soldiers stand there. */
int level_gauntlet(Level *level, uint32_t seed);

#endif /* BERNIE_LEVEL_GAUNTLET_H */

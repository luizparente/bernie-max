/*
 * room_staircase_colors.h - The colours of the entrance hall, one family at a time (light, middle, shade, dark),
 *   on top of the shared ones (room_colors.h: the black of the mat and the lever, the whites, the greens). The wall is a light,
 *   cool grey-white; the oak of the stairs and the banister is warm and honey-coloured; the dresser is a darker,
 *   rustic brown; the carpet on the steps is light grey; the floor is light diamond tiles by the door and dark
 *   wood-look planks beyond.
 */
#ifndef BERNIE_ROOM_STAIRCASE_COLORS_H
#define BERNIE_ROOM_STAIRCASE_COLORS_H

#include "render/room_colors.h"

/* The light grey-white wall, and the white of the skirting board. */
#define HALL_WALL_HI    0xd9dde8
#define HALL_WALL       0xc7ccdb
#define HALL_WALL_LO    0xb0b7cb
#define HALL_WALL_DK    0x8f98b2
#define HALL_SKIRT_HI   0xfbfcff
#define HALL_SKIRT      0xe8ecf6
#define HALL_SKIRT_LO   0xb6bfd6

/* The textured ceiling. */
#define HALL_CEIL       0xe4e7f0
#define HALL_CEIL_LO    0xbcc3d6
#define HALL_CEIL_DK    0x9ea7bf

/* White paint: the doors, the casings, the boxed-in beam. */
#define DOOR_HI         0xffffff
#define DOOR            0xf0f3fa
#define DOOR_LO         0xccd3e6
#define DOOR_DK         0x9aa4c2

/* Honey oak: the stairs, the banister, the landing's floor. */
#define OAK_HI          0xeab56d
#define OAK             0xcb8c47
#define OAK_LO          0x9c6430
#define OAK_DK          0x663f1f

/* The light grey carpet on the steps. */
#define CARPET_HI       0xe7e9f1
#define CARPET          0xc6cad7
#define CARPET_LO       0x9ca2b6

/* The rustic dresser: grey-brown wood, a lighter top. */
#define DRESS_HI        0xa68460
#define DRESS           0x765840
#define DRESS_LO        0x523b2b
#define DRESS_DK        0x362619

/* The light diamond tiles by the door and their grout. */
#define TILE_HI         0xf3f5fa
#define TILE            0xe1e5ee
#define TILE_LO         0xc6cbda
#define TILE_GROUT      0x9aa2b9

/* The dark wood-look planks. */
#define PLANK_HI        0x726f80
#define PLANK           0x5b586c
#define PLANK_LO        0x474559
#define PLANK_DK        0x302e41

/* The sidelight's frosted, ribbed glass. */
#define GLASS_HI        0xa4b5cf
#define GLASS           0x7e8da9
#define GLASS_LO        0x5d6b88

#endif /* BERNIE_ROOM_STAIRCASE_COLORS_H */

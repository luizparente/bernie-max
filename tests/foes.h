/*
 * foes.h - Every creature that can be struck, one row each.
 *
 * test_claire.c and `make checks` (tests/checks/) walk this table, so a class rule ("every enemy bounces him", "snowballs hurt enemies") is asked of every
 * creature at once, the next one included. A new creature is: a value in the enum, its cases in foes.c, a row in foes.c's k_foes and a case in
 * tests/checks/painters.c. `make checks` fails when a header in include/npc/ is in neither this table nor the checks' exempt list.
 */
#ifndef BERNIE_TEST_FOES_H
#define BERNIE_TEST_FOES_H

#include <stdbool.h>
#include <stddef.h>

#include "core/config.h"
#include "core/geometry.h"
#include "world/game.h"

#define FOE_FLOOR_ROW 12
#define FOE_FLOOR_Y ((float)(FOE_FLOOR_ROW * TILE_SIZE))

enum {
    FOE_PENGUIN, FOE_BAT, FOE_BURROWER, FOE_GULL, FOE_SEALION, FOE_GRUNT, FOE_SNIPER, FOE_CRUSHER, FOE_WANDERER, FOE_SWORDSMAN, FOE_ARCHER, FOE_SCUTTLER, FOE_PARROT,
    FOE_CANNONEER, FOE_GREMLIN, FOE_SWOOPER, FOE_GOLEM, FOE_SNOWLING, FOE_KITE, FOE_KNIGHT, FOE_SCARECROW, FOE_CROW, FOE_BRUTE, FOE_TROOPER, FOE_PIRANHA,
    FOE_WALRUS, FOE_BEETLE, FOE_CUCKOO, FOE_GARGOYLE,
    FOE_MACAQUE, FOE_WISP, FOE_TOAD,                                  /* the Hot Springs' */
    FOE_COURTIER, FOE_PRISM_SPRITE, FOE_GLASS_SENTINEL,
    FOE_ZOMBIE, FOE_GHOST,                                            /* the Cold Cemetery's */
    FOE_KINDS,                              /* the creatures foe_world() can stand up... */
    FOE_TRUNDLER = FOE_KINDS, FOE_JUMPER, FOE_CHUGGER, FOE_ROLLER,      /* ...and the Elf Workshop's toys */
    FOE_ALL
};

typedef struct Foe {
    const char *name;               /* the header's base name (include/npc/<name>.h; "roller" lives in world/) */
    LevelTheme home;                /* the stage theme it lives in: says whether there is snow to throw at it */
} Foe;

const Foe *foe_info(int kind);

/* A flat floor in a forest game with no creature of any stage, and only the stage that kind `kind` lives in "present"; he and his sister stand at x 400 and 380. */
void foe_world(Game *game, int kind);

/* The creature of kind `kind` where the box `fist` is, in a state in which it can be struck. */
void put_foe_under_fist(Game *game, int kind, Rect fist);

/* The creature itself (its own struct in the game) and that struct's size. */
const void *foe_item(const Game *game, int kind, size_t *size);

/* Has the creature of kind `kind` been struck? (its own sign of it) */
bool foe_struck(const Game *game, int kind);

#endif /* BERNIE_TEST_FOES_H */

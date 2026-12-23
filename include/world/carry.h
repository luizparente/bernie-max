/*
 * carry.[ch] - What Bernie takes with him from one level to the next.
 *
 * His money, and whatever is in his hand (a candy cane, with the wear it has, or the
 * golden boomerang), are his: they do not stay behind when a level ends. They go with
 * him from stage to stage on the map (main.c keeps one Carry for as long as he stays on
 * the map, and gives it to every stage he enters), back to the map and into the same
 * stage again, and in the endless run of random levels (game.c does the same when he
 * touches the pole). Starting a new game from the main menu starts empty-handed: the
 * Carry lives for the session on the map, it is not saved in the save file.
 *
 * What does NOT go with him is everything of the level he leaves: his position, the
 * respawn and invulnerability timers, the snowballs and canes in flight, the coins
 * still lying about, the canes stuck in the snow. A cane thrown (it has left his hand)
 * is gone; one he has taken from the ground and is winding up to throw is still in his
 * hand. A boomerang in the air comes back to his hand: he leaves the level holding it.
 *
 * The golden boomerang is one: while it is his, the new level's own boomerang (the
 * generator puts one in every level) is not standing in the snow, it is kept for if he
 * loses it in a pit (then it stands again where the level has it) or puts it down.
 * Falling into a pit loses the cane or boomerang in hand as ever (see game.h); the money is kept.
 */
#ifndef BERNIE_CARRY_H
#define BERNIE_CARRY_H

#include <stdbool.h>

#include "world/game.h"

typedef struct Carry {
    int money;              /* dollars */
    int sword_hits;         /* the hits left in the cane in his hand; 0 = no cane */
    bool has_boomerang;     /* the golden boomerang is in his hand (at most one thing in the hand) */
    bool has_lantern;          /* ...or the Fire Lantern */
    bool lantern_is_cannon;    /* ...which is the Peppermint Pop Cannon */
    bool lantern_is_yoyo;      /* ...or the Clockwork Yo-Yo */
    bool lantern_is_bell;      /* ...or the Winter Staff */
    bool lantern_is_torch;     /* ...or the Miner's Torch */
    bool claire;               /* his sister is with him (found at the start of the Elf Workshop): for good, in every stage and room after, and in the save file (savefile.h) */
    bool lantern_is_bow;      /* ...or the Ghost Bow */
    bool lantern_is_harpoon;  /* ...or the Narwhal Harpoon */
    bool lantern_is_shield;   /* ...or the Holly Shield */
    bool lantern_is_reins;    /* ...or the Golden Reins */
    bool lantern_is_watch;    /* ...or the Chrono Pocket Watch */
    bool lantern_is_fan;      /* ...or the Silver Crane Fan */
    bool lantern_is_mirror;   /* ...or the Sunlight Hand Mirror */
} Carry;

/* What he carries now (nothing, for a NULL game). */
Carry carry_of(const Game *game);

/*
 * Gives `carry` to Bernie in a game just started (game_init_stage and the like):
 * his money, the cane or the boomerang in his hand. Does nothing for NULL.
 */
void carry_apply(Game *game, const Carry *carry);

#endif /* BERNIE_CARRY_H */

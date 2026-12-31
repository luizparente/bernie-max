/*
 * carry.[ch] - What Bernie takes with him from one level to the next.
 *
 * His money, every item he has found (items/stage_item.h) and whatever is in his hand (one of those, or a candy cane
 * with the wear it has) are his: they do not stay behind when a level ends. They go with him from stage to stage on
 * the map (main.c keeps one Carry for as long as he stays on the map, and gives it to every stage he enters), back to
 * the map and into the same stage again, and in the endless run of random levels (game.c does the same when he
 * touches the pole). The money, the items and the one in his hand are in the save file too; a candy cane is not.
 *
 * What does NOT go with him is everything of the level he leaves: his position, the
 * respawn and invulnerability timers, the snowballs and canes in flight, the coins
 * still lying about, the canes stuck in the snow. A cane thrown (it has left his hand)
 * is gone; one he has taken from the ground and is winding up to throw is still in his
 * hand. A boomerang in the air comes back to his hand: he leaves the level holding it.
 *
 * Each item is one: a level's own is not lying there while he comes in with that very one in his hand. Any other he
 * has found lies there as ever, and taking it is a way to have it in his hand again.
 */
#ifndef BERNIE_CARRY_H
#define BERNIE_CARRY_H

#include <stdbool.h>

#include "items/stage_item.h"
#include "world/game.h"

typedef struct Carry {
    int money;              /* dollars */
    int sword_hits;         /* the hits left in the candy cane in his hand (`items.held` is then none); 0 = no cane */
    ItemBag items;          /* what he has found, and the one in his hand */
    bool claire;               /* his sister is with him (found at the start of the Elf Workshop): for good, in every stage and room after, and in the save file (savefile.h) */
    bool barney;               /* ...and his dog, once found in the Snow Fort: the same */
} Carry;

/* What he carries now (nothing, for a NULL game). */
Carry carry_of(const Game *game);

/*
 * Gives `carry` to Bernie in a game just started (game_init_stage and the like):
 * his money, his items, and what was in his hand. Does nothing for NULL.
 */
void carry_apply(Game *game, const Carry *carry);

#endif /* BERNIE_CARRY_H */

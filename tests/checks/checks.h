/*
 * checks.h - `make checks`: the class rules, asked of every creature, prop and pickup at once (the unit tests prove each thing; these prove none was
 * left out). Every question has an id ("creature:walrus:snowball"). A failing id must be in known_failures.txt, or the run fails; a listed id that now
 * passes (or is no longer asked) fails the run too, so the list only ever gets shorter.
 */
#ifndef BERNIE_CHECKS_H
#define BERNIE_CHECKS_H

#include <stdbool.h>

/* Records the answer to one question; `why` says what was seen when it is wrong. */
void check_rule(const char *id, bool ok, const char *why);

/* The suites. */
void check_creatures(void);             /* every creature answers every kind of blow, and every header in include/npc/ is asked */
void check_pictures(void);              /* every creature is one piece, stands on the floor and fits its painter's box */
void check_props(void);                 /* the same for props, pickups, captives and the two children's frames */
void check_weapons(void);              /* each weapon of the lantern's slot is painted by its own painter only, on the floor and in his hand */
void check_docs(void);                  /* CLAUDE.md stays short enough to be read */

#endif /* BERNIE_CHECKS_H */

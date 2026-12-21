/*
 * catalogue.h - Every prop, pickup and captive that is painted on its own, and how to paint one: shared by the prop checks and the art sheet. A prop kind
 * added to one of the *PropKind enums is picked up by itself; a new draw_*_item() or draw_*_at() painter needs a row (check_props.c fails without it).
 */
#ifndef BERNIE_CHECKS_CATALOGUE_H
#define BERNIE_CHECKS_CATALOGUE_H

#include "surface.h"
#include "world/levelgen.h"

typedef struct Entry {
    char name[64];
    LevelTheme theme;           /* the stage it belongs to */
    int group, kind;            /* which painter, and which of its kinds */
} Entry;

int catalogue_count(void);
const Entry *catalogue_entry(int index);

/* Paints only that entry, standing on the line of FOE_FLOOR_Y in the middle of the shot. */
void catalogue_mask(Shot *shot, const Entry *entry, Mask *mask);

/* True when the painter of this name ("bow_item", "fort_prop_at") is in the catalogue. */
bool catalogue_covers(const char *painter);

#endif /* BERNIE_CHECKS_CATALOGUE_H */

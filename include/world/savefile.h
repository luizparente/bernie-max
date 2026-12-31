/*
 * savefile.h - The settings and progress the game keeps between runs, as JSON.
 *
 * The file is `.bernie-max.json`, next to the game's executable (main.c finds
 * the folder; this file only knows how to read and write a path it is given):
 *
 *   {
 *     "world_map": true,
 *     "money": 120,
 *     "claire": true,
 *     "barney": true,
 *     "wardrobe": { "shirt": "blue", "scarf": "yellow" },
 *     "items": { "found": ["boomerang", "fire-lantern"], "held": "boomerang" },
 *     "progress": {
 *       "last_stage": "frozen-forest",
 *       "cleared": ["frozen-forest"]
 *     }
 *   }
 *
 *   world_map  true: START GAME opens the map of the world, to choose a stage.
 *              false: it plays one random level after another, as the game did
 *              before there was a map.
 *   money      the dollars Bernie has. They are his for good: they go from stage to stage and
 *              to and from the map (carry.h), and are written here every time he leaves a
 *              place to play, so they are still his in the next session. Whole numbers,
 *              0 .. SAVE_MAX_MONEY (others are brought into range); missing is 0.
 *   claire     true once he has found his sister Claire at the start of the Elf Workshop: she is with him from then on, in every stage and in the
 *              house, in later sessions too (carry.h). Written only when true; missing is false.
 *   barney     the same of his dog, found in one of the Snow Fort's cells.
 *   wardrobe   what he wears, chosen in the options menu: the garment of each piece by its key (player/outfit.h). Written only for a
 *              piece that is not what he has always worn; a missing piece, or a key this build does not know, is that. So is a costume while the last stage is not cleared (unlocks.h).
 *   items      the items he has found, by their keys (items/stage_item.h), and the one in his hand: his for good, in every stage. Written only once he has
 *              found one, and "held" only when it is not his bare hands. A key this build does not know is ignored, and so is a held one that is not found.
 *   progress   stages are named by their key (stage.h), so adding or reordering
 *              stages never shuffles what a player has done. Keys this build does
 *              not know are ignored (and not written back).
 *
 * It is meant to be edited by hand too, so reading is forgiving about white
 * space and key order, skips what it does not know, and a file that is not
 * valid JSON is reported, never half-used.
 */
#ifndef BERNIE_SAVEFILE_H
#define BERNIE_SAVEFILE_H

#include <stdbool.h>
#include <stddef.h>

#include "items/stage_item.h"
#include "player/outfit.h"
#include "world/progress.h"
#include "world/stage.h"

#define SAVEFILE_NAME ".bernie-max.json"

#define SAVE_MAX_MONEY 99999999

typedef struct SaveData {
    bool world_map;
    int money;
    bool claire;            /* he has found his sister (the start of the Elf Workshop): she is with him for good */
    bool barney;            /* ...and his dog (the Snow Fort): the same */
    Outfit outfit;          /* what he wears */
    ItemBag items;          /* the items he has found, and the one in his hand */
    Progress progress;
} SaveData;

/* The map on, no money, his own clothes, nothing found, nothing cleared. */
void save_defaults(SaveData *data);

/*
 * Reads `text` into `data`. False when it is not valid JSON of the right shape
 * (an object whose known keys have the right types); `data` is then untouched.
 * Keys that are missing keep their value in `data`.
 */
bool save_parse(const char *text, const StageList *stages, SaveData *data);

/* Writes `data` as text (what snprintf returns: the length it needs). */
size_t save_format(const SaveData *data, const StageList *stages, char *out,
                   size_t capacity);

typedef enum SaveStatus {
    SAVE_LOADED,
    SAVE_MISSING,       /* no such file: `data` is untouched */
    SAVE_UNREADABLE     /* it is there but is not a valid save file: untouched */
} SaveStatus;

SaveStatus save_load(const char *path, const StageList *stages, SaveData *data);

/* Writes the file whole (to a temporary name first, then renamed over it). */
bool save_store(const char *path, const StageList *stages, const SaveData *data);

#endif /* BERNIE_SAVEFILE_H */

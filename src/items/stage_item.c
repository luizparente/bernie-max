#include "items/stage_item.h"

#include <stddef.h>
#include <string.h>

static const struct { const char *key; const char *name; } k_items[STAGE_ITEM_COUNT] = {
    [STAGE_ITEM_NONE] = { "none", "BARE HANDS" },
    [STAGE_ITEM_BOOMERANG] = { "boomerang", "GOLDEN BOOMERANG" },
    [STAGE_ITEM_LANTERN] = { "fire-lantern", "FIRE LANTERN" },
    [STAGE_ITEM_ICY_SWORD] = { "icy-sword", "ICY SWORD" },
    [STAGE_ITEM_CANNON] = { "pop-cannon", "PEPPERMINT POP CANNON" },
    [STAGE_ITEM_YOYO] = { "yo-yo", "CLOCKWORK YO-YO" },
    [STAGE_ITEM_STAFF] = { "winter-staff", "WINTER STAFF" },
    [STAGE_ITEM_TORCH] = { "miners-torch", "MINER'S TORCH" },
    [STAGE_ITEM_BOW] = { "ghost-bow", "GHOST BOW" },
    [STAGE_ITEM_REINS] = { "golden-reins", "GOLDEN REINS" },
    [STAGE_ITEM_SHIELD] = { "holly-shield", "HOLLY SHIELD" },
    [STAGE_ITEM_HARPOON] = { "narwhal-harpoon", "NARWHAL HARPOON" },
    [STAGE_ITEM_WATCH] = { "chrono-watch", "CHRONO POCKET WATCH" },
    [STAGE_ITEM_FAN] = { "crane-fan", "SILVER CRANE FAN" },
    [STAGE_ITEM_MIRROR] = { "hand-mirror", "SUNLIGHT HAND MIRROR" },
};

static bool is_item(int item)
{
    return item >= 0 && item < STAGE_ITEM_COUNT;
}

const char *stage_item_key(int item)
{
    return is_item(item) ? k_items[item].key : "";
}

const char *stage_item_name(int item)
{
    return is_item(item) ? k_items[item].name : "";
}

int stage_item_find(const char *key)
{
    for (int i = 0; key != NULL && i < STAGE_ITEM_COUNT; i++) {
        if (strcmp(k_items[i].key, key) == 0) {
            return i;
        }
    }
    return -1;
}

bool item_bag_has(const ItemBag *bag, int item)
{
    return item == STAGE_ITEM_NONE || (is_item(item) && (bag->found & (1u << item)) != 0u);
}

void item_bag_add(ItemBag *bag, StageItem item)
{
    if (item != STAGE_ITEM_NONE) {
        bag->found |= 1u << item;
    }
}

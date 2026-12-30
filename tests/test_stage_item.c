/* test_stage_item.c - The items he finds and the bag he keeps them in (items/stage_item.h). */
#include <string.h>

#include "items/stage_item.h"
#include "ui/font.h"
#include "test.h"

static void test_every_item_has_a_key_and_a_name_of_its_own(void)
{
    for (int item = 0; item < STAGE_ITEM_COUNT; item++) {
        CHECK(stage_item_key(item)[0] != '\0' && stage_item_name(item)[0] != '\0');
        CHECK(stage_item_find(stage_item_key(item)) == item);
        CHECK(font_can_write(stage_item_name(item)));
        for (int other = 0; other < item; other++) {
            CHECK(strcmp(stage_item_name(item), stage_item_name(other)) != 0);
        }
    }
    CHECK(stage_item_key(-1)[0] == '\0' && stage_item_key(STAGE_ITEM_COUNT)[0] == '\0');
    CHECK(stage_item_name(-1)[0] == '\0' && stage_item_name(STAGE_ITEM_COUNT)[0] == '\0');
    CHECK(stage_item_find("candy-cane") == -1 && stage_item_find("") == -1 && stage_item_find(NULL) == -1);
}

static void test_the_bag_keeps_what_is_put_in_it(void)
{
    ItemBag bag = { 0u, STAGE_ITEM_NONE };
    CHECK(item_bag_has(&bag, STAGE_ITEM_NONE));                 /* his bare hands are always his */
    CHECK(!item_bag_has(&bag, -1) && !item_bag_has(&bag, STAGE_ITEM_COUNT));
    item_bag_add(&bag, STAGE_ITEM_NONE);
    CHECK(bag.found == 0u);
    for (int item = STAGE_ITEM_NONE + 1; item < STAGE_ITEM_COUNT; item++) {
        CHECK(!item_bag_has(&bag, item));
        item_bag_add(&bag, (StageItem)item);
        item_bag_add(&bag, (StageItem)item);
        CHECK(item_bag_has(&bag, item) && bag.held == STAGE_ITEM_NONE);
    }
}

void test_stage_item(void)
{
    test_every_item_has_a_key_and_a_name_of_its_own();
    test_the_bag_keeps_what_is_put_in_it();
}

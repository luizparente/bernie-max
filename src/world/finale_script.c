/*
 * finale_script.c - See finale_script.h.
 */
#include "world/finale_script.h"

#include <stddef.h>

#include "world/game_meeting.h"

#define BERNIE DIALOG_BERNIE, "BERNIE"
#define SANTA DIALOG_SANTA, "SANTA"
#define WITCH DIALOG_WITCH, "WITCH"

static const DialogLine k_story[] = {
    { BERNIE, "Santa! What happened to you?" },
    { SANTA, "Bernie? Claire? Oh my jingle bells... you found me!" },
    { SANTA, "The Evil Witch crept down my chimney with a sleepy spell, all sparkly and green." },
    { SANTA, "One yawn... then another... and when I woke up, I was locked in here!" },
    { SANTA, "Then she cast it over the whole North Pole. My elves, my reindeer, all my friends..." },
    { SANTA, "...are wandering about in a deep, deep trance. They don't even remember Christmas!" },
    { SANTA, "Please, help me out of this cage!" },
};

static const DialogLine k_threat[] = {
    { WITCH, "Hee hee HEE! Well, well! Two little mice sneaking into MY secret chambers?" },
    { WITCH, "Big mistake, sweeties! I'm going to teach you a lesson you will never, EVER forget!" },
};

static const DialogLine k_warning[] = {
    { WITCH, "Stubborn children! You really wanted to make it onto the Naughty List, didn't you? Well, now you've got it!" },
};

static const DialogLine k_thanks[] = {
    { SANTA, "Ho ho! You did it! But listen closely, my brave friends..." },
    { SANTA, "She isn't gone for good. You must go after her and send her away once and for all!" },
    { SANTA, "I have to go and find my elves. I'll be back to help you. Be brave!" },
};

static const DialogLine k_return[] = {
    { WITCH, "Ah, you again! I knew you'd come trick-or-treating again!" },
    { WITCH, "You won't get away so easy this time!" },
};

static const DialogLine k_concede[] = {
    { WITCH, "Okay, okay, I give up! The Christmas Spirit is way too strong to be defeated." },
    { WITCH, "I'm outta here, and don't you EVER come looking for me again!" },
};

static const DialogLine k_praise[] = {
    { SANTA, "Ho ho ho! Bernie, Claire, you sent that Witch packing. I am so very proud of you!" },
    { SANTA, "You saved Christmas, and I couldn't be more proud. Climb aboard!" },
};

static const DialogLine k_gifts[] = {
    { SANTA, "Grab the presents from my sack and toss them out. Everyone is waiting!" },
};

#define ROWS(a) { (a), (int)(sizeof (a) / sizeof (a)[0]) }

const DialogLine *finale_script(FinaleTalk talk, int *count)
{
    static const struct {
        const DialogLine *lines;
        int count;
    } k_talks[TALK_COUNT] = {
        [TALK_STORY] = ROWS(k_story),     [TALK_THREAT] = ROWS(k_threat),   [TALK_WARNING] = ROWS(k_warning), [TALK_THANKS] = ROWS(k_thanks),
        [TALK_RETURN] = ROWS(k_return),   [TALK_CONCEDE] = ROWS(k_concede), [TALK_PRAISE] = ROWS(k_praise),   [TALK_GIFTS] = ROWS(k_gifts),
    };
    const bool known = (int)talk >= 0 && talk < TALK_COUNT;
    if (count != NULL) {
        *count = known ? k_talks[talk].count : 0;
    }
    return known ? k_talks[talk].lines : NULL;
}

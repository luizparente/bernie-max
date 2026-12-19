/*
 * game_slide_music.[ch] - Which intensity of Glacier Slide's score the run is at (see game_slide_music.h).
 */
#include "world/game_slide_music.h"

#include "world/slide_course.h"

int slide_music_level(const Game *game)
{
    if (game->params.theme != LEVEL_THEME_SLIDE) {
        return 0;
    }
    const SlideSection section = slide_section_at(game->slide.course, game->slide.sledge.pos.x);
    if (section == SLIDE_AVALANCHE_RUN) {
        return 2;
    }
    return section >= SLIDE_ICEFALL ? 1 : 0;
}

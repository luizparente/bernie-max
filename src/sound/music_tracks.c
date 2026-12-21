/*
 * music_tracks.[ch] - The soundtracks: which renderer makes which.
 */
#include "sound/music_tracks.h"

#include <stddef.h>

#include "sound/music_cave.h"
#include "sound/music_falls.h"
#include "sound/music_fort.h"
#include "sound/music_boiler.h"
#include "sound/music_foundry.h"
#include "sound/music_house.h"
#include "sound/music_lake.h"
#include "sound/music_map.h"
#include "sound/music_mine.h"
#include "sound/music_mine_rail.h"
#include "sound/music_mine_warm.h"
#include "sound/music_pass.h"
#include "sound/music_pass_roll.h"
#include "sound/music_sky.h"
#include "sound/music_slide.h"
#include "sound/music_village.h"
#include "sound/music_wreck.h"
#include "sound/music_wreck_guns.h"
#include "sound/music_workshop.h"
#include "world/game_boiler.h"
#include "world/game_cart.h"
#include "world/game_foundry.h"
#include "world/game_rapids.h"
#include "world/game_fort_music.h"
#include "world/game_slide_music.h"
#include "world/game_stables_music.h"
#include "sound/music_stables.h"
#include "sound/music_stables_tense.h"

typedef struct TrackRow {
    const char *name;
    bool (*render)(Music *out);
} TrackRow;

static const TrackRow k_tracks[MUSIC_TRACK_COUNT] = {
    [MUSIC_TRACK_WINTER] = { "Winter Magic", music_render },
    [MUSIC_TRACK_MAP] = { "Over the Snowfields", music_map_render },
    [MUSIC_TRACK_HOUSE] = { "Sunday Morning", music_house_render },
    [MUSIC_TRACK_CAVE] = { "Beneath the Embers", music_cave_render },
    [MUSIC_TRACK_LAKE] = { "Glimmer", music_lake_render },
    [MUSIC_TRACK_SKY] = { "Afterburner", music_sky_render },
    [MUSIC_TRACK_VILLAGE] = { "Sugar Plum Sleigh", music_village_render },
    [MUSIC_TRACK_FOUNDRY] = { "Caramel Foundry", music_foundry_render },
    [MUSIC_TRACK_WORKSHOP] = { "Clockwork Carol", music_workshop_render },
    [MUSIC_TRACK_BOILER] = { "Boiler Room", music_boiler_render },
    [MUSIC_TRACK_PASS] = { "Moonlit Pass", music_pass_render },
    [MUSIC_TRACK_PASS_ROLL] = { "Avalanche", music_pass_roll_render },
    [MUSIC_TRACK_SLIDE] = { "Downhill Rush", music_slide_calm_render },
    [MUSIC_TRACK_SLIDE_STEEP] = { "Downhill Rush (steep)", music_slide_steep_render },
    [MUSIC_TRACK_SLIDE_AVALANCHE] = { "Downhill Rush (avalanche)", music_slide_avalanche_render },
    [MUSIC_TRACK_WRECK] = { "Frozen Shanty", music_wreck_render },
    [MUSIC_TRACK_WRECK_GUNS] = { "Guns Awake", music_wreck_guns_render },
    [MUSIC_TRACK_MINE] = { "Deep Quiet", music_mine_render },
    [MUSIC_TRACK_MINE_RAIL] = { "Runaway", music_mine_rail_render },
    [MUSIC_TRACK_MINE_WARM] = { "Lamplight", music_mine_warm_render },
    [MUSIC_TRACK_FORT] = { "Gates of Frost", music_fort_march_render },
    [MUSIC_TRACK_FORT_TENSE] = { "Gates of Frost (battlements)", music_fort_tense_render },
    [MUSIC_TRACK_FORT_FANFARE] = { "Gates of Frost (keep)", music_fort_fanfare_render },
    [MUSIC_TRACK_STABLES] = { "Hay and Lanterns", music_stables_render },
    [MUSIC_TRACK_STABLES_TENSE] = { "Hayloft Gallop", music_stables_tense_render },
    [MUSIC_TRACK_FALLS] = { "Cascade", music_falls_render },
    [MUSIC_TRACK_FALLS_RAPIDS] = { "Rapids", music_falls_rapids_render },
};

bool music_track_render(MusicTrack track, Music *out)
{
    if (out == NULL) {
        return false;
    }
    out->data = NULL;
    out->frames = 0;
    if ((int)track < 0 || (int)track >= MUSIC_TRACK_COUNT) {
        return false;
    }
    return k_tracks[track].render(out);
}

const char *music_track_name(MusicTrack track)
{
    return (int)track < 0 || (int)track >= MUSIC_TRACK_COUNT ? "" : k_tracks[track].name;
}

MusicTrack music_track_for_game(const Game *game)
{
    if (game == NULL) {
        return MUSIC_TRACK_WINTER;
    }
    if (game->indoors) {
        return MUSIC_TRACK_HOUSE;
    }
    if (game->params.theme == LEVEL_THEME_CAVE) {
        return MUSIC_TRACK_CAVE;
    }
    if (game->params.theme == LEVEL_THEME_SKY) {
        return MUSIC_TRACK_SKY;
    }
    if (game->params.theme == LEVEL_THEME_SLIDE) {                              /* the same score, louder the steeper the run: calm, steep, the avalanche's */
        static const MusicTrack k_by_level[3] = { MUSIC_TRACK_SLIDE, MUSIC_TRACK_SLIDE_STEEP, MUSIC_TRACK_SLIDE_AVALANCHE };
        return k_by_level[slide_music_level(game)];
    }
    if (game->params.theme == LEVEL_THEME_VILLAGE) {       /* the tune goes dark as he nears the foundry */
        return game_in_foundry(game) ? MUSIC_TRACK_FOUNDRY : MUSIC_TRACK_VILLAGE;
    }
    if (game->params.theme == LEVEL_THEME_WORKSHOP) {      /* the carol goes industrial as he nears the boiler hall */
        return game_in_boiler(game) ? MUSIC_TRACK_BOILER : MUSIC_TRACK_WORKSHOP;
    }
    if (game->fort.present) {                              /* the march, tense along the battlements, a fanfare from the keep's stair on */
        static const MusicTrack k_by_level[3] = { MUSIC_TRACK_FORT, MUSIC_TRACK_FORT_TENSE, MUSIC_TRACK_FORT_FANFARE };
        return k_by_level[fort_music_level(game)];
    }
    if (game->mine.present) {                              /* sparse and tense; the cart's rattle on the Rail Run; a warmer line once the torch is his */
        return game->mine.torch_found ? MUSIC_TRACK_MINE_WARM : (game_cart_riding(game) ? MUSIC_TRACK_MINE_RAIL : MUSIC_TRACK_MINE);
    }
    if (game->falls.present) {                             /* wide and bright under the roar of water; urgent at the head of the falls */
        return game_in_rapids(game) ? MUSIC_TRACK_FALLS_RAPIDS : MUSIC_TRACK_FALLS;
    }
    if (game->pass.present) {                              /* the beat builds only when snowballs are coming */
        return avalanche_warning(&game->pass.avalanche) > 0.0f || avalanche_rolling(&game->pass.avalanche) > 0 ? MUSIC_TRACK_PASS_ROLL : MUSIC_TRACK_PASS;
    }
    if (game->stables.present) {                           /* a warm jig in the yard and the hall; the beat drives from the hayloft on */
        return game_in_stables_loft(game) ? MUSIC_TRACK_STABLES_TENSE : MUSIC_TRACK_STABLES;
    }
    if (game->wreck.present) {                             /* the rhythm sharpens when a fuse burns or cargo rolls */
        return cannoneers_fuse_lit(&game->wreck.cannoneers) || barrels_warning(&game->wreck.barrels) > 0.0f || barrels_rolling(&game->wreck.barrels) > 0 ? MUSIC_TRACK_WRECK_GUNS : MUSIC_TRACK_WRECK;
    }
    return game->params.theme == LEVEL_THEME_LAKE ? MUSIC_TRACK_LAKE : MUSIC_TRACK_WINTER;
}

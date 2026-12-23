/*
 * music_tracks.[ch] - The soundtracks: which renderer makes which.
 */
#include "sound/music_tracks.h"

#include "core/config.h"

#include <stddef.h>

#include "sound/music_cave.h"
#include "sound/music_cemetery.h"
#include "sound/music_crypt.h"
#include "sound/music_sleigh.h"
#include "sound/music_clocktower.h"
#include "core/config.h"
#include "sound/music_falls.h"
#include "sound/music_hotsprings.h"
#include "sound/music_halls.h"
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
#include "world/game_bell_chamber.h"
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
    [MUSIC_TRACK_CLOCKTOWER] = { "Midnight Waltz", music_clocktower_render },
    [MUSIC_TRACK_CLOCKTOWER_BELL] = { "Racing Hands", music_clocktower_bell_render },
    [MUSIC_TRACK_HOTSPRINGS] = { "Lantern Bath", music_hotsprings_render },
    [MUSIC_TRACK_HOTSPRINGS_BOIL] = { "Rolling Boil", music_hotsprings_boil_render },
    [MUSIC_TRACK_HALLS] = { "Waltz of Mirrors", music_halls_render },
    [MUSIC_TRACK_THRONE] = { "The Queen's Throne", music_throne_render },
    [MUSIC_TRACK_CATACOMBS] = { "Secret Catacombs", music_catacombs_render },
    [MUSIC_TRACK_WITCH] = { "The Witch's Fury", music_witch_render },
    [MUSIC_TRACK_CEMETERY] = { "Cold Cemetery", music_cemetery_render },
    [MUSIC_TRACK_SHOWDOWN] = { "The Last Stand", music_showdown_render },
    [MUSIC_TRACK_SLEIGH] = { "Sleigh Ride Home", music_sleigh_render },
    [MUSIC_TRACK_THE_END] = { "To My Dear Ones", music_the_end_render },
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

/* The ending: the crypt until she shows and her theme while she is about; the graves until she shows and the last stand against her; the sleigh from the moment he hears it, and the lullaby
 * for the last words. */
static MusicTrack finale_track(const Finale *f)
{
    if (finale_scene(f) == SCENE_END) {
        return MUSIC_TRACK_THE_END;
    }
    if (f->kind == FINALE_CATACOMBS) {
        return f->phase >= FIN_ARRIVE && f->phase <= FIN_LEAVE ? MUSIC_TRACK_WITCH : MUSIC_TRACK_CATACOMBS;
    }
    if (f->phase >= FIN_SLEIGH_IN) {
        return MUSIC_TRACK_SLEIGH;
    }
    return f->phase == FIN_ARRIVE || f->phase == FIN_FIGHT ? MUSIC_TRACK_SHOWDOWN : MUSIC_TRACK_CEMETERY;
}

MusicTrack music_track_for_game(const Game *game)
{
    if (game == NULL) {
        return MUSIC_TRACK_WINTER;
    }
    if (game->indoors) {
        return MUSIC_TRACK_HOUSE;
    }
    if (game->finale.kind != FINALE_NONE) {
        return finale_track(&game->finale);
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
    if (game->clocktower.present) {                        /* the waltz up the tower; its hands race in the Bell Chamber */
        return game_in_bell_chamber(game) ? MUSIC_TRACK_CLOCKTOWER_BELL : MUSIC_TRACK_CLOCKTOWER;
    }
    if (game->hotsprings.present) {                        /* a relaxed marimba; bouncier and urgent in the geyser field and on the misty cliffs */
        const HotLayout *lay = &game->hotsprings.layout;
        const int col = (int)((game->player.body.pos.x + game->player.body.size.x / 2.0f) / (float)TILE_SIZE);
        const bool boil = (col >= lay->geysers_first && col < lay->cave_door_col) || (col >= lay->cliffs_first && col < lay->exit_first);
        return boil ? MUSIC_TRACK_HOTSPRINGS_BOIL : MUSIC_TRACK_HOTSPRINGS;
    }
    if (game->halls.present) {                             /* the waltz turns dark in the Crystal Atrium, on the way to the throne */
        return game->player.body.pos.x >= (float)(game->halls.atrium_col * TILE_SIZE) ? MUSIC_TRACK_THRONE : MUSIC_TRACK_HALLS;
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

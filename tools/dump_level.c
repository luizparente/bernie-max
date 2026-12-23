/*
 * dump_level.c - Prints a generated level as ASCII, for reviewing the generator.
 *
 *   make dump SEED=7 DIFFICULTY=0.5              (the forest)
 *   make dump SEED=7 DIFFICULTY=0.5 THEME=cave   (the Ember Caverns: roof of rock ':')
 *   make dump SEED=7 DIFFICULTY=0.5 THEME=lake   (Glimmer Lake: ice '~', thin ice 'o', crystal rocks 'B')
 *   make dump SEED=7 DIFFICULTY=0.5 THEME=village   (Gingerbread Village: waffle ledges '=', iron ':')
  *   make dump SEED=7 DIFFICULTY=0.5 THEME=workshop  (the Elf Workshop: conveyor belts '>')
 *   make dump SEED=7 DIFFICULTY=0.5 THEME=falls    (Arctic Falls: ice '~', cracked plates 'o', the cave's cracked wall '!')
 *   make dump SEED=7 DIFFICULTY=0.5 THEME=pass      (Blizzard Pass: the slope, the graveyard and its route)
 *   make dump SEED=7 DIFFICULTY=0.5 THEME=stables   (Reindeer Stables: the yard, the hall, the hayloft, the paddock)
 *   make dump SEED=7 DIFFICULTY=0.5 THEME=wreck     (the Icebound Wreck: the bay, the deck, the hold, the stern)
 *
 * Legend: '.' empty  '#' ground  'B' brick  'X' present  'P' start  'F' goal.
 * The level is cut into chunks of --width columns so it fits a terminal.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "world/levelgen.h"

#define DEFAULT_WIDTH 120

static char glyph(TileType type)
{
    switch (type) {
    case TILE_GROUND:
        return '#';
    case TILE_BRICK:
        return 'B';
    case TILE_PRESENT:
        return 'X';
    case TILE_LADDER:
        return 'H';
    case TILE_ROCK:
        return ':';
    case TILE_ICE:
        return '~';
    case TILE_THIN_ICE:
        return 'o';
    case TILE_SHELF:
        return '=';
    case TILE_BELT:
        return '>';
    case TILE_CRACKED:
        return 'x';
    case TILE_GATE:
        return '#';
    case TILE_FROST_WALL:
        return '!';
    default:
        return '.';
    }
}

static void print_chunk(const Level *level, int first, int last)
{
    const int spawn_col = (int)(level->spawn.x / (float)TILE_SIZE);
    const int spawn_row = (int)(level->spawn.y / (float)TILE_SIZE) - 1;

    printf("columns %d-%d\n", first, last - 1);
    for (int row = 0; row < level->map.rows; row++) {
        for (int col = first; col < last; col++) {
            char ch = glyph(tilemap_get(&level->map, col, row));
            if (col == spawn_col && row == spawn_row) {
                ch = 'P';
            } else if (col == level->goal_col && row < level->goal_row &&
                       row >= level->goal_row - LEVEL_GOAL_POLE_ROWS) {
                ch = 'F';
            }
            putchar(ch);
        }
        putchar('\n');
    }
    putchar('\n');
}

/* How many columns of the floor are rotted boards (thin ice). */
static int rotted_columns(const TileMap *map)
{
    int n = 0;
    for (int col = 0; col < map->cols; col++) {
        n += tilemap_get(map, col, map->rows - 1) == TILE_THIN_ICE ? 1 : 0;
    }
    return n;
}

int main(int argc, char **argv)
{
    const unsigned long seed = argc > 1 ? strtoul(argv[1], NULL, 0) : 1ul;
    const float difficulty = argc > 2 ? strtof(argv[2], NULL) : 0.5f;
    const int width = argc > 3 ? atoi(argv[3]) : DEFAULT_WIDTH;

    const bool cave = argc > 4 && strcmp(argv[4], "cave") == 0;
    const bool lake = argc > 4 && strcmp(argv[4], "lake") == 0;
    const bool village = argc > 4 && strcmp(argv[4], "village") == 0;
    const bool workshop = argc > 4 && strcmp(argv[4], "workshop") == 0;
    const bool pass = argc > 4 && strcmp(argv[4], "pass") == 0;
    const bool wreck = argc > 4 && strcmp(argv[4], "wreck") == 0;
    const bool mine = argc > 4 && strcmp(argv[4], "mine") == 0;
    const bool falls = argc > 4 && strcmp(argv[4], "falls") == 0;
    const bool fort = argc > 4 && strcmp(argv[4], "fort") == 0;
    const bool stables = argc > 4 && strcmp(argv[4], "stables") == 0;
    const bool halls = argc > 4 && strcmp(argv[4], "halls") == 0;
    const LevelParams params = level_params_for_theme(halls ? LEVEL_THEME_HALLS : falls ? LEVEL_THEME_FALLS : fort ? LEVEL_THEME_FORT : stables ? LEVEL_THEME_STABLES : mine ? LEVEL_THEME_MINE : wreck ? LEVEL_THEME_WRECK : pass ? LEVEL_THEME_PASS : workshop ? LEVEL_THEME_WORKSHOP : village ? LEVEL_THEME_VILLAGE : lake ? LEVEL_THEME_LAKE : cave ? LEVEL_THEME_CAVE : LEVEL_THEME_FOREST,
                                                      difficulty);
    Level level;
    if (width <= 0 || !level_generate(&level, &params, (uint32_t)seed)) {
        fprintf(stderr, "could not generate the level\n");
        return EXIT_FAILURE;
    }

    printf("seed %lu, difficulty %.2f, %d columns\n\n", seed,
           (double)difficulty, level.map.cols);
    for (int first = 0; first < level.map.cols; first += width) {
        const int last = first + width < level.map.cols ? first + width
                                                        : level.map.cols;
        print_chunk(&level, first, last);
    }
    if (workshop) {
        const Workshop *w = &level.workshop;
        printf("workshop: hall %d-%d, boiler %d, exit %d | belts %d movers %d steams %d presses %d valves %d chutes %d | trundlers %d jumpers %d chuggers %d | elves %d yoyo %d\n",
               w->layout.hall_first, w->layout.hall_last, w->layout.boiler_first, w->layout.exit_first, belts_count(&w->belts), movers_count(&w->movers),
               steams_count(&w->steams), presses_count(&w->presses), valves_count(&w->valves), rollers_chutes(&w->rollers), trundlers_count(&w->trundlers),
               jumpers_count(&w->jumpers), chuggers_count(&w->chuggers), villagers_count(&level.villagers), level.lantern.yoyo && level.lantern.active ? 1 : 0);
    }
    if (pass) {
        const Pass *q = &level.pass;
        printf("pass: ravine %d slope %d-%d graveyard %d-%d summit %d exit %d staff %d | wanderers %d swordsmen %d archers %d | icicles %d drifts %d sleds %d zones %d shelters %d travelers %d\n",
               q->layout.ravine_first, q->layout.slope_first, q->layout.slope_last, q->layout.graveyard_first, q->layout.graveyard_last, q->layout.summit_first, q->layout.exit_first,
               q->layout.staff_col, wanderers_count(&q->wanderers), swordsmen_count(&q->swordsmen), archers_count(&q->archers), icicles_count(&q->icicles), drifts_count(&q->drifts),
               q->avalanche.sled_count, q->avalanche.zone_count, q->wind.shelter_count, villagers_count(&level.villagers));
    }
    if (wreck) {
        const Wreck *w = &level.wreck;
        int buried = 0;
        int second = 0;
        const float half = (float)(((3 + SCUTTLER_START_MARGIN_COLS) + (w->layout.exit_first - SCUTTLER_END_MARGIN_COLS)) / 2 * TILE_SIZE);
        for (int i = 0; i < MAX_SCUTTLERS; i++) {
            const Scuttler *c = &w->scuttlers.items[i];
            buried += c->active && c->state == SCUTTLER_BURIED ? 1 : 0;
            second += c->active && c->home_x >= half ? 1 : 0;
        }
        printf("wreck: gangway %d deck %d wheel %d hold %d-%d (%d spans) stern %d exit %d | gaps %d | scuttlers %d (buried %d, second half %d) parrots %d cannoneers %d | props %d deckhands %d bow %d\n",
               w->layout.gangway_first, w->layout.deck_first, w->layout.wheel_col, w->layout.hold_first, w->layout.hold_last, w->layout.hold_spans, w->layout.stern_first,
               w->layout.exit_first, w->layout.gap_count, scuttlers_count(&w->scuttlers), buried, second, parrots_count(&w->parrots), cannoneers_count(&w->cannoneers),
               w->props.count, villagers_count(&level.villagers), level.lantern.bow && level.lantern.active ? 1 : 0);
    }
    if (fort) {
        const FortLayout *f = &level.fort.layout;
        printf("fort: courtyard %d shield %d stair %d maze %d-%d (%d spans) battlement %d keep %d exit %d | gaps %d\n", f->courtyard_first, f->shield_col, f->stair_first, f->maze_first, f->maze_last,
               f->maze_spans, f->battlement_first, f->keep_first, f->exit_first, f->gap_count);
        printf("fort creatures: %d snowlings, %d knights, %d kites; shield %d\n", snowlings_count(&level.fort.snowlings), ice_knights_count(&level.fort.knights), kite_scouts_count(&level.fort.kites), level.lantern.shield && level.lantern.active ? 1 : 0);
        printf("fort hazards: %d icicle clusters, %d spike rows, %d drawbridges, %d sliders, %d portcullises, %d catapults, %d pups\n", icicles_count(&level.fort.icicles), spikes_count(&level.spikes),
               drawbridges_count(&level.fort.bridges), movers_count(&level.workshop.movers), portcullises_count(&level.fort.gates), catapults_count(&level.fort.catapults), villagers_count(&level.villagers));
    }
    if (stables) {
        const StablesLayout *s = &level.stables.layout;
        printf("stables: hall %d loft %d-%d paddock %d exit %d reins %d (%s) rings %d calves %d scarecrows %d crows %d brutes %d rotted-columns %d\n", s->hall_first, s->loft_first, s->loft_last, s->paddock_first, s->exit_first, s->reins_col,
               level.lantern.reins && level.lantern.active ? "placed" : "none", level.stables.rings.count, villagers_count(&level.villagers), scarecrows_count(&level.stables.scarecrows), crows_count(&level.stables.crows), brutes_count(&level.stables.brutes), rotted_columns(&level.map));
    }
    if (falls) {
        const FallsLayout *f = &level.falls.layout;
        printf("falls: camp %d climb %d walls %d,%d top %d cave %d-%d (door %d) rapids %d exit %d | gaps %d | seals %d\n",
               f->camp_first, f->climb_first, f->wall_col[0], f->wall_col[1], f->top_first, f->cave_first, f->cave_last, f->cave_door_col, f->rapids_first, f->exit_first,
               f->gap_count, villagers_count(&level.villagers));
        printf("falls: troopers %d piranhas %d walruses %d geysers %d icicles %d | harpoon %s at col %d\n", troopers_count(&level.falls.troopers), piranhas_count(&level.falls.piranhas),
               walruses_count(&level.falls.walruses), geysers_count(&level.falls.geysers), icicles_count(&level.falls.icicles),
               level.lantern.harpoon ? "yes" : "NO", (int)(level.lantern.base.x / (float)TILE_SIZE));
    }
    if (mine) {
        const MineLayout *m = &level.mine.layout;
        printf("mine: rail %d-%d (bay %d, torch %d) gilded %d-%d gallery %d-%d shaft %d-%d exit %d\n",
               m->rail_first, m->rail_last, m->bay_first, m->torch_col, m->gilded_first, m->gilded_last, m->gallery_first, m->gallery_last, m->shaft_first, m->shaft_last, m->exit_first);
        printf("mine: gremlins %d swoopers %d golems %d lamps %d\n", gremlins_count(&level.mine.gremlins), swoopers_count(&level.mine.swoopers), golems_count(&level.mine.golems),
               mine_lamps_count(&level.mine.lamps));
    }
    level_free(&level);
    return EXIT_SUCCESS;
}

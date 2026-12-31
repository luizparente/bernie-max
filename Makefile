# Bernie Max and the Rescue of Santa Claus
#
#   make            build the game (build/bernie-max), THEN the gate: it FAILS unless every unit
#                   test passes and `make coverage` reports 100% (see "Code coverage" in CLAUDE.md)
#   make build/bernie-max   only build the game (the inner loop; the gate is not run)
#   make run        the same build and gate, then play (a game that fails the gate is not played)
#   make stage      build the game (no gate) and start it in one stage, to test it (STAGE=house, the whole house
#                   stitched together, from the playroom, the default; or STAGE=frozen-forest; later one per stage)
#   make test       build and run the engine unit tests (no display needed)
#   make checks     the class rules asked of every creature, prop and pickup at once (tests/checks/); part of the gate
#   make art-sheet  STAGE=key: that stage's art beside approved art, to be OK'd before the stage is built -> build/art/
#   make shots      render reference screenshots to build/shots/ (no display)
#   make sounds     write every sound effect as a WAV to build/sounds/
#   make dump       print a generated level as ASCII (SEED=n DIFFICULTY=0..1)
#   make coverage  instrumented build, run everything, demand 100% line coverage
#   make SAN=1 ...  build with AddressSanitizer + UndefinedBehaviorSanitizer
#   make clean

CC         ?= cc
PKG_CONFIG ?= pkg-config
BUILD      := build

CFLAGS ?= -O2 -g
WARNINGS := -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wdouble-promotion \
            -Wstrict-prototypes -Wmissing-prototypes -Wcast-qual -Wformat=2 \
            -Wundef -Wvla
ALL_CFLAGS := -std=c11 $(WARNINGS) -MMD -MP -Iinclude $(CFLAGS)
LDLIBS     := -lm

ifdef SAN
ALL_CFLAGS += -fsanitize=address,undefined -fno-omit-frame-pointer
LDFLAGS    += -fsanitize=address,undefined
endif

SDL_CFLAGS := $(shell $(PKG_CONFIG) --cflags sdl2)
SDL_LIBS   := $(shell $(PKG_CONFIG) --libs sdl2)

# Source layout: headers live in include/<module>/, implementations in
# src/<module>/, and code includes them as "<module>/name.h". Modules:
#   core          constants, geometry, input, rng, camera, view
#   world         tile map, physics, levels, generator, the Game, trees, debris
#   player        Bernie, his projectiles
#   npc           penguins, snowmen
#   items         candy canes, the boomerang, coins
#   ui            font, HUD layout, menus, the title logo
#   sound         synth, the four soundtracks (music*), the sfx observer
#   presentation  fx, Bernie's animation, scarves (all read-only observers)
#   render        sprites, drawing, backdrop, lighting, text   (SDL)
#   platform      window and event loop, key map, audio output (SDL)
#
# One thing, one file: draw_*, sprite_*, voice_*, sfx_*, fx_*, player_*, game_* and
# level_* files are picked up by wildcard, so a new thing needs no Makefile edit.

# Engine: pure C, no SDL. Everything the unit tests link against.
CORE_SRC   := src/core/rng.c src/core/input.c src/core/padmap.c src/core/camera.c src/core/view.c src/core/json.c
GAME_SRC   := $(wildcard src/world/game_*.c)               # the rules between things
LEVEL_SRC  := $(wildcard src/world/level_*.c)              # the parts of the level generator
ROOMDATA_SRC := $(wildcard src/world/room_*.c)             # the rooms of the house, one file each
WORLD_SRC  := src/world/tilemap.c src/world/ring.c src/world/dialog.c src/world/plane.c src/world/sledge.c src/world/slide_course.c src/world/game_slide_music.c src/world/lava_spit.c src/world/thin_ice.c src/world/spring.c src/world/spikes.c src/world/belt.c src/world/warp.c src/world/cog.c src/world/tinsel.c src/world/attic.c src/world/mover.c src/world/steam.c src/world/press.c src/world/valve.c src/world/roller.c src/world/wind.c src/world/avalanche.c src/world/icicle.c src/world/drift.c src/world/pass_props.c src/world/mine_lamp.c src/world/quake.c src/world/rockfall.c src/world/mine_light.c src/world/physics.c src/world/levels.c \
              src/world/levelgen.c src/world/game.c src/world/tree.c src/world/debris.c \
              src/world/house.c src/world/housewalk.c src/world/livingroom.c src/world/carry.c $(ROOMDATA_SRC) src/world/stage.c src/world/worlds.c src/world/progress.c src/world/unlocks.c src/world/savefile.c \
              $(LEVEL_SRC) $(GAME_SRC)
ABILITY_SRC := $(wildcard src/player/player_*.c)            # one file per thing Bernie does
PLAYER_SRC := src/player/player.c src/player/projectile.c src/player/outfit.c $(ABILITY_SRC)
NPC_SRC    := src/npc/penguin.c src/npc/snowman.c src/npc/wake.c src/npc/bat.c src/npc/gull.c src/npc/grunt.c src/npc/gremlin.c src/npc/swooper.c src/npc/golem.c src/npc/sniper.c src/npc/crusher.c src/npc/tank.c src/npc/villager.c src/npc/bird.c src/npc/witch.c src/npc/sealion.c src/npc/freeze.c src/npc/burrower.c src/npc/worm_colour.c src/npc/enemy_ramp.c src/npc/trundler.c src/npc/jumper.c src/npc/chugger.c src/npc/fling.c src/npc/claire.c src/npc/companion.c src/npc/dog_path.c src/npc/barney.c src/npc/bone_ground.c src/npc/skeleton_fall.c src/npc/wanderer.c src/npc/swordsman.c src/npc/archer.c
ITEMS_SRC  := src/items/candycane.c src/items/icy_sword.c src/items/boomerang.c src/items/coins.c src/items/fire_lantern.c src/items/fireball.c src/items/yoyo.c src/items/bell_staff.c src/items/harpoon.c src/items/harpoon_steps.c src/items/stage_item.c
UI_SRC     := src/ui/font.c src/ui/hud.c src/ui/menu.c src/ui/pause.c src/ui/options.c src/ui/squares.c src/ui/wardrobe.c src/ui/items_page.c src/ui/title.c src/ui/worldmap.c
VOICE_SRC  := src/sound/chip.c $(wildcard src/sound/voice_*.c)   # one file per sound
SFX_SRC    := $(wildcard src/sound/sfx_*.c)                 # one file per thing that is heard
MUSIC_SRC  := src/sound/music.c src/sound/music_kit.c src/sound/music_tracks.c \
              src/sound/music_house.c src/sound/music_map.c src/sound/music_cave.c src/sound/music_lake.c src/sound/music_sky.c src/sound/music_village.c src/sound/music_foundry.c src/sound/music_workshop.c src/sound/music_boiler.c src/sound/music_pass_score.c src/sound/music_pass.c src/sound/music_pass_roll.c src/sound/music_slide.c src/sound/music_mine_score.c src/sound/music_mine.c src/sound/music_mine_rail.c src/sound/music_mine_warm.c   # the six soundtracks + their kit
MUSIC_SRC  += src/sound/music_stables_score.c src/sound/music_stables.c src/sound/music_stables_tense.c      # Reindeer Stables' two tracks
MUSIC_SRC  += src/sound/music_wreck_score.c src/sound/music_wreck.c src/sound/music_wreck_guns.c      # the Icebound Wreck's two tracks
MUSIC_SRC  += src/sound/music_fort.c      # the Snow Fort's three tracks
MUSIC_SRC  += src/sound/music_falls.c      # Arctic Falls' two tracks
MUSIC_SRC  += src/sound/music_clocktower.c      # the Clocktower's waltz (and its racing twin)
MUSIC_SRC  += src/sound/music_hotsprings.c      # the Hot Springs' two tracks
MUSIC_SRC  += src/sound/music_halls.c      # the Snow Queen's Halls' two tracks
MUSIC_SRC  += src/sound/music_finale_band.c src/sound/music_crypt.c src/sound/music_cemetery.c src/sound/music_sleigh.c      # the ending's six tracks
SOUND_SRC  := src/sound/synth.c $(MUSIC_SRC) src/sound/sfx.c $(VOICE_SRC) $(SFX_SRC)
FX_SRC     := $(wildcard src/presentation/fx_*.c)          # one file per thing that has effects
PRESENTATION_SRC := src/presentation/fx.c src/presentation/bernie_anim.c src/presentation/barney_anim.c src/presentation/wind_down.c \
                    src/presentation/scarf.c $(FX_SRC)
# Icebound Wreck (stage 9): its own files, listed apart so that they sit beside, not inside, the long lists above.
WORLD_SRC  += src/world/listing.c src/world/barrel.c src/world/wreck_props.c
WORLD_SRC  += src/world/level_falls.c src/world/geyser.c src/world/falls_props.c    # Arctic Falls
NPC_SRC    += src/npc/scuttler.c src/npc/parrot.c src/npc/cannoneer.c
WORLD_SRC  += src/world/drawbridge.c src/world/portcullis.c src/world/catapult.c src/world/fort_props.c      # the Snow Fort's machines
NPC_SRC    += src/npc/snowling.c src/npc/kite_scout.c src/npc/ice_knight.c      # the Snow Fort's creatures
NPC_SRC    += src/npc/scarecrow.c src/npc/crow.c src/npc/brute.c        # Reindeer Stables' creatures
NPC_SRC    += src/npc/trooper.c src/npc/piranha.c src/npc/walrus.c      # Arctic Falls' creatures
NPC_SRC    += src/npc/cog_beetle.c src/npc/cuckoo.c src/npc/gargoyle.c      # the Clocktower's creatures
WORLD_SRC  += src/world/clock_props.c src/world/clock_machines.c src/world/clock_switches.c src/world/clock_panels.c      # the Clocktower's works and scenery
NPC_SRC    += src/npc/steam_macaque.c src/npc/kettle_wisp.c src/npc/geyser_toad.c      # the Hot Springs' creatures
WORLD_SRC  += src/world/hot_props.c src/world/hot_pools.c      # ...their furniture, pools and fog banks
NPC_SRC    += src/npc/courtier.c src/npc/prism_sprite.c src/npc/glass_sentinel.c      # the Snow Queen's Halls' creatures
WORLD_SRC  += src/world/halls_props.c src/world/halls.c src/world/halls_supports.c
WORLD_SRC  += src/world/game_time_stop.c   # the watch's stopped time, in every stage
WORLD_SRC  += src/world/foe_shots.c src/world/game_ward.c      # every enemy shot, and the powers that knock them down
WORLD_SRC  += src/world/game_breaks.c      # what a held weapon frees and breaks
WORLD_SRC  += src/world/finale.c src/world/finale_script.c src/world/finale_parts.c      # the ending: its state and its words
WORLD_SRC  += src/world/sleigh_team.c      # where the nine reindeer stand
NPC_SRC    += src/npc/zombie.c src/npc/ghost.c src/npc/witch_boss.c   # the Cold Cemetery's dead and the Witch
ITEMS_SRC  += src/items/sunbeam.c
ITEMS_SRC  += src/items/shot_break.c   # what a shot breaks

ENGINE_SRC := $(CORE_SRC) $(WORLD_SRC) $(PLAYER_SRC) $(NPC_SRC) $(ITEMS_SRC) \
              $(UI_SRC) $(SOUND_SRC) $(PRESENTATION_SRC)

# Platform layer: window, input sampling, sprites, drawing, audio output (SDL).
SPRITE_SRC := $(wildcard src/render/sprite_*.c)             # one file per painted thing
DRAW_SRC   := $(wildcard src/render/draw_*.c)    # one file per thing that is drawn
ROOM_SRC   := $(wildcard src/render/room_*.c)    # the rooms: one painter per piece, the pen, the art
PLATFORM_SRC := src/platform/platform.c src/platform/gamepad.c src/platform/audio.c src/platform/basepath.c \
                src/render/sprites.c src/render/render.c src/render/render_menu.c \
                src/render/menu_style.c src/render/render_options.c src/render/render_wardrobe.c src/render/render_items.c src/render/item_icons.c src/render/outfit_dye.c src/render/render_worldmap.c \
                src/render/map_bernie.c src/render/map_armor.c src/render/map_hat.c src/render/map_props.c src/render/map_land.c \
                src/render/map_scenery.c src/render/map_aurora.c \
                src/render/backdrop.c src/render/backdrop_aurora.c src/render/backdrop_parts.c src/render/frost.c src/render/backdrop_cave.c src/render/backdrop_lake.c src/render/backdrop_falls.c src/render/backdrop_pass.c src/render/backdrop_mine.c src/render/mine_tiles.c src/render/pass_tiles.c src/render/skeleton_parts.c src/render/skeleton_heap.c src/render/skeleton_break.c src/render/backdrop_village.c src/render/backdrop_workshop.c src/render/backdrop_sky.c src/render/backdrop_slide.c src/render/lighting.c src/render/paint.c src/render/shape_canvas.c src/render/tumble.c src/render/shape_tone.c src/render/part_shapes.c \
                src/render/text.c src/render/text_small.c src/render/soft_glow.c $(DRAW_SRC) $(SPRITE_SRC) $(ROOM_SRC)

# The key bindings are data that needs only SDL's scancode header, so the tests
# can cover them without linking SDL.
KEYMAP_SRC := src/platform/keymap.c

PLATFORM_SRC += src/render/calf_art.c src/render/scarecrow_art.c src/render/brute_art.c src/render/whip_art.c      # Reindeer Stables' hand-shaded creature frames (generated by tools/stables_art.py)
PLATFORM_SRC += src/render/parrot_art.c src/render/bow_art.c src/render/deckhand_art.c src/render/wreck_tiles.c src/render/wreck_art.c src/render/shape_art.c src/render/cannoneer_art.c src/render/scuttler_art.c src/render/backdrop_wreck.c      # the Icebound Wreck's scenery
PLATFORM_SRC += src/render/backdrop_fort.c src/render/fort_tiles.c src/render/snowling_art.c src/render/kite_art.c src/render/knight_art.c      # the Snow Fort's scenery and creature art
PLATFORM_SRC += src/render/stables_tiles.c src/render/backdrop_stables.c src/render/backdrop_stables_parts.c      # Reindeer Stables' scenery
PLATFORM_SRC += src/render/harpoon_art.c
PLATFORM_SRC += src/render/santa_art.c      # Santa, pixel by pixel
PLATFORM_SRC += src/render/zombie_art.c     # the Grave Crawler, pixel by pixel
PLATFORM_SRC += src/render/reindeer_art.c   # Santa's reindeer, pixel by pixel
PLATFORM_SRC += src/render/trooper_art.c src/render/walrus_art.c src/render/sprite_falls_ledge.c      # Arctic Falls' hand-pixelled creatures
PLATFORM_SRC += src/render/clock_paint.c src/render/clock_art.c src/render/backdrop_clocktower.c src/render/clock_beetle_art.c src/render/clock_cuckoo_art.c src/render/clock_door_art.c src/render/clock_gargoyle_art.c src/render/clock_mouse_art.c src/render/clock_watch_art.c src/render/clock_prop_art.c      # the Clocktower's art (generated by tools/clocktower_art.py)
PLATFORM_SRC += src/render/hot_frame.c src/render/hot_puff.c src/render/steam_macaque_art.c src/render/kettle_wisp_art.c src/render/geyser_toad_art.c      # the Hot Springs' creature frames (generated by tools/hotsprings_art/emit.py)
PLATFORM_SRC += src/render/hot_prop_art.c src/render/hot_house_art.c src/render/fan_art.c src/render/snow_monkey_art.c src/render/hotsprings_tiles.c src/render/backdrop_hotsprings.c      # ...the fan, the captives, the tiles and the backdrop
PLATFORM_SRC += src/render/elf_art.c      # the Elf Workshop's elf and crate, hand-pixelled
PLATFORM_SRC += src/render/backdrop_flight.c src/render/backdrop_catacombs.c src/render/backdrop_cemetery.c src/render/backdrop_halls.c src/render/courtier_art.c src/render/prism_sprite_art.c src/render/sentinel_art.c      # the Snow Queen's Halls' scenery and creature art
APP_SRC   := src/main.c $(PLATFORM_SRC) $(KEYMAP_SRC) $(ENGINE_SRC)
TEST_SRC  := $(wildcard tests/*.c) $(KEYMAP_SRC) $(ENGINE_SRC)
CHECKS_SRC := $(wildcard tests/checks/*.c) tests/foes.c $(PLATFORM_SRC) $(KEYMAP_SRC) $(ENGINE_SRC)
SHOTS_SRC := tools/render_shots.c $(PLATFORM_SRC) $(KEYMAP_SRC) $(ENGINE_SRC)
ICON_SRC  := tools/make_icon.c $(PLATFORM_SRC) $(KEYMAP_SRC) $(ENGINE_SRC)       # writes Bernie's icon (render/draw_icon.c) as a Windows .ico
DUMP_SRC  := tools/dump_level.c $(ENGINE_SRC)
# The game played headless (tests/sdl/): main.c becomes a function the test calls, and the SDL
# calls and start-up steps it makes can be scripted and made to fail (tests/sdl/sdl_harness.h).
SDLTEST_WRAPS := SDL_Init SDL_InitSubSystem SDL_CreateWindow SDL_CreateRenderer SDL_GetRendererInfo \
    SDL_CreateRGBSurfaceWithFormat SDL_CreateTextureFromSurface SDL_CreateTexture SDL_UpdateTexture \
    SDL_calloc malloc calloc SDL_OpenAudioDevice SDL_CreateThread SDL_GetBasePath \
    mini_bernie_paint menu_init menu_art_create worldmap_art_create worldmap_init game_init game_init_stage game_init_room \
    sprites_create audio_init save_store world_get stage_at SDL_GetPerformanceCounter SDL_Delay \
    SDL_GetKeyboardState SDL_RenderPresent game_update carry_apply SDL_GetRendererOutputSize SDL_JoystickOpen
SDLTEST_SRC := tests/sdl/test_sdl.c tests/sdl/test_draw.c tests/sdl/test_outfit_draw.c tests/sdl/test_items_draw.c tests/sdl/test_creature_draw.c tests/sdl/test_village_draw.c tests/sdl/test_workshop_draw.c tests/sdl/test_pass_draw.c tests/sdl/test_slide_draw.c tests/sdl/test_wreck_draw.c tests/sdl/test_fort_draw.c tests/sdl/test_stables_draw.c tests/sdl/test_ice_draw.c tests/sdl/test_mine_draw.c tests/sdl/test_flame_light_draw.c tests/sdl/test_soft_glow.c tests/sdl/test_foot_snow.c tests/sdl/test_tile_uniformity.c tests/sdl/test_tumble_draw.c tests/sdl/test_claire_draw.c tests/sdl/test_barney_draw.c tests/sdl/test_icon.c tests/sdl/test_map_draw.c tests/sdl/test_room_draw.c $(wildcard tests/sdl/test_room_*_draw.c) tests/sdl/sdl_harness.c $(PLATFORM_SRC) $(KEYMAP_SRC) $(ENGINE_SRC) tests/sdl/test_falls_draw.c tests/sdl/test_finale_draw.c tests/sdl/test_every_state_draw.c
SOUNDS_SRC := tools/render_sounds.c src/sound/synth.c $(MUSIC_SRC) $(VOICE_SRC) src/core/rng.c src/world/game_foundry.c src/world/game_fort_music.c src/world/game_stables_music.c src/world/game_slide_music.c src/world/slide_course.c src/world/sledge.c src/world/game_boiler.c src/world/game_cart.c src/world/game_player.c src/world/avalanche.c src/world/barrel.c src/npc/cannoneer.c src/npc/bone_ground.c src/npc/enemy_ramp.c src/npc/fling.c src/npc/freeze.c src/world/listing.c src/world/physics.c src/world/tilemap.c src/world/game_rapids.c src/world/game_bell_chamber.c src/world/finale.c

comma := ,
obj = $(patsubst %.c,$(BUILD)/obj/%.o,$(1))

APP_BIN   := $(BUILD)/bernie-max
TEST_BIN  := $(BUILD)/run-tests
SHOTS_BIN := $(BUILD)/render-shots
ICON_BIN  := $(BUILD)/make-icon
DUMP_BIN  := $(BUILD)/dump-level
SOUNDS_BIN := $(BUILD)/render-sounds
CHECKS_BIN := $(BUILD)/checks/run-checks
# The headless game test sits in a folder of its own: the save file is kept beside the executable, so the test must not share (or wipe) the one the player plays with.
SDLTEST_BIN := $(BUILD)/sdltest/run-sdl-tests
SEED       ?= 1
DIFFICULTY ?= 0.5

SHEET_DIR  := $(BUILD)/art

.PHONY: all gate run stage test checks art-sheet sdltest shots sounds dump coverage cov-run clean
all: $(APP_BIN) gate

# The rule made a build failure: a game that does not pass all its tests, or does not have every
# line covered by them, is not a build. (Only the plain binary target, build/bernie-max, does not wait for it.)
gate: $(APP_BIN)
	$(MAKE) --no-print-directory test
	$(MAKE) --no-print-directory checks
	$(MAKE) --no-print-directory coverage

# `make run` builds, passes THE GATE, then plays. `make run NO_TESTS=1` skips the gate and plays the current code at once
# (make itself reads anything that starts with `--` as one of its own options, so `--no-tests` cannot be a make argument).
run: $(if $(NO_TESTS),$(APP_BIN),all)
	./$(APP_BIN)

# One stage, for testing it as stages are added: the plain build (no gate), straight into the stage, no menu, no map.
# STAGE is the stage's key (stage.c: frozen-forest, ...) or `house`, the house of the first game.
STAGE ?= house
stage: $(APP_BIN)
	./$(APP_BIN) --stage $(STAGE)

test: $(TEST_BIN)
	./$(TEST_BIN)

# The class rules (tests/checks/checks.h). Run from the repository's root; quiet unless something is new, fixed or stale.
checks: $(CHECKS_BIN)
	@SDL_VIDEODRIVER=dummy ./$(CHECKS_BIN)

art-sheet: $(CHECKS_BIN)
	@mkdir -p $(SHEET_DIR)
	@SDL_VIDEODRIVER=dummy ./$(CHECKS_BIN) --sheet $(STAGE) $(SHEET_DIR)

$(CHECKS_BIN): $(call obj,$(CHECKS_SRC))
	@mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $^ -o $@ $(SDL_LIBS) $(LDLIBS)

sdltest: $(SDLTEST_BIN)
	./$(SDLTEST_BIN)

shots: $(SHOTS_BIN)
	SDL_VIDEODRIVER=dummy ./$(SHOTS_BIN) $(BUILD)/shots

sounds: $(SOUNDS_BIN)
	@mkdir -p $(BUILD)/sounds
	./$(SOUNDS_BIN) $(BUILD)/sounds

dump: $(DUMP_BIN)
	./$(DUMP_BIN) $(SEED) $(DIFFICULTY) 120 $(THEME)

# The coverage rule (CLAUDE.md, "Code coverage"): every line under src/ and include/ must run at
# least once across the unit tests and the headless tools; the engine's by the unit tests alone.
# tools/coverage.py is the gate. The counters after the unit tests are kept in $(COV)/unit.
COV := build-cov
coverage:
	@find $(COV) -name '*.gcda' -delete 2>/dev/null || true
	$(MAKE) --no-print-directory BUILD=$(COV) CFLAGS="-O0 -g --coverage" LDFLAGS="--coverage" cov-run
	python3 tools/coverage.py $(COV) --unit $(COV)/unit

cov-run: $(APP_BIN) $(TEST_BIN) $(SHOTS_BIN) $(SOUNDS_BIN) $(DUMP_BIN) $(SDLTEST_BIN)
	./$(TEST_BIN) > /dev/null
	rm -rf $(BUILD)/unit && mkdir -p $(BUILD)/unit
	cd $(BUILD) && find obj \( -name '*.gcda' -o -name '*.gcno' \) -print0 | tar --null -T - -cf - | tar -xf - -C unit
	SDL_VIDEODRIVER=dummy ./$(SHOTS_BIN) $(BUILD)/shots > /dev/null
	@mkdir -p $(BUILD)/sounds
	./$(SOUNDS_BIN) $(BUILD)/sounds > /dev/null
	./$(DUMP_BIN) $(SEED) $(DIFFICULTY) > /dev/null
	./$(DUMP_BIN) $(SEED) $(DIFFICULTY) 120 cave > /dev/null
	./$(SDLTEST_BIN) > /dev/null

$(DUMP_BIN): $(call obj,$(DUMP_SRC))
	$(CC) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(SOUNDS_BIN): $(call obj,$(SOUNDS_SRC))
	$(CC) $(LDFLAGS) $^ -o $@ $(LDLIBS)

# The Windows build puts Bernie into the executable as its file icon (Explorer, the taskbar): the .ico is painted by make-icon, wrapped into a
# resource by windres and linked in. Elsewhere (and with APP_ICON= on the command line) there is nothing to add.
ifeq ($(OS),Windows_NT)
APP_ICON := $(BUILD)/icon.o
endif

$(BUILD)/icon.ico: $(ICON_BIN)
	./$(ICON_BIN) $@

$(BUILD)/icon.o: $(BUILD)/icon.ico
	echo '1 ICON "$(BUILD)/icon.ico"' > $(BUILD)/icon.rc
	windres $(BUILD)/icon.rc -O coff -o $@

$(ICON_BIN): $(call obj,$(ICON_SRC))
	$(CC) $(LDFLAGS) $^ -o $@ $(SDL_LIBS) $(LDLIBS)

# Windows takes at most 32767 characters for one command and the game's object list is longer than that, so there it is handed to gcc in a file.
# (Windows only: the make that macOS ships is too old to write one.)
$(APP_BIN): $(call obj,$(APP_SRC)) $(APP_ICON)
ifeq ($(OS),Windows_NT)
	$(file >$@.objs,$^)
	$(CC) $(LDFLAGS) @$@.objs -o $@ $(SDL_LIBS) $(LDLIBS)
else
	$(CC) $(LDFLAGS) $^ -o $@ $(SDL_LIBS) $(LDLIBS)
endif

$(SHOTS_BIN): $(call obj,$(SHOTS_SRC))
	$(CC) $(LDFLAGS) $^ -o $@ $(SDL_LIBS) $(LDLIBS)

# The tests wrap malloc and calloc so that any single allocation can be made to fail
# (tests/alloc_fault.h): every out-of-memory path of the game is run, not just written.
$(TEST_BIN): $(call obj,$(TEST_SRC))
	$(CC) $(LDFLAGS) -Wl,--wrap=malloc -Wl,--wrap=calloc $^ -o $@ $(LDLIBS)

# main.c is compiled once more for the SDL tests, as a function (app_main) they can call.
$(BUILD)/obj/tests/sdl/app_main.o: src/main.c
	@mkdir -p $(dir $@)
	$(CC) $(ALL_CFLAGS) $(SDL_CFLAGS) -Dmain=app_main -include tests/sdl/sdl_harness.h -c $< -o $@

$(SDLTEST_BIN): $(call obj,$(SDLTEST_SRC)) $(BUILD)/obj/tests/sdl/app_main.o
	@mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $(addprefix -Wl$(comma)--wrap=,$(SDLTEST_WRAPS)) $^ -o $@ $(SDL_LIBS) $(LDLIBS)

$(BUILD)/obj/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(ALL_CFLAGS) $(SDL_CFLAGS) -c $< -o $@

# `make clean` keeps the player's save file (progress and money): it is moved out of the build folder and back.
clean:
	@if [ -f $(BUILD)/.bernie-max.json ]; then mv $(BUILD)/.bernie-max.json .bernie-max.json.keep; fi
	rm -rf $(BUILD)
	@if [ -f .bernie-max.json.keep ]; then mkdir -p $(BUILD) && mv .bernie-max.json.keep $(BUILD)/.bernie-max.json; fi

-include $(shell find $(BUILD) -name '*.d' 2>/dev/null)

# Bernie Max and the Rescue of Santa Claus
#
#   make            build the game           (build/bernie-max)
#   make run        build and play
#   make test       build and run the engine unit tests (no display needed)
#   make shots      render reference screenshots to build/shots/ (no display)
#   make sounds     write every sound effect as a WAV to build/sounds/
#   make dump       print a generated level as ASCII (SEED=n DIFFICULTY=0..1)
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
#   sound         synth, music, the sfx observer
#   presentation  fx, Bernie's animation, scarves (all read-only observers)
#   render        sprites, drawing, backdrop, lighting, text   (SDL)
#   platform      window and event loop, key map, audio output (SDL)
#
# One thing, one file: draw_*, sprite_*, voice_*, sfx_*, fx_*, player_*, game_* and
# level_* files are picked up by wildcard, so a new thing needs no Makefile edit.

# Engine: pure C, no SDL. Everything the unit tests link against.
CORE_SRC   := src/core/rng.c src/core/input.c src/core/camera.c src/core/view.c src/core/json.c
GAME_SRC   := $(wildcard src/world/game_*.c)               # the rules between things
LEVEL_SRC  := $(wildcard src/world/level_*.c)              # the parts of the level generator
WORLD_SRC  := src/world/tilemap.c src/world/physics.c src/world/levels.c \
              src/world/levelgen.c src/world/game.c src/world/tree.c src/world/debris.c \
              src/world/stage.c src/world/worlds.c src/world/progress.c src/world/savefile.c \
              $(LEVEL_SRC) $(GAME_SRC)
ABILITY_SRC := $(wildcard src/player/player_*.c)            # one file per thing Bernie does
PLAYER_SRC := src/player/player.c src/player/projectile.c $(ABILITY_SRC)
NPC_SRC    := src/npc/penguin.c src/npc/snowman.c
ITEMS_SRC  := src/items/candycane.c src/items/boomerang.c src/items/coins.c
UI_SRC     := src/ui/font.c src/ui/hud.c src/ui/menu.c src/ui/pause.c src/ui/title.c src/ui/worldmap.c
VOICE_SRC  := src/sound/chip.c $(wildcard src/sound/voice_*.c)   # one file per sound
SFX_SRC    := $(wildcard src/sound/sfx_*.c)                 # one file per thing that is heard
SOUND_SRC  := src/sound/synth.c src/sound/music.c src/sound/sfx.c $(VOICE_SRC) $(SFX_SRC)
FX_SRC     := $(wildcard src/presentation/fx_*.c)          # one file per thing that has effects
PRESENTATION_SRC := src/presentation/fx.c src/presentation/bernie_anim.c \
                    src/presentation/scarf.c $(FX_SRC)
ENGINE_SRC := $(CORE_SRC) $(WORLD_SRC) $(PLAYER_SRC) $(NPC_SRC) $(ITEMS_SRC) \
              $(UI_SRC) $(SOUND_SRC) $(PRESENTATION_SRC)

# Platform layer: window, input sampling, sprites, drawing, audio output (SDL).
SPRITE_SRC := $(wildcard src/render/sprite_*.c)             # one file per painted thing
DRAW_SRC   := $(wildcard src/render/draw_*.c)    # one file per thing that is drawn
PLATFORM_SRC := src/platform/platform.c src/platform/audio.c src/platform/basepath.c \
                src/render/sprites.c src/render/render.c src/render/render_menu.c \
                src/render/menu_style.c src/render/render_worldmap.c \
                src/render/map_bernie.c src/render/map_props.c src/render/map_land.c \
                src/render/map_scenery.c \
                src/render/backdrop.c src/render/lighting.c src/render/paint.c \
                src/render/text.c $(DRAW_SRC) $(SPRITE_SRC)

# The key bindings are data that needs only SDL's scancode header, so the tests
# can cover them without linking SDL.
KEYMAP_SRC := src/platform/keymap.c

APP_SRC   := src/main.c $(PLATFORM_SRC) $(KEYMAP_SRC) $(ENGINE_SRC)
TEST_SRC  := $(wildcard tests/*.c) $(KEYMAP_SRC) $(ENGINE_SRC)
SHOTS_SRC := tools/render_shots.c $(PLATFORM_SRC) $(KEYMAP_SRC) $(ENGINE_SRC)
DUMP_SRC  := tools/dump_level.c $(ENGINE_SRC)
SOUNDS_SRC := tools/render_sounds.c src/sound/synth.c src/sound/music.c $(VOICE_SRC) src/core/rng.c

obj = $(patsubst %.c,$(BUILD)/obj/%.o,$(1))

APP_BIN   := $(BUILD)/bernie-max
TEST_BIN  := $(BUILD)/run-tests
SHOTS_BIN := $(BUILD)/render-shots
DUMP_BIN  := $(BUILD)/dump-level
SOUNDS_BIN := $(BUILD)/render-sounds
SEED       ?= 1
DIFFICULTY ?= 0.5

.PHONY: all run test shots sounds dump clean
all: $(APP_BIN)

run: $(APP_BIN)
	./$(APP_BIN)

test: $(TEST_BIN)
	./$(TEST_BIN)

shots: $(SHOTS_BIN)
	SDL_VIDEODRIVER=dummy ./$(SHOTS_BIN) $(BUILD)/shots

sounds: $(SOUNDS_BIN)
	@mkdir -p $(BUILD)/sounds
	./$(SOUNDS_BIN) $(BUILD)/sounds

dump: $(DUMP_BIN)
	./$(DUMP_BIN) $(SEED) $(DIFFICULTY)

$(DUMP_BIN): $(call obj,$(DUMP_SRC))
	$(CC) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(SOUNDS_BIN): $(call obj,$(SOUNDS_SRC))
	$(CC) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(APP_BIN): $(call obj,$(APP_SRC))
	$(CC) $(LDFLAGS) $^ -o $@ $(SDL_LIBS) $(LDLIBS)

$(SHOTS_BIN): $(call obj,$(SHOTS_SRC))
	$(CC) $(LDFLAGS) $^ -o $@ $(SDL_LIBS) $(LDLIBS)

$(TEST_BIN): $(call obj,$(TEST_SRC))
	$(CC) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD)/obj/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(ALL_CFLAGS) $(SDL_CFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD)

-include $(shell find $(BUILD) -name '*.d' 2>/dev/null)

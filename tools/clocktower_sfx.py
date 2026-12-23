import sys
def pair(name, what, body, extra=""):
    head = "/*\n * sfx_%s.[ch] - %s\n */\n" % (name, what)
    guard = "BERNIE_SFX_%s_H" % name.upper()
    open("include/sound/sfx_%s.h" % name, "w").write(head + "#ifndef %s\n#define %s\n\n#include \"sound/sfx.h\"\n\nvoid sfx_observe_%s(Sfx *sfx, const Game *game);\n\n#endif /* %s */\n" % (guard, guard, name, guard))
    open("src/sound/sfx_%s.c" % name, "w").write(head + "#include \"sound/sfx_%s.h\"\n\n#include \"sound/sfx_emit.h\"\n\n#define SPREAD 0.08f\n%svoid sfx_observe_%s(Sfx *sfx, const Game *game)\n{\n    if (!game->clocktower.present) {\n        return;\n    }\n%s}\n" % (name, extra, name, body))

def loop(maxn, typ, var, arr, x, rows):
    s = "    for (int i = 0; i < %s; i++) {\n        const %s *%s = &%s.items[i];\n        const float x = %s;\n" % (maxn, typ, var, arr, x)
    for bits, sounds in rows:
        s += "        if (%s->events & %s) {\n" % (var, bits)
        for snd in sounds:
            s += "            sfx_emit(sfx, game, %s, x, SPREAD);\n" % snd
        s += "        }\n"
    return s + "    }\n"

pair("cog_beetles", "The Cog Beetles: the tick of their clockwork as they walk, the ratchet as they wind up, the snip of the pincers and the clatter as one is struck.",
     loop("MAX_COG_BEETLES", "CogBeetle", "beetle", "game->clocktower.beetles", "beetle->body.pos.x + beetle->body.size.x / 2.0f",
          [("BEETLE_EVENT_TICK", ["SOUND_COG_TICK"]), ("BEETLE_EVENT_REAR", ["SOUND_COG_REAR"]), ("BEETLE_EVENT_NIP", ["SOUND_COG_NIP"]), ("BEETLE_EVENT_STRUCK", ["SOUND_COG_HIT"])]))
pair("cuckoos", "The Cuckoo Sentries: the chime of the door, the spring that throws one out, the castanet clack of its wings, the door shutting behind it and the squawk as it is struck.",
     loop("MAX_CUCKOOS", "Cuckoo", "cuckoo", "game->clocktower.cuckoos", "cuckoo->body.pos.x + cuckoo->body.size.x / 2.0f",
          [("CUCKOO_EVENT_CHIME", ["SOUND_SENTRY_CHIME"]), ("CUCKOO_EVENT_LAUNCH", ["SOUND_SENTRY_LAUNCH"]), ("CUCKOO_EVENT_CLACK", ["SOUND_SENTRY_CLACK"]),
           ("CUCKOO_EVENT_SHUT", ["SOUND_SENTRY_SHUT"]), ("CUCKOO_EVENT_STRUCK", ["SOUND_SENTRY_HIT"])]))
pair("gargoyles", "The Chime Gargoyles: the low bell tone as one rears, the clang of the hammer and the ring of sound racing out, its grunt at the first blow and the stone breaking at the last.",
     loop("MAX_GARGOYLES", "Gargoyle", "gargoyle", "game->clocktower.gargoyles", "gargoyle->body.pos.x + gargoyle->body.size.x / 2.0f",
          [("GARGOYLE_EVENT_REAR", ["SOUND_GARGOYLE_REAR"]), ("GARGOYLE_EVENT_SLAM", ["SOUND_GARGOYLE_SLAM", "SOUND_GARGOYLE_RING"]),
           ("GARGOYLE_EVENT_HURT", ["SOUND_GARGOYLE_HURT"]), ("GARGOYLE_EVENT_STRUCK", ["SOUND_GARGOYLE_HIT"])]))

works = loop("MAX_CLOCK_MACHINES", "ClockMachine", "machine", "game->clocktower.machines", "machine->x",
             [("CMACH_EVENT_TICK", ["SOUND_PENDULUM_TOCK"]), ("CMACH_EVENT_WARN", ["SOUND_PAWL_CLICK"]), ("CMACH_EVENT_SNAP", ["SOUND_PAWL_SNAP"]),
              ("CMACH_EVENT_DROP", ["SOUND_WEIGHT_DROP"]), ("CMACH_EVENT_THUD", ["SOUND_WEIGHT_THUD"])])
works += """    for (int i = 0; i < MAX_CLOCK_SWITCHES; i++) {
        const ClockSwitch *thing = &game->clocktower.switches.items[i];
        if (thing->events & CSWITCH_EVENT_LEVER) {
            sfx_emit(sfx, game, SOUND_CLOCK_LEVER, thing->base.x, SPREAD);
        }
        if (thing->events & CSWITCH_EVENT_WIND) {
            sfx_emit(sfx, game, SOUND_CLOCK_WIND, thing->base.x, SPREAD);
        }
    }
    for (int i = 0; i < MAX_CLOCK_PANELS; i++) {
        const ClockPanel *panel = &game->clocktower.panels.items[i];
        if (panel->events & CPANEL_EVENT_SLIDE) {
            sfx_emit(sfx, game, SOUND_BRASS_PANEL, clock_panel_rect(panel).x, SPREAD);
        }
    }
    for (int i = 0; i < MAX_WARPS; i++) {                                  /* the pneumatic mail tubes */
        const Warp *tube = &game->workshop.warps.items[i];
        if (tube->events & WARP_EVENT_ENTER) {
            sfx_emit(sfx, game, SOUND_TUBE_IN, tube->in.x, SPREAD);
        }
        if (tube->events & WARP_EVENT_EXIT) {
            sfx_emit(sfx, game, SOUND_TUBE_OUT, tube->out.x, SPREAD);
        }
    }
    if (game->clocktower.events & CLOCK_EVENT_CLANK) {
        sfx_emit(sfx, game, SOUND_TEETH_CLANK, sfx_player_x(game), SPREAD);
    }
"""
pair("clock_works", "The tower's works: a great pendulum's tock, a pawl's click and snap, a counterweight's chain and thud, the levers and keys, the brass panels, the mail tubes and the clank when the works catch him.", works)

watch = """    const Clocktower *tower = &game->clocktower;
    const float x = sfx_player_x(game);
    if (tower->events & CLOCK_EVENT_PULSE) {
        sfx_emit(sfx, game, SOUND_WATCH_PULSE, x, 0.0f);
    }
    if (tower->events & CLOCK_EVENT_PULSE_WIDE) {
        sfx_emit(sfx, game, SOUND_WATCH_WIDE, x, 0.0f);
    }
    if (tower->events & CLOCK_EVENT_TIME_RUNS) {
        sfx_emit(sfx, game, SOUND_WATCH_END, x, 0.0f);
    }
"""
s = watch
# (the watch is carried on into later stages: its sounds are not the tower's alone)
head = "/*\n * sfx_watch.[ch] - The Chrono Pocket Watch: the 'ting' as it comes wound full, the pulse (and the deeper charged one) and the ticks hurrying back as time runs true. Heard wherever he carries it.\n */\n"
open("include/sound/sfx_watch.h", "w").write(head + "#ifndef BERNIE_SFX_WATCH_H\n#define BERNIE_SFX_WATCH_H\n\n#include \"sound/sfx.h\"\n\nvoid sfx_observe_watch(Sfx *sfx, const Game *game);\n\n#endif /* BERNIE_SFX_WATCH_H */\n")
open("src/sound/sfx_watch.c", "w").write(head + "#include \"sound/sfx_watch.h\"\n\n#include \"core/tuning.h\"\n#include \"sound/sfx_emit.h\"\n\nvoid sfx_observe_watch(Sfx *sfx, const Game *game)\n{\n" + watch +
    "    const Player *him = &game->player;\n    const bool full = him->has_lantern && him->lantern_is_watch && him->cannon_charging && him->cannon_charge >= WATCH_CHARGE_TIME;\n    if (full && !sfx->watch_charged) {\n        sfx_emit(sfx, game, SOUND_WATCH_CHARGED, x, 0.0f);\n    }\n    sfx->watch_charged = full;\n}\n")

pair("clock_finale", "Midnight: the jammed gear snapping free, the great bell's strokes and the sleigh runner landing.",
"""    const Clocktower *tower = &game->clocktower;
    const float x = sfx_player_x(game);
    if (tower->events & CLOCK_EVENT_SNAP) {
        sfx_emit(sfx, game, SOUND_GEAR_FREE, x, 0.0f);
    }
    if (tower->events & CLOCK_EVENT_TOLL) {
        sfx_emit(sfx, game, SOUND_MIDNIGHT_TOLL, x, 0.0f);
    }
    if (tower->events & CLOCK_EVENT_RUNNER) {
        sfx_emit(sfx, game, SOUND_RUNNER_CLANG, tower->runner.x, 0.0f);
    }
""")

def sub(p, old, new):
    s = open(p).read()
    if new.strip() in s:
        return
    assert old in s, (p, old)
    open(p, 'w').write(s.replace(old, new, 1))

names = ["cog_beetles", "cuckoos", "gargoyles", "clock_works", "watch", "clock_finale"]
sub('src/sound/sfx.c', '    sfx_observe_villagers(sfx, game);\n', '    sfx_observe_villagers(sfx, game);\n' + ''.join('    sfx_observe_%s(sfx, game);\n' % n for n in names))
sub('src/sound/sfx.c', '#include "sound/sfx_walruses.h"\n', '#include "sound/sfx_walruses.h"\n' + ''.join('#include "sound/sfx_%s.h"\n' % n for n in names))
sub('include/sound/sfx.h', '    bool cannon_charged;                   /* the cannon\'s charge was full', '    bool watch_charged;                    /* the watch\'s charge was full (sfx_watch.h) */\n    bool cannon_charged;                   /* the cannon\'s charge was full')
sub('src/sound/sfx_warps.c', '    if (game->pass.present) {\n        return;                                 /* (the pass\'s snowbank tunnels sound in sfx_pass.c) */',
    '    if (game->pass.present || game->clocktower.present) {\n        return;                                 /* (the pass\'s snowbank tunnels sound in sfx_pass.c, the tower\'s mail tubes in sfx_clock_works.c) */')
p = 'src/sound/sfx_villagers.c'
s = open(p).read()
if 'SOUND_MOUSE_CRACK' not in s:
    s = s.replace('k_crack[8]', 'k_crack[9]').replace('k_freed[8]', 'k_freed[9]').replace('k_cheer[8]', 'k_cheer[9]').replace('k_all[8]', 'k_all[9]')
    s = s.replace('SOUND_SEAL_CRACK };', 'SOUND_SEAL_CRACK, SOUND_MOUSE_CRACK };').replace('SOUND_SEAL_FREED };', 'SOUND_SEAL_FREED, SOUND_MOUSE_FREED };')
    s = s.replace('SOUND_SEAL_CHEER };', 'SOUND_SEAL_CHEER, SOUND_MOUSE_CHEER };').replace('SOUND_SEALS_FREED };', 'SOUND_SEALS_FREED, SOUND_MICE_FREED };')
    s = s.replace("the stables' calves and the falls' seal pups (last) have their own sounds.", "the stables' calves, the falls' seal pups and the tower's clock-mice (last) have their own sounds.")
    s = s.replace('const int set = game->falls.present ? 7 :', 'const int set = game->clocktower.present ? 8 : game->falls.present ? 7 :')
    open(p, 'w').write(s)
sub('src/sound/sfx_pickups.c', 'game->player.lantern_is_harpoon ? SOUND_HARPOON_PICKUP :', 'game->player.lantern_is_watch ? SOUND_WATCH_PICKUP : game->player.lantern_is_harpoon ? SOUND_HARPOON_PICKUP :')

p = 'tools/render_sounds.c'
import re
sys.path.insert(0, 'tools')
src = open('tools/clocktower_voices.py').read()
ids = re.findall(r'^ \("([a-z_]+)", "([A-Z_]+)",', src, re.M)
s = open(p).read()
if 'SOUND_COG_TICK' not in s:
    s = s.replace('    [SOUND_BLOW] = "blow",\n', ''.join('    [SOUND_%s] = "%s",\n' % (i, n) for n, i in ids) + '    [SOUND_BLOW] = "blow",\n')
    open(p, 'w').write(s)
sub('include/world/clocktower.h', '    CLOCK_EVENT_RUNNER = 32     /* the sleigh runner has landed */', '    CLOCK_EVENT_RUNNER = 32,    /* the sleigh runner has landed */\n    CLOCK_EVENT_CLANK = 64      /* the works have caught him */')
sub('src/world/game_clock_works.c', '    clock_switches_update(&tower->switches);\n', '    tower->events &= (uint8_t)~CLOCK_EVENT_CLANK;\n    clock_switches_update(&tower->switches);\n')
sub('src/world/game_clock_works.c', '            (void)player_bump(&game->player, game_player_center_x(game) < machine->x ? -1 : 1);\n            return;',
    '            if (player_bump(&game->player, game_player_center_x(game) < machine->x ? -1 : 1)) {\n                game->clocktower.events |= CLOCK_EVENT_CLANK;\n            }\n            return;')

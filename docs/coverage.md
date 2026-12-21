# The coverage rule in full

(Moved from CLAUDE.md on 2026-12-21.)

## Code coverage: 100%, never violated (2026-12-07)

**Every executable line and every function under `src/` and `include/` is run by the tests. This rule is never
violated, never "mostly", never "later".** The user made it a standing project rule on 2026-12-07 after the
code-quality refactor. It is enforced by a gate, not by good intentions:

```
make coverage      # instrumented build (build-cov/), runs everything, then tools/coverage.py; exit 1 on any gap
```

`tools/coverage.py` merges gcov counters from every run and prints each line that never ran, with its source text. It demands
two things, both 100% of lines **and** of functions (branches are reported, to guide test writing, not gated):

1. **The engine** (`core`, `world`, `player`, `npc`, `items`, `ui`, `sound`, `presentation`, `platform/keymap.c`) by the **unit
   tests alone** (`make test`). A line that only runs while a screenshot is taken is not tested.
2. **The rest** (`main.c`, `platform/`, `render/`) by all headless runs together: `tools/render_shots.c` (a scene for every
   draw state), and `tests/sdl/test_sdl.c` (the real game, `main.c` compiled as `app_main`, played from a script of key
   presses on SDL's dummy video/audio drivers; `tests/sdl/sdl_harness.c` wraps the SDL calls so any of them, and any
   start-up step, can be made to fail on demand).

How the unreachable-looking lines are covered (in this order; an exemption is the last resort):
- failed `malloc`/`calloc` in engine code: `tests/alloc_fault.h`, `alloc_sweep()` fails each allocation in turn (the unit-test binary
  links `--wrap=malloc,calloc`); each allocating function gets a sweep in `tests/test_alloc.c`; the sanitizer run proves no leaks;
- failed SDL/OS call in `render/`/`platform/`: `fault_arm(FAULT_x, n)` in `tests/sdl/sdl_harness.h`; a new call to make failable goes into
  `SDLTEST_WRAPS` (Makefile) and `sdl_harness.c`;
- code nothing can reach is **dead code or a bad shape**: delete it or restructure it so it is real (a table, a loop, a merged `default:`, an
  input parameter a test can set: `title_build_text`, `game_init_blank`). Prove a pure refactor with identical `make dump`/`make sounds`/`make shots`.

**Exemptions** exist only for code that cannot run without a real device or an OS failure no wrap can cause, **never engine code**:
`/* cov-exempt: reason */` (a line), `cov-exempt-start:`/`cov-exempt-end` (a block), `cov-exempt-file:` (a file). Each needs a reason, is
printed by `make coverage` on every run, and **must be named in the report as a deviation**. Never add one to turn a build green.

**Every piece of new code added from now on is covered 100% too, in the same change** (the user's explicit order, 2026-12-07). New
file, new function, new branch, bug fix, tweak, refactor: the lines it adds or touches must run in a test before the work is
reported done, and the baseline never drops (the gate is absolute, so one uncovered new line fails `make coverage`). Concretely:
- a new engine thing ships with its unit tests (and its failed-allocation sweep if it allocates); a new draw call ships with the
  `tools/render_shots.c` scenes that paint each of its branches; a new `main.c`/`platform` path ships with a `tests/sdl` script or fault;
- never loosen the gate to fit new code: no edits to `tools/coverage.py` thresholds/scope/`ENGINE` list, no dropping files from the
  Makefile lists or `SDLTEST_WRAPS`, no `cov-exempt` to skip a line you could test, no deleting a test to make a line "dead";
- never write code you do not intend to test: defensive branches and `default:` cases that no test can reach are not added;
- report the `make coverage` figures (lines, functions) in the end-of-task report; "not run" or "couldn't finish" is stated, not hidden.

Rules that go with it: tests are written *with* the code (a feature without its tests is unfinished); a test must assert an effect, not
merely run a line; a bug fix adds the test that failed; tests are never deleted or weakened to dodge a gap; a new file nothing runs is
reported as NOT MEASURED. Where it goes in a change: `feature-workflow` step 5, `code-quality` ("Code coverage"), `verify-visuals` (a shot per draw state).


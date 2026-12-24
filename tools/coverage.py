#!/usr/bin/env python3
"""coverage.py - the project's 100% line-coverage gate (see CLAUDE.md, "Code coverage").

    make coverage          builds with --coverage, runs everything, then runs this

Two demands, both 100% of lines:
  1. the engine (src/core, world, player, npc, items, ui, sound, presentation and
     the key map) by the unit tests ALONE (`--unit DIR`, a copy of the counters taken
     after `make test` and before anything else ran): engine code is tested, not just
     seen running in a screenshot;
  2. everything under src/ and include/ by all the runs together (unit tests, the
     screenshot tool, the sound and level tools, the headless platform check).

It reads the .gcda files the instrumented binaries left under BUILD/obj, runs
`gcov` (JSON output) on each, merges the counts of every binary (the unit tests,
the screenshot tool, the headless platform check all share the same object files
and add up) and demands that every executable line of every file under src/ and
include/ ran at least once.  It exits 1 and lists the missing lines otherwise.

Line, function and branch figures are all printed; only lines and functions are
gated (branch coverage is reported to guide test writing).

Exemptions are the only way a line may stay unrun, and they are deliberately
loud: written in the source, with a reason, listed by this tool on every run.

    foo();  /* cov-exempt: reason */          this line
    /* cov-exempt-start: reason */ ... /* cov-exempt-end */     a block
    /* cov-exempt-file: reason */             the whole file

Only for what cannot run without a real device or a failing OS/library call (see
the rule in CLAUDE.md); never for engine code, which can always be tested.
"""
import glob
import json
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SCOPE = ("src/", "include/")

LINE = re.compile(r"cov-exempt:\s*(.*?)\s*(?:\*/|$)")
START = re.compile(r"cov-exempt-start:\s*(.*?)\s*(?:\*/|$)")
END = re.compile(r"cov-exempt-end")
FILE = re.compile(r"cov-exempt-file:\s*(.*?)\s*(?:\*/|$)")


def gather(build):
    """Merged coverage: {file: {line: count}}, {file: {function: count}}, branches."""
    lines, funcs, branches = {}, {}, {}
    with tempfile.TemporaryDirectory() as tmp:
        for d in ("src", "include"):
            os.symlink(os.path.join(ROOT, d), os.path.join(tmp, d))
        for gcda in glob.glob(os.path.join(build, "obj", "**", "*.gcda"), recursive=True):
            gcda = os.path.abspath(gcda)
            out = subprocess.run(
                ["gcov", "-b", "-c", "--json-format", "--stdout",
                 "-o", os.path.dirname(gcda), gcda],
                cwd=tmp, capture_output=True, text=True, check=False).stdout
            for text in out.splitlines():
                if not text.startswith("{"):
                    continue
                for f in json.loads(text)["files"]:
                    name = f["file"]
                    if not name.startswith(SCOPE):
                        continue
                    fl = lines.setdefault(name, {})
                    fn = funcs.setdefault(name, {})
                    br = branches.setdefault(name, {})
                    for ln in f["lines"]:
                        n = ln["line_number"]
                        fl[n] = fl.get(n, 0) + ln["count"]
                        for i, b in enumerate(ln["branches"]):
                            key = (n, i)
                            br[key] = br.get(key, 0) + b["count"]
                    for fx in f["functions"]:
                        fn[fx["name"]] = fn.get(fx["name"], 0) + fx["execution_count"]
    return lines, funcs, branches


def holds_only_data(build, path):
    """True when the compiler made no code of `path` (a picture's rows and colours): there is nothing in it to run.

    The built object is asked, not the source text: a file with one function in it has a code symbol, and a file that was never
    built has no object at all. Both stay gated."""
    obj = os.path.join(build, "obj", os.path.splitext(path)[0] + ".o")
    if not os.path.isfile(obj):
        return False
    out = subprocess.run(["nm", obj], capture_output=True, text=True, check=False)
    kinds = [ln.split()[-2] for ln in out.stdout.splitlines() if len(ln.split()) >= 2]
    return out.returncode == 0 and bool(kinds) and not any(k in "TtWwi" for k in kinds)


def exemptions(path):
    """(exempt line set, whole-file reason or None, [(line, reason)], [problems])."""
    exempt, listed, problems, whole = set(), [], [], None
    block = None
    try:
        with open(os.path.join(ROOT, path), errors="replace") as fh:
            text = fh.read().splitlines()
    except OSError:
        return exempt, whole, listed, problems
    for n, line in enumerate(text, 1):
        m = FILE.search(line)
        if m:
            if not m.group(1):
                problems.append((n, "cov-exempt-file needs a reason"))
            whole = m.group(1) or "?"
            listed.append((n, "whole file: " + whole))
        m = START.search(line)
        if m:
            if not m.group(1):
                problems.append((n, "cov-exempt-start needs a reason"))
            block = (n, m.group(1) or "?")
            listed.append((n, "block: " + block[1]))
        if block is not None:
            exempt.add(n)
        if END.search(line):
            if block is None:
                problems.append((n, "cov-exempt-end without a start"))
            block = None
        m = LINE.search(line)
        if m and "cov-exempt-start" not in line and "cov-exempt-file" not in line:
            if not m.group(1):
                problems.append((n, "cov-exempt needs a reason"))
            exempt.add(n)
            listed.append((n, m.group(1) or "?"))
    if block is not None:
        problems.append((block[0], "cov-exempt-start never closed"))
    return exempt, whole, listed, problems


ENGINE = tuple("src/%s/" % m for m in
               ("core", "world", "player", "npc", "items", "ui", "sound", "presentation")) + \
    ("src/platform/keymap.c",)


def check_unit(unit):
    """The engine's gaps when only the unit tests ran: [(file, [lines])]."""
    lines, _, _ = gather(unit)
    gaps = []
    for path in sorted(glob.glob("src/**/*.c", root_dir=ROOT, recursive=True)):
        if not path.startswith(ENGINE):
            continue
        exempt, whole, _, _ = exemptions(path)
        if whole is not None:
            continue
        if path not in lines:
            gaps.append((path, None))
            continue
        missing = [n for n, c in sorted(lines[path].items()) if c == 0 and n not in exempt]
        if missing:
            gaps.append((path, missing))
    return gaps


def main():
    args = sys.argv[1:]
    unit = None
    if "--unit" in args:
        i = args.index("--unit")
        unit = args[i + 1]
        del args[i:i + 2]
    build = args[0] if args else "build-cov"
    build = os.path.join(ROOT, build)
    lines, funcs, branches = gather(build)

    expected = sorted(glob.glob("src/**/*.c", root_dir=ROOT, recursive=True))
    failed = False
    for path in expected:
        if path not in lines:
            ex = exemptions(path)
            if ex[1] is None and not holds_only_data(build, path):
                print(f"NOT MEASURED  {path}: never built or never run in the coverage build")
                failed = True

    total = hit = ftotal = fhit = btotal = bhit = 0
    exempt_lines = 0
    all_exemptions = []
    for path in sorted(lines):
        exempt, whole, listed, problems = exemptions(path)
        for n, why in problems:
            print(f"BAD EXEMPTION  {path}:{n}: {why}")
            failed = True
        for n, why in listed:
            all_exemptions.append((path, n, why))
        src = []
        try:
            src = open(os.path.join(ROOT, path), errors="replace").read().splitlines()
        except OSError:
            pass
        missing = []
        for n, c in sorted(lines[path].items()):
            if whole is not None or n in exempt:
                exempt_lines += 1
                continue
            total += 1
            if c > 0:
                hit += 1
            else:
                missing.append(n)
        for name, c in funcs[path].items():
            if whole is None:
                ftotal += 1
                fhit += 1 if c > 0 else 0
        for (n, _), c in branches[path].items():
            if whole is None and n not in exempt:
                btotal += 1
                bhit += 1 if c > 0 else 0
        if missing:
            failed = True
            print(f"{path}: {len(missing)} line(s) never ran")
            for n in missing[:40]:
                text = src[n - 1].strip() if 0 < n <= len(src) else ""
                print(f"    {n:5d}  {text[:100]}")
            if len(missing) > 40:
                print(f"    ... and {len(missing) - 40} more")

    if unit is not None:
        for path, missing in check_unit(os.path.join(ROOT, unit) if not os.path.isabs(unit) else unit):
            failed = True
            if missing is None:
                print(f"{path}: the unit tests never ran it at all")
            else:
                print(f"{path}: {len(missing)} line(s) the unit tests alone never ran: {missing[:20]}")

    if all_exemptions:
        print(f"\nExemptions ({len(all_exemptions)}; each is a deviation from the rule):")
        for path, n, why in all_exemptions:
            print(f"    {path}:{n}  {why}")

    pct = 100.0 * hit / total if total else 100.0
    print(f"\nline coverage      {hit}/{total}  {pct:.2f}%   ({exempt_lines} exempt)")
    print(f"function coverage  {fhit}/{ftotal}")
    print(f"branch coverage    {bhit}/{btotal}  (reported, not gated)")
    if failed or hit != total or fhit != ftotal:
        print("\nFAILED: the rule is 100% line coverage, no exceptions without a written reason.")
        return 1
    print("\nOK: 100% line coverage.")
    return 0


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env bash
#
# uninstall.sh - Removes Bernie Max and the Rescue of Santa Claus (Linux and macOS).
#
#   curl -fsSL https://raw.githubusercontent.com/luizparente/bernie-max/master/scripts/uninstall/uninstall.sh | bash
#   ... | bash -s -- --purge                 (also deletes your saved progress; BERNIE_MAX_PURGE=1 does the same)
#   ... | bash -s -- /some/folder/bernie-max (an executable that is not in the current folder)
#
# install.sh leaves exactly one file, ./bernie-max, in the folder it was run from (and, once you have played, your
# progress beside it: .bernie-max.json). This deletes that executable. YOUR PROGRESS IS KEPT (stages cleared and
# money), so building the game again picks up where you left off; only --purge deletes it. Nothing else was ever put on
# the machine by install.sh, except build tools it may have installed with your package manager: those are left, since
# other programs may use them.

set -euo pipefail

EXE_NAME="bernie-max"
SAVE_NAME=".bernie-max.json"

TARGET="${BERNIE_MAX_OUT:-$PWD/$EXE_NAME}"
PURGE=""
if [ "${BERNIE_MAX_PURGE:-}" = 1 ]; then PURGE=1; fi     # only exactly 1: deleting progress is never a guess
for arg in "$@"; do
    case "$arg" in
        --purge) PURGE=1 ;;
        -*) printf 'unknown option: %s (the only one is --purge)\n' "$arg" >&2; exit 2 ;;
        *) TARGET="$arg" ;;
    esac
done
if [ -d "$TARGET" ]; then TARGET="${TARGET%/}/$EXE_NAME"; fi

say() { printf '%s\n' "$*"; }

main() {
    local dir save removed=0
    dir="$(dirname "$TARGET")"
    save="$dir/$SAVE_NAME"

    # Only a file called bernie-max is ever deleted, and only that one (and, with --purge, the save beside it).
    if [ "$(basename "$TARGET")" = "$EXE_NAME" ] && [ -f "$TARGET" ]; then
        rm -f "$TARGET" "$TARGET.new"
        removed=1
        say "Removed $TARGET"
    else
        say "No $EXE_NAME found at $TARGET (nothing to remove; give its path to remove another)"
    fi

    if [ -f "$save" ]; then
        if [ -n "$PURGE" ]; then
            rm -f "$save"
            say "Deleted your saved progress ($save)"
        elif [ "$removed" -eq 1 ]; then
            say "Kept your saved progress in $save (add --purge to delete it)"
        fi
    fi
}

main

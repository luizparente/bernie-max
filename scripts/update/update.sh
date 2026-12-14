#!/usr/bin/env bash
#
# update.sh - Updates Bernie Max and the Rescue of Santa Claus to the latest version (Linux and macOS).
#
#   curl -fsSL https://raw.githubusercontent.com/luizparente/bernie-max/master/scripts/update/update.sh | bash
#   ... | bash -s -- /some/folder/bernie-max     (an executable that is not in the current folder)
#
# All it does:
#   1. removes the current program (./bernie-max), KEEPING your saved progress and settings (.bernie-max.json);
#   2. installs the latest version of the game: it runs install.sh from the same repository and branch, which builds the
#      one executable in a temporary folder and deletes everything else.
#
# The old program is only set aside, not deleted, until the new one is built: if anything goes wrong (no network, a
# build error, Ctrl-C) it is put back and nothing is lost. With no game in the folder this is simply an install.
#
# Settings, all optional (environment variables, the same as install.sh's):
#   BERNIE_MAX_OUT   the executable to replace and where the new one goes (default ./bernie-max; the argument does the same)
#   BERNIE_MAX_REPO  the GitHub repository to build   (default luizparente/bernie-max)
#   BERNIE_MAX_REF   the branch or tag to build       (default master)
#   BERNIE_MAX_SRC   a folder with the source to build instead of downloading it (for working on the game itself)

set -euo pipefail

REPO="${BERNIE_MAX_REPO:-luizparente/bernie-max}"
REF="${BERNIE_MAX_REF:-master}"
SRC_OVERRIDE="${BERNIE_MAX_SRC:-}"
EXE_NAME="bernie-max"
SAVE_NAME=".bernie-max.json"

TARGET="${BERNIE_MAX_OUT:-$PWD/$EXE_NAME}"
for arg in "$@"; do
    case "$arg" in
        -*) printf 'unknown option: %s (the only argument is the path of the executable)\n' "$arg" >&2; exit 2 ;;
        *) TARGET="$arg" ;;
    esac
done
if [ -d "$TARGET" ]; then TARGET="${TARGET%/}/$EXE_NAME"; fi

have() { command -v "$1" >/dev/null 2>&1; }
say() { printf '%s\n' "$*"; }
die() { printf 'error: %s\n' "$*" >&2; exit 1; }

WORK=""             # a temporary folder: the installer, and the old program while the new one is built
ASIDE=""            # where the old program waits (inside WORK); empty when there was none to set aside
FINISHED=0

# Whatever happens (an error, Ctrl-C), a program set aside comes back unless the new one is in place; the folder goes.
cleanup() {
    if [ "$FINISHED" -ne 1 ] && [ -n "$ASIDE" ] && [ -f "$ASIDE" ]; then
        mv -f "$ASIDE" "$TARGET" && printf 'Your previous version is back in place: %s\n' "$TARGET" >&2
    fi
    if [ -n "$WORK" ] && [ -d "$WORK" ]; then rm -rf "$WORK"; fi
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM HUP

# Puts the latest install.sh in $1, before anything is touched: an update that cannot even start must not remove the game.
fetch_installer() {
    local into="$1"
    if [ -n "$SRC_OVERRIDE" ]; then
        [ -f "$SRC_OVERRIDE/scripts/install/install.sh" ] || die "no scripts/install/install.sh in $SRC_OVERRIDE"
        cp "$SRC_OVERRIDE/scripts/install/install.sh" "$into"
        return
    fi
    local url="https://raw.githubusercontent.com/$REPO/$REF/scripts/install/install.sh"
    if have curl; then
        curl -fsSL "$url" -o "$into" || die "could not download $url"
    elif have wget; then
        wget -q -O "$into" "$url" || die "could not download $url"
    else
        die "neither curl nor wget is installed: one of them is needed to download the latest version"
    fi
    head -c 2 "$into" | grep -q '^#!' || die "what was downloaded from $url is not a script"
}

main() {
    WORK="$(mktemp -d "${TMPDIR:-/tmp}/bernie-max-update.XXXXXX")"
    fetch_installer "$WORK/install.sh"

    local dir save
    dir="$(dirname "$TARGET")"
    save="$dir/$SAVE_NAME"

    # Only a file called bernie-max is ever removed, and the save beside it is never touched.
    if [ "$(basename "$TARGET")" = "$EXE_NAME" ] && [ -f "$TARGET" ]; then
        mv -f "$TARGET" "$WORK/$EXE_NAME.old"
        ASIDE="$WORK/$EXE_NAME.old"
        say "Removed the current program ($TARGET)"
    else
        say "No $EXE_NAME found at $TARGET: installing it"
    fi
    if [ -f "$save" ]; then say "Keeping your saved progress and settings ($save)"; fi

    # The installer reads nothing from here (this script may itself be arriving on a pipe); the password prompt of sudo uses the terminal.
    BERNIE_MAX_OUT="$TARGET" bash "$WORK/install.sh" </dev/null \
        || die "the update did not finish; nothing was changed"
    FINISHED=1
    say "Updated: $TARGET"
}

main

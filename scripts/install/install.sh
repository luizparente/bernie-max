#!/usr/bin/env bash
#
# install.sh - One-click builder for Bernie Max and the Rescue of Santa Claus (Linux and macOS).
#
#   curl -fsSL https://raw.githubusercontent.com/luizparente/bernie-max/master/scripts/install/install.sh | bash
#
# The goal is ONE executable and nothing else. It is put in the folder you run this from (./bernie-max; the game has no
# asset files: every sprite and sound is made by the code when it starts). No symlink, no menu entry, no PATH edit,
# no Homebrew. Move or delete that file whenever you like; your progress is saved beside it (.bernie-max.json).
#
# What it does, with a progress bar:
#   1. checks the build tools (a C compiler, make, pkg-config, SDL2 and curl/wget/tar on Linux; the Xcode command line
#      tools on macOS) and installs only what is missing:
#        Linux: with the distro's package manager (apt, dnf, pacman, zypper, apk), asking for your password once through
#               sudo. Those are build tools and the SDL2 development files; the game's one executable uses the system's SDL2.
#        macOS: the Xcode command line tools through Apple's own installer (a window opens, then this carries on by
#               itself). SDL2 is built from source inside the temporary folder and linked INTO the executable.
#   2. downloads the game's source from GitHub into a temporary folder and builds it there;
#   3. copies the executable here, then DELETES the temporary folder: the downloaded source, the build and the logs.
#
# Settings, all optional (environment variables):
#   BERNIE_MAX_OUT   where to put the executable      (default ./bernie-max; a folder works too)
#   BERNIE_MAX_REPO  the GitHub repository to build   (default luizparente/bernie-max)
#   BERNIE_MAX_REF   the branch or tag to build       (default master)
#   BERNIE_MAX_SRC   a folder with the source to build instead of downloading it (for working on the game itself)
#
# To remove the game: scripts/uninstall/uninstall.sh.

set -euo pipefail

REPO="${BERNIE_MAX_REPO:-luizparente/bernie-max}"
REF="${BERNIE_MAX_REF:-master}"
SRC_OVERRIDE="${BERNIE_MAX_SRC:-}"
SDL_VERSION="2.32.8"            # built from source on macOS only
EXE_NAME="bernie-max"

OUT="${BERNIE_MAX_OUT:-$PWD/$EXE_NAME}"
if [ -d "$OUT" ]; then OUT="${OUT%/}/$EXE_NAME"; fi

have() { command -v "$1" >/dev/null 2>&1; }

# ---------------------------------------------------------------------------------------------------------
# The progress bar: one line that is redrawn (on a terminal), or a line per tenth (in a log or a pipe)
# ---------------------------------------------------------------------------------------------------------

if [ -t 1 ] && [ -z "${NO_COLOR:-}" ]; then
    INTERACTIVE=1
    C_BAR=$'\033[36m'; C_DIM=$'\033[2m'; C_BAD=$'\033[1;31m'; C_OFF=$'\033[0m'
else
    INTERACTIVE=0; C_BAR=""; C_DIM=""; C_BAD=""; C_OFF=""
fi
case "${LC_ALL:-${LC_CTYPE:-${LANG:-}}}" in
    *UTF-8*|*utf8*|*UTF8*) FULL='█'; EMPTY='░' ;;
    *)                     FULL='#'; EMPTY='-' ;;
esac
BAR_WIDTH=34
PCT=0
MSG=""
BAR_DRAWN=0
LAST_TENTH=-1

draw_bar() {
    if [ "$INTERACTIVE" -eq 1 ]; then
        local filled=$((PCT * BAR_WIDTH / 100)) i bar=""
        for ((i = 0; i < BAR_WIDTH; i++)); do
            if [ "$i" -lt "$filled" ]; then bar="$bar$FULL"; else bar="$bar$EMPTY"; fi
        done
        printf '\r\033[K%s%s%s %3d%%  %s' "$C_BAR" "$bar" "$C_OFF" "$PCT" "$MSG"
        BAR_DRAWN=1
    else
        local tenth=$((PCT / 10))
        if [ "$tenth" -ne "$LAST_TENTH" ]; then
            printf '[%3d%%] %s\n' "$PCT" "$MSG"
            LAST_TENTH=$tenth
        fi
    fi
}

progress() {    # progress <percent> <message>
    PCT="$1"; MSG="$2"
    draw_bar
}

bar_break() {   # leave the bar's line alone: something else is about to print (a password prompt, an error)
    if [ "$BAR_DRAWN" -eq 1 ]; then printf '\n'; BAR_DRAWN=0; fi
}

info() { bar_break; printf '%s\n' "$*"; }
die() { bar_break; printf '%serror:%s %s\n' "$C_BAD" "$C_OFF" "$*" >&2; exit 1; }

# ---------------------------------------------------------------------------------------------------------
# Leaving nothing behind: the temporary folder holds the source, the build, the logs (and on macOS, SDL2)
# ---------------------------------------------------------------------------------------------------------

WORK=""
cleanup() {
    if [ -n "$WORK" ] && [ -d "$WORK" ]; then rm -rf "$WORK"; fi
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM HUP

# Runs a command as root: directly if we are root, through sudo otherwise.
as_root() {
    if [ "$(id -u)" -eq 0 ]; then
        "$@"
    elif have sudo; then
        sudo "$@"
    else
        die "this step needs administrator rights ($*) and sudo is not installed: run this as root"
    fi
}

# ---------------------------------------------------------------------------------------------------------
# What is installed already
# ---------------------------------------------------------------------------------------------------------

CC_BIN=""
PKG_CONFIG_BIN=""
MISSING=""      # the dependencies not found, by name: compiler make pkgconfig sdl2 fetch tar

compiler_works() {
    printf '#include <stdio.h>\n#include <math.h>\nint main(void){return (int)sqrt(4.0) - 2;}\n' \
        | "$1" -x c - -o /dev/null -lm >/dev/null 2>&1
}

check_deps() {
    MISSING=""
    CC_BIN=""
    local c
    for c in cc gcc clang; do
        if have "$c" && compiler_works "$c"; then CC_BIN="$c"; break; fi
    done
    [ -n "$CC_BIN" ] || MISSING="$MISSING compiler"
    have make || MISSING="$MISSING make"
    if [ "$PLATFORM" = linux ]; then
        PKG_CONFIG_BIN=""
        for c in pkg-config pkgconf; do
            if have "$c"; then PKG_CONFIG_BIN="$c"; break; fi
        done
        [ -n "$PKG_CONFIG_BIN" ] || MISSING="$MISSING pkgconfig"
        if [ -z "$PKG_CONFIG_BIN" ] || ! "$PKG_CONFIG_BIN" --exists sdl2 >/dev/null 2>&1; then
            MISSING="$MISSING sdl2"
        fi
    fi
    if [ -z "$SRC_OVERRIDE" ] && ! have curl && ! have wget; then MISSING="$MISSING fetch"; fi
    if [ -z "$SRC_OVERRIDE" ] && ! have tar; then MISSING="$MISSING tar"; fi
}

# ---------------------------------------------------------------------------------------------------------
# Linux: the package manager's name for each dependency
# ---------------------------------------------------------------------------------------------------------

detect_package_manager() {
    local pm
    for pm in apt-get dnf pacman zypper apk; do
        if have "$pm"; then echo "$pm"; return 0; fi
    done
    return 1
}

packages_for() {    # packages_for <manager> <dependency>
    case "$1:$2" in
        apt-get:compiler) echo "gcc libc6-dev" ;;   apt-get:make) echo "make" ;;   apt-get:pkgconfig) echo "pkg-config" ;;
        apt-get:sdl2) echo "libsdl2-dev" ;;         apt-get:fetch) echo "curl ca-certificates" ;;   apt-get:tar) echo "tar" ;;
        dnf:compiler) echo "gcc glibc-devel" ;;     dnf:make) echo "make" ;;       dnf:pkgconfig) echo "pkgconf-pkg-config" ;;
        dnf:sdl2) echo "SDL2-devel" ;;              dnf:fetch) echo "curl" ;;      dnf:tar) echo "tar" ;;
        pacman:compiler) echo "gcc" ;;              pacman:make) echo "make" ;;    pacman:pkgconfig) echo "pkgconf" ;;
        pacman:sdl2) echo "sdl2" ;;                 pacman:fetch) echo "curl" ;;   pacman:tar) echo "tar" ;;
        zypper:compiler) echo "gcc glibc-devel" ;;  zypper:make) echo "make" ;;    zypper:pkgconfig) echo "pkg-config" ;;
        zypper:sdl2) echo "SDL2-devel" ;;           zypper:fetch) echo "curl" ;;   zypper:tar) echo "tar" ;;
        apk:compiler) echo "build-base" ;;          apk:make) echo "build-base" ;; apk:pkgconfig) echo "pkgconf" ;;
        apk:sdl2) echo "sdl2-dev" ;;                apk:fetch) echo "curl" ;;      apk:tar) echo "tar" ;;
        *) return 1 ;;
    esac
}

install_linux_deps() {
    local pm dep pkgs="" log="$WORK/packages.log"
    pm="$(detect_package_manager)" || die "no supported package manager found (apt, dnf, pacman, zypper or apk). Install by hand:${MISSING} (C compiler, make, pkg-config, the SDL2 development files), then run this again"
    for dep in $MISSING; do
        pkgs="$pkgs $(packages_for "$pm" "$dep")"
    done
    info "Missing:${MISSING}. Installing${pkgs} with $pm (build tools only; asks for your password once)"
    local ok=1
    case "$pm" in
        apt-get)
            as_root env DEBIAN_FRONTEND=noninteractive apt-get update -y </dev/null >"$log" 2>&1 || ok=0
            # shellcheck disable=SC2086
            [ "$ok" -eq 0 ] || as_root env DEBIAN_FRONTEND=noninteractive apt-get install -y $pkgs </dev/null >>"$log" 2>&1 || ok=0 ;;
        dnf)
            # shellcheck disable=SC2086
            as_root dnf install -y $pkgs </dev/null >"$log" 2>&1 || ok=0 ;;
        pacman)
            # shellcheck disable=SC2086
            { as_root pacman -S --needed --noconfirm $pkgs </dev/null >"$log" 2>&1 \
                || as_root pacman -Sy --needed --noconfirm $pkgs </dev/null >>"$log" 2>&1; } || ok=0 ;;
        zypper)
            # shellcheck disable=SC2086
            as_root zypper --non-interactive install $pkgs </dev/null >"$log" 2>&1 || ok=0 ;;
        apk)
            # shellcheck disable=SC2086
            as_root apk add $pkgs </dev/null >"$log" 2>&1 || ok=0 ;;
    esac
    if [ "$ok" -eq 0 ]; then
        tail -n 30 "$log" >&2
        die "the package manager failed (the end of its log is above)"
    fi
}

# ---------------------------------------------------------------------------------------------------------
# macOS: the Xcode command line tools (compiler, make), then SDL2 built here, statically
# ---------------------------------------------------------------------------------------------------------

install_macos_deps() {
    if ! xcode-select -p >/dev/null 2>&1; then
        info "Installing Apple's command line tools: a window opens, choose Install; this carries on by itself"
        xcode-select --install >/dev/null 2>&1 || true
        local waited=0
        until xcode-select -p >/dev/null 2>&1; do
            sleep 10
            waited=$((waited + 10))
            [ "$waited" -lt 3600 ] || die "the command line tools were not installed after an hour"
        done
    fi
}

# ---------------------------------------------------------------------------------------------------------
# Source, build, place the executable
# ---------------------------------------------------------------------------------------------------------

download() {    # download <url> <file>
    if have curl; then
        curl -fsSL --retry 3 -o "$2" "$1"
    else
        wget -q -O "$2" "$1"
    fi
}

# Runs `make` in <dir> with the given arguments, moving the bar from <from>% to <to>% as its compile commands go by.
# The total is counted first with a dry run; the full output goes to <log>.
make_with_bar() {   # make_with_bar <dir> <from> <to> <label> <log> <make arguments...>
    local dir="$1" from="$2" to="$3" label="$4" log="$5" total n=0 line
    shift 5
    total="$(make -n -C "$dir" "$@" </dev/null 2>/dev/null | grep -c -- ' -c ' || true)"
    [ "${total:-0}" -gt 0 ] || total=1
    : >"$log"
    progress "$from" "$label"
    make -C "$dir" "$@" </dev/null 2>&1 | while IFS= read -r line; do
        printf '%s\n' "$line" >>"$log"
        case "$line" in
            *" -c "*)
                n=$((n + 1))
                [ "$n" -le "$total" ] || n=$total
                progress $((from + (to - from) * n / total)) "$label ($n/$total)" ;;
        esac
    done
    # (the pipe's status is make's, through pipefail)
}

get_source() {      # get_source <folder>
    local dest="$1"
    mkdir -p "$dest"
    if [ -n "$SRC_OVERRIDE" ]; then
        [ -f "$SRC_OVERRIDE/Makefile" ] || die "BERNIE_MAX_SRC=$SRC_OVERRIDE has no Makefile"
        ( cd "$SRC_OVERRIDE" && tar -cf - --exclude=./.git --exclude='./build*' . ) | tar -xf - -C "$dest"
    else
        download "https://github.com/$REPO/archive/$REF.tar.gz" "$WORK/source.tar.gz" \
            || die "could not download https://github.com/$REPO/archive/$REF.tar.gz (is the computer online?)"
        tar -xzf "$WORK/source.tar.gz" -C "$dest" --strip-components=1
        rm -f "$WORK/source.tar.gz"
    fi
    [ -f "$dest/Makefile" ] || die "the downloaded source has no Makefile"
}

SDL_CFLAGS_ARG=""
SDL_LIBS_ARG=""

build_sdl_static() {    # build_sdl_static <from> <to>: SDL2 from source into $WORK/sdl, static, for macOS
    local from="$1" to="$2" tarball="$WORK/sdl.tar.gz" dir="$WORK/sdl-src" prefix="$WORK/sdl" log="$WORK/sdl.log"
    progress "$from" "Downloading SDL2 $SDL_VERSION"
    download "https://github.com/libsdl-org/SDL/releases/download/release-$SDL_VERSION/SDL2-$SDL_VERSION.tar.gz" "$tarball" \
        || die "could not download SDL2 $SDL_VERSION"
    mkdir -p "$dir"
    tar -xzf "$tarball" -C "$dir" --strip-components=1
    rm -f "$tarball"
    progress $((from + (to - from) / 10)) "Configuring SDL2"
    ( cd "$dir" && ./configure --prefix="$prefix" --disable-shared --enable-static </dev/null >"$log" 2>&1 ) \
        || { tail -n 30 "$log" >&2; die "SDL2 could not be configured (the end of its log is above)"; }
    make_with_bar "$dir" $((from + (to - from) / 5)) "$to" "Building SDL2" "$WORK/sdl-build.log" install \
        || { tail -n 30 "$WORK/sdl-build.log" >&2; die "SDL2 could not be built (the end of its log is above)"; }
    [ -x "$prefix/bin/sdl2-config" ] || die "SDL2 was built but sdl2-config is missing"
    SDL_CFLAGS_ARG="$("$prefix/bin/sdl2-config" --cflags)"
    SDL_LIBS_ARG="$("$prefix/bin/sdl2-config" --static-libs)"
    rm -rf "$dir"
}

build_game() {      # build_game <source folder> <from> <to>
    local src="$1" from="$2" to="$3" log="$WORK/build.log"
    local args=("CC=$CC_BIN" "CFLAGS=-O2")
    # `make build/bernie-max` is the plain build: the plain `make` also runs the developers' test and coverage gate.
    if [ "$PLATFORM" = linux ]; then
        args+=("PKG_CONFIG=$PKG_CONFIG_BIN")
    else
        args+=("SDL_CFLAGS=$SDL_CFLAGS_ARG" "SDL_LIBS=$SDL_LIBS_ARG")
    fi
    local jobs
    jobs="$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 2)"
    make_with_bar "$src" "$from" "$to" "Building the game" "$log" -j"$jobs" build/bernie-max "${args[@]}" \
        || { tail -n 40 "$log" >&2; die "the build failed (the end of its log is above)"; }
    [ -x "$src/build/bernie-max" ] || { tail -n 40 "$log" >&2; die "the build finished but produced no executable"; }
    strip "$src/build/bernie-max" >/dev/null 2>&1 || true
}

place_executable() {    # place_executable <built file>
    local dir
    dir="$(dirname "$OUT")"
    [ -d "$dir" ] && [ -w "$dir" ] || die "cannot write to $dir (choose another place with BERNIE_MAX_OUT=/some/folder)"
    # Copied beside, then moved over: replacing a game that is running works, and a failed copy never leaves half a game.
    cp "$1" "$OUT.new"
    chmod 755 "$OUT.new"
    mv -f "$OUT.new" "$OUT"
}

main() {
    case "$(uname -s)" in
        Linux)  PLATFORM=linux ;;
        Darwin) PLATFORM=macos ;;
        *)      die "this builder is for Linux and macOS; on Windows use install.ps1" ;;
    esac
    WORK="$(mktemp -d "${TMPDIR:-/tmp}/bernie-max.XXXXXX")"

    # Linux:  5 checking, 5-25 tools if missing, 25-30 source, 30-97 the game, 97-100 the executable.
    # macOS:  the same, with SDL2 between 30 and 60 and the game 60-97.
    progress 2 "Checking the build tools"
    check_deps
    if [ -n "$MISSING" ]; then
        progress 5 "Installing what is missing:${MISSING}"
        if [ "$PLATFORM" = linux ]; then install_linux_deps; else install_macos_deps; fi
        check_deps
        [ -z "$MISSING" ] || die "still missing after installing:${MISSING}"
    fi
    progress 25 "Getting the game's source"
    get_source "$WORK/src"
    local game_from=30
    if [ "$PLATFORM" = macos ]; then
        build_sdl_static 30 60
        game_from=60
    fi
    build_game "$WORK/src" "$game_from" 97
    progress 98 "Placing the executable"
    place_executable "$WORK/src/build/bernie-max"

    # Everything else goes now, so what is left on the machine is the one file.
    rm -rf "$WORK"
    WORK=""
    progress 100 "Done"
    bar_break
    printf '\nBernie Max is ready: %s\n' "$OUT"
    printf 'It is one executable (about %s); the temporary build folder, source and logs are already deleted.\n' "$(du -h "$OUT" | cut -f1 | tr -d ' ')"
    printf 'Run it with: %s\n' "$OUT"
    printf 'Your progress is saved beside it, in .bernie-max.json.\n'
}

main "$@"

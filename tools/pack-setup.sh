#!/bin/bash
# Build Sortie Setup (catapult/), one file that needs nothing next to it.
#   tools/pack-setup.sh linux [out-dir]     sortie-setup-linux-x64
#   tools/pack-setup.sh windows [out-dir]   SortieSetup.exe, from
#       catapult/setup/src/main.exe (built with the Windows toolchain, BUILD.md)
# The names carry no version: README links to releases/latest/download/<name>.
set -e
here="$(cd "$(dirname "$0")/.." && pwd)"
out="${2:-$here/dist}"
mkdir -p "$out"
out="$(cd "$out" && pwd)"
case "$1" in
linux)
    : "${FREAK_HOME:?set FREAK_HOME to the FREAK toolchain}"
    stage="$(mktemp -d)"
    trap 'rm -rf "$stage"' EXIT
    cc -c -O2 -I"$FREAK_HOME/runtime" "$here/tools/linux/ui_x11.c" -o "$stage/x11.o"
    ar rcs "$stage/libfreakui_x11.a" "$stage/x11.o"
    (cd "$here/catapult/setup" &&
        freak build src/main.fk --c --link=freakui_x11 --link=X11 --lib-dir="$stage" -o "$stage/sortie-setup" > "$stage/build.log" 2>&1) ||
        { cat "$stage/build.log"; exit 1; }
    strip -o "$out/sortie-setup-linux-x64" "$stage/sortie-setup"
    chmod 755 "$out/sortie-setup-linux-x64"
    sha256sum "$out/sortie-setup-linux-x64"
    ;;
windows)
    built="$here/catapult/setup/src/main.exe"
    [ -f "$built" ] || { echo "$built isn't there: build it first (BUILD.md)" >&2; exit 1; }
    x86_64-w64-mingw32-strip -o "$out/SortieSetup.exe" "$built"
    python3 "$here/tools/windows/no_console.py" "$out/SortieSetup.exe" "$out/SortieSetup.exe"
    sha256sum "$out/SortieSetup.exe"
    ;;
*)
    echo "usage: tools/pack-setup.sh linux|windows [out-dir]" >&2
    exit 2
    ;;
esac

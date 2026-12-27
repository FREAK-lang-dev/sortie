#!/bin/bash
# Build Sortie for Linux (X11) and package it as sortie-<version>-linux-x64.tar.gz,
# with Setup in it and next to it (sortie-setup-linux-x64).
# Needs: a FREAK toolchain with ui::move_pixels and Freak-lang PR #429 on PATH
# (FREAK_HOME set, see BUILD.md), a C compiler, and the X11 headers
# (libx11-dev on Debian/Ubuntu, libX11-devel on Fedora).
# Usage: tools/pack-linux.sh [out-dir]
set -e
here="$(cd "$(dirname "$0")/.." && pwd)"
out="${1:-$here/dist}"
name="sortie-$("$here/tools/version.sh")-linux-x64.tar.gz"
: "${FREAK_HOME:?set FREAK_HOME to the FREAK toolchain}"
stage="$(mktemp -d)"
app="$stage/sortie"
mkdir -p "$app" "$out"
cc -shared -fPIC -O2 -I"$FREAK_HOME/runtime" "$here/tools/linux/ui_x11.c" -lX11 -o "$app/libfreakui_x11.so"
(cd "$here/sortie/examples/window" &&
    freak build src/main.fk --c --link=freakui_x11 --link=X11 --lib-dir="$app" -o "$app/sortie" > "$stage/build.log" 2>&1) ||
    { cat "$stage/build.log"; exit 1; }
rm -f "$app/sortie.c"
strip "$app/sortie" "$app/libfreakui_x11.so"
# Setup rides along, so that an update brings the newest one
"$here/tools/pack-setup.sh" linux "$out"
cp "$out/sortie-setup-linux-x64" "$app/sortie-setup"
cp "$here/tools/linux-README.txt" "$app/README.txt"
cp "$here/docs/quick-start.md" "$app/QUICKSTART.md"
tar -C "$stage" -czf "$out/$name" sortie
sha256sum "$out/$name"

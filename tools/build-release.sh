#!/bin/bash
# Build and check the five files of a release (BUILD.md, "What a release
# needs") on Linux x64, with a FREAK toolchain it downloads itself.
#   tools/build-release.sh [out-dir]
# Needs clang, mingw-w64 (gcc-mingw-w64-x86-64), libx11-dev, patch, python3.
# .github/workflows/release.yml runs it.
set -euo pipefail
here="$(cd "$(dirname "$0")/.." && pwd)"
out="${1:-$here/dist}"
# The FREAK release Sortie builds with. A new one needs its checksum (the
# release's SHA256SUMS), and a look at which patches it has already (BUILD.md).
freak=0.16.2
freak_sha=972c393a3984778b11831f41ef4b285304100b65a75b102e71155427c6e3c068

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
mkdir -p "$out"
rm -f "$out"/sortie-* "$out/SortieSetup.exe" "$out/SHA256SUMS"
export NO_COLOR=1 FREAK_MOTION=off

echo "== FREAK $freak"
curl -fsSL --retry 3 -o "$work/freak.tar.gz" \
    "https://github.com/FREAK-lang-dev/Freak-lang/releases/download/v$freak/freak-linux-x64.tar.gz"
echo "$freak_sha  $work/freak.tar.gz" | sha256sum -c - > /dev/null
mkdir "$work/linux" "$work/windows"
tar -xzf "$work/freak.tar.gz" -C "$work/linux" --strip-components=1
cp -a "$work/linux/." "$work/windows/"
sed -i 's/\r$//' "$work/windows/runtime/freak_runtime.c" "$work/windows/runtime/ui/win32_backend.c"
for n in 0001 0002 0005; do
    patch -s -p1 -d "$work/windows/runtime" < "$(echo "$here/patches/$n"-*.patch)"
done
rm -rf "$work/windows/runtime/prebuilt"

on() { # <linux|windows> <command...>: with that toolchain
    local home="$work/$1"; shift
    FREAK_HOME="$home" PATH="$home/bin:$PATH" "$@"
}
windows() { # <package>: makes its src/main.exe
    cd "$here/$1"
    rm -f src/main.exe
    # it looks for a file without .exe and says that it failed
    on windows freak build src/main.fk --c --target=windows-x64 --link=sortie_icon --lib-dir="$work" \
        > "$work/build.log" 2>&1 || true
    [ -f src/main.exe ] || { cat "$work/build.log"; exit 1; }
}

echo "== packages"
for p in sortie catapult sortie/examples/window catapult/setup; do
    (cd "$here/$p" && on linux hangar update)
done

echo "== tests"
for p in catapult sortie; do (cd "$here/$p" && on linux freak test); done

echo "== Linux"
on linux "$here/tools/pack-linux.sh" "$out"
"$here/tools/test-setup.sh" "$out/sortie-setup-linux-x64"

echo "== Windows"
x86_64-w64-mingw32-windres -I "$here/tools/windows" "$here/tools/windows/sortie.rc" -O coff -o "$work/libsortie_icon.a"
(windows catapult/setup)
(windows sortie/examples/window)
"$here/tools/pack-windows.sh" "$out"

cd "$out"
sha256sum sortie-* SortieSetup.exe > SHA256SUMS
cat SHA256SUMS

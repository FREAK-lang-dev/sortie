#!/bin/bash
# Package examples/window/src/main.exe as sortie-<version>-windows-x64.zip,
# and catapult/setup/src/main.exe as SortieSetup.exe (also in the zip).
# Usage: tools/pack-windows.sh [out-dir]
set -e
here="$(cd "$(dirname "$0")/.." && pwd)"
out="${1:-$here/dist}"
name="sortie-$("$here/tools/version.sh")-windows-x64.zip"
stage="$(mktemp -d)"
mkdir -p "$stage/Sortie" "$out"
x86_64-w64-mingw32-strip -o "$stage/Sortie/Sortie-console.exe" "$here/sortie/examples/window/src/main.exe"
cp "$stage/Sortie/Sortie-console.exe" "$stage/Sortie/Sortie.exe"
python3 "$here/tools/windows/no_console.py" "$stage/Sortie/Sortie.exe" "$stage/Sortie/Sortie.exe"
# Setup rides along, so that an update brings the newest one
"$here/tools/pack-setup.sh" windows "$out"
cp "$out/SortieSetup.exe" "$stage/Sortie/"
cp "$here/tools/windows-README.txt" "$stage/Sortie/README.txt"
cp "$here/docs/quick-start.md" "$stage/Sortie/QUICKSTART.md"
(cd "$stage" && python3 -c "
import zipfile
z = zipfile.ZipFile('$name', 'w', zipfile.ZIP_DEFLATED)
for f in ['Sortie.exe', 'Sortie-console.exe', 'README.txt', 'QUICKSTART.md', 'SortieSetup.exe']: z.write('Sortie/' + f)
z.close()")
cp "$stage/$name" "$out/"
sha256sum "$out/$name"

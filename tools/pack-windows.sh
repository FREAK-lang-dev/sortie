#!/bin/bash
# Package examples/window/src/main.exe as sortie-windows-x64-preview.zip.
# Usage: tools/pack-windows.sh [out-dir]
set -e
here="$(cd "$(dirname "$0")/.." && pwd)"
out="${1:-$here/dist}"
stage="$(mktemp -d)"
mkdir -p "$stage/Sortie" "$out"
x86_64-w64-mingw32-strip -o "$stage/Sortie/Sortie-console.exe" "$here/sortie/examples/window/src/main.exe"
cp "$stage/Sortie/Sortie-console.exe" "$stage/Sortie/Sortie.exe"
# flip the PE subsystem to GUI (2) so Sortie.exe opens without a console
python3 - "$stage/Sortie/Sortie.exe" <<'PY'
import struct, sys
p = sys.argv[1]
b = bytearray(open(p, 'rb').read())
pe = struct.unpack_from('<I', b, 0x3c)[0]; opt = pe + 24
assert b[pe:pe+4] == b'PE\0\0' and struct.unpack_from('<H', b, opt)[0] == 0x20b
struct.pack_into('<H', b, opt + 68, 2)
open(p, 'wb').write(b)
PY
cp "$here/tools/windows-README.txt" "$stage/Sortie/README.txt"
cp "$here/docs/quick-start.md" "$stage/Sortie/QUICKSTART.md"
(cd "$stage" && python3 -c "
import zipfile
z = zipfile.ZipFile('sortie-windows-x64-preview.zip', 'w', zipfile.ZIP_DEFLATED)
for f in ['Sortie.exe', 'Sortie-console.exe', 'README.txt', 'QUICKSTART.md']: z.write('Sortie/' + f)
z.close()")
cp "$stage/sortie-windows-x64-preview.zip" "$out/"
sha256sum "$out/sortie-windows-x64-preview.zip"

#!/bin/bash
# Print the Sortie version from sortie/hangar.toml, after checking that the
# welcome screen (sortie_version() in sortie/src/app.fk) says the same.
# The pack scripts name their zip / tarball with it.
set -e
here="$(cd "$(dirname "$0")/.." && pwd)"
toml="$(sed -n 's/^version = "\(.*\)"$/\1/p' "$here/sortie/hangar.toml" | head -1)"
app="$(grep -A1 '^task sortie_version()' "$here/sortie/src/app.fk" | sed -n 's/.*give back "\(.*\)".*/\1/p')"
if [ -z "$toml" ] || [ "$toml" != "$app" ]; then
    echo "version mismatch: sortie/hangar.toml says '$toml', sortie_version() says '$app'" >&2
    exit 1
fi
echo "$toml"

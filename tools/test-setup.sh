#!/bin/bash
# The whole trip of Sortie Setup on Linux against a pretend GitHub: install,
# update, a tampered download, an empty release list, uninstall.
# Usage: tools/test-setup.sh <sortie-setup>   (tools/pack-setup.sh linux)
set -e
here="$(cd "$(dirname "$0")/.." && pwd)"
setup="$(realpath "${1:?usage: tools/test-setup.sh <sortie-setup>}")"
work="$(mktemp -d)"
port="${PORT:-8453}"
servers=()
trap 'kill "${servers[@]}" 2>/dev/null; rm -rf "$work"' EXIT
export HOME="$work/home"
unset XDG_DATA_HOME
mkdir -p "$HOME"
root="$HOME/.local/share/sortie"
bad=0

release() { # <github> <version>: a Sortie that says its version
    mkdir -p "$work/$1/v$2" "$work/pack/sortie"
    printf '#!/bin/sh\necho %s\n' "$2" > "$work/pack/sortie/sortie"
    echo "files of $2" > "$work/pack/sortie/README.txt"
    chmod 755 "$work/pack/sortie/sortie"
    tar -C "$work/pack" -czf "$work/$1/v$2/sortie-$2-linux-x64.tar.gz" sortie
}
serve() { # <github>
    python3 "$here/tools/pretend-github.py" "$work/$1" "$port" > "$work/$1.log" 2>&1 &
    servers+=($!)
    eval "$1=$port"
    port=$((port + 1))
    for _ in $(seq 50); do grep -q SORTIE "$work/$1.log" && return; sleep 0.1; done
    cat "$work/$1.log"; exit 1
}
run() { # <github> <options>: its output in $said, its exit code in $code
    local hub="$1"; shift
    code=0
    said="$(SSL_CERT_FILE="$work/$hub/ca.pem" SORTIE_SETUP_RELEASES="https://localhost:${!hub}/releases" "$setup" "$@" 2>&1)" || code=$?
}
expect() { # <what> <wanted> <got>
    if [[ "$3" == *"$2"* ]]; then echo "ok    $1"; else echo "FAIL  $1: wanted '$2', got '$3'"; bad=1; fi
}

mkdir -p "$work/none"
release first 0.1.0
release second 0.1.0
release second 0.10.0
release second 0.9.0
release broken 0.11.0
echo "$(printf '0%.0s' $(seq 64))  sortie-0.11.0-linux-x64.tar.gz" > "$work/broken/v0.11.0/SHA256SUMS"
serve none; serve first; serve second; serve broken

run none --quiet;    expect "no release yet" "no release on GitHub yet" "$said"; expect "  exit code" 1 "$code"
run first --check;   expect "not installed" "available 0.1.0" "$said"
run first --quiet;   expect "installs" 0 "$code"
expect "  it runs" 0.1.0 "$("$root/app/sortie")"
expect "  the sortie command" 0.1.0 "$("$HOME/.local/bin/sortie")"
expect "  the menu entry" "$root" "$(cat "$HOME/.local/share/applications/sortie.desktop")"
run first --check;   expect "up to date" "current 0.1.0" "$said"
run second --check;  expect "10 is newer than 9" "update 0.10.0" "$said"
echo mine > "$root/app/notes.txt"
run second --quiet;  expect "updates" 0 "$code"
expect "  it runs" 0.10.0 "$("$root/app/sortie")"
expect "  a file of yours stays" mine "$(cat "$root/app/notes.txt")"
run broken --quiet;  expect "a wrong checksum" 1 "$code"
expect "  says so" "checksum" "$said"
expect "  the old one still runs" 0.10.0 "$("$root/app/sortie")"
rm "$root/app/notes.txt"
run second --uninstall --quiet; expect "uninstalls" 0 "$code"
expect "  nothing left" "[]" "[$(find "$HOME" -type f -o -type l)]"
mkdir -p "$work/taken"; echo hello > "$work/taken/diary.txt"
run first --quiet --dir "$work/taken"; expect "a folder in use" 1 "$code"
expect "  is left alone" "diary.txt" "$(ls "$work/taken")"
exit $bad

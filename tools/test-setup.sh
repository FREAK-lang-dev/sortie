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
trap 'kill "${servers[@]}" 2>/dev/null || true; rm -rf "$work"' EXIT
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

ends() { # <what> <exit code>
    if [ "$code" = "$2" ]; then echo "ok    $1"; else echo "FAIL  $1: wanted exit code $2, got $code: $said"; bad=1; fi
}
says() { # <what> <wanted> <program...>: it has to work, too
    local what="$1" want="$2" out; shift 2
    if out="$("$@" 2>&1)"; then expect "$what" "$want" "$out"; else echo "FAIL  $what: exit code $?: $out"; bad=1; fi
}

mkdir -p "$work/none"
release first 0.1.0
release second 0.1.0
release second 0.10.0
release second 0.9.0
release broken 0.11.0
echo "$(printf '0%.0s' $(seq 64))  sortie-0.11.0-linux-x64.tar.gz" > "$work/broken/v0.11.0/SHA256SUMS"
serve none; serve first; serve second; serve broken

run none --quiet;    expect "no release yet" "no release on GitHub yet" "$said"; ends "  exit code" 1
run first --check;   expect "not installed" "available 0.1.0" "$said"
run first --quiet;   ends "installs" 0
says "  it runs" 0.1.0 "$root/app/sortie"
says "  the sortie command" 0.1.0 "$HOME/.local/bin/sortie"
says "  the menu entry" "$root" cat "$HOME/.local/share/applications/sortie.desktop"
run first --check;   expect "up to date" "current 0.1.0" "$said"
run second --check;  expect "10 is newer than 9" "update 0.10.0" "$said"
echo mine > "$root/app/notes.txt"
run second --quiet;  ends "updates" 0
says "  it runs" 0.10.0 "$root/app/sortie"
says "  a file of yours stays" mine cat "$root/app/notes.txt"
run broken --quiet;  ends "a wrong checksum" 1
expect "  says so" "checksum" "$said"
says "  the old one still runs" 0.10.0 "$root/app/sortie"
rm "$root/app/notes.txt"
run second --uninstall --quiet; ends "uninstalls" 0
expect "  nothing left" "[]" "[$(find "$HOME" -type f -o -type l)]"

# another folder, with characters that need care, next to the usual one
odd="$work/it's \$HOME/Sortie"
run first --quiet; ends "installs again" 0
run first --quiet --dir "$odd"; ends "a second copy" 0
says "  the menu entry is the second's" "$(basename "$odd")\" --uninstall" cat "$HOME/.local/share/applications/sortie.desktop"
run first --uninstall --quiet; ends "uninstalls the first" 0
says "  the sortie command stays" 0.1.0 "$HOME/.local/bin/sortie"
run first --uninstall --quiet --dir "$odd"; ends "uninstalls the second" 0
expect "  nothing left" "[]" "[$(find "$HOME" "$odd" -type f 2>/dev/null)]"

# a menu entry you made stays, and a Setup that got lost comes back
menu="$HOME/.local/share/applications/sortie.desktop"
mkdir -p "$(dirname "$menu")"; echo mine > "$menu"
run first --quiet; ends "installs next to your menu entry" 0
says "  which stays" mine cat "$menu"
mv "$root/sortie-setup" "$root/setup.old"
run first --check; says "  a Setup put aside comes back" setup ls "$root"
expect "  in its place" "yes" "$([ -x "$root/sortie-setup" ] && echo yes)"
run first --uninstall --quiet; ends "  uninstalls" 0
says "  your menu entry is still there" mine cat "$menu"
rm "$menu"

# releases in a folder: stable first, and no odd names
mkdir "$work/disk"
cp "$work/first/v0.1.0/sortie-0.1.0-linux-x64.tar.gz" "$work/disk/"
touch "$work/disk/sortie-0.2.0-rc.1-linux-x64.tar.gz" "$work/disk/sortie-9"$'\n'"D-linux-x64.tar.gz"
run none --check --from "$work/disk"; expect "from a folder" "available 0.1.0" "$said"
run none --check --preview --from "$work/disk"; expect "  with previews" "available 0.2.0-rc.1" "$said"

mkdir -p "$work/taken"; echo hello > "$work/taken/diary.txt"
run first --quiet --dir "$work/taken"; ends "a folder in use" 1
says "  is left alone" "diary.txt" ls "$work/taken"
exit $bad

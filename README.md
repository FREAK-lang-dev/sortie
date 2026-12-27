<img src="docs/sortie-logo.png" alt="Sortie's logo: a green S on black shards" width="108">

# Sortie

The FREAK IDE, written in FREAK. Native window, FREAK-aware editor, and
(later) an agentic side: "wingman" agents that plan, edit, build and test
under your eye.

Plan: https://claude.ai/artifact/BpVEdawPsNrYamioZzkNgY

## Status: S0 "Hangar day"

- Window painted by **sumi** (antialiased, JetBrains Mono + Inter baked in),
  shown through cockpit's window with damage repaint: a scroll moves the
  pixels already on screen and paints only the new strip.
- Explorer (folder tree), tabs with unsaved dots, status bar.
- **shiranui** editor core: multi-line buffer, cursor and selection, word
  jumps, undo/redo groups, indent/outdent, duplicate line, CRLF kept on save.
- **iro** FREAK highlighter: keywords, types, strings with `{interpolation}`,
  numbers, comments, annotations, module paths.

Next milestones: S1 language server client (freak-lsp), S2 build/run/test,
S3 first wingman, S4 squadron + ghost text, S5 advanced IDE, S6 ship.

## Layout

| Folder | What |
|---|---|
| `sortie/` | the IDE package: `src/shiranui.fk` (editor core), `src/iro.fk` (highlighting), `src/tree.fk` (explorer), `src/deck.fk` (file operations, system dialogs, trash), `src/hq.fk` (jobs, problems), `src/scout.fk` (file index), `src/radar.fk` (definitions), `src/koma.fk` and `src/press.fk` (kamishibai templates), `src/zoom.fk` (window zoom), `src/tanker.fk` (updates), `src/app.fk` (the app) |
| `sortie/examples/window/` | the executable (`src/main.fk`), headless scripts `tour.txt` / `big.txt` |
| `cockpit-sumi/` | cockpit window + sumi ink, with raw key/mouse events for the editor |
| `sumi/` | the painter with its baked fonts: Hangar's sumi 0.1.0 plus bigger code font sizes for zoom |
| `catapult/` | Sortie Setup: installs, updates and uninstalls Sortie from the GitHub releases |
| `patches/` | runtime patches the toolchain needs (see BUILD.md) |

## Try it

The easy way is Sortie Setup, one file from the
[releases](https://github.com/FREAK-lang-dev/sortie/releases) (from the
first release that has it): `SortieSetup.exe` on Windows,
`sortie-setup-linux-x64` on Linux (`chmod +x` it first). It installs Sortie,
and Sortie then tells you about updates. How it works:
[catapult/README.md](catapult/README.md).

Or without Setup: Sortie 0.1.0 Developer Preview, `sortie-0.1.0-windows-x64.zip` and
`sortie-0.1.0-linux-x64.tar.gz` (or build them, BUILD.md). Run `Sortie.exe`
or `./sortie/sortie` for the start page (Open Folder, recent folders), or
pass a folder: `Sortie.exe C:\path\to\project`. FREAK 0.16
must be installed; [docs/quick-start.md](docs/quick-start.md) is the
five-minute tour for C# developers, and [CHANGELOG.md](CHANGELOG.md) lists
what's in the release.

Tests: `cd sortie && freak test`, `cd catapult && freak test`, and
`tools/test-setup.sh` for Setup against a pretend GitHub.

## Logo

The logo is by **Akumarin**. `tools/bake_logo.py` makes the start page's and
this page's copies from the original.

## Fonts

Sortie paints with **sumi** (in `sumi/`), which bakes
glyph atlases from Inter and JetBrains Mono, both under the SIL Open Font
License 1.1 (https://openfontlicense.org).

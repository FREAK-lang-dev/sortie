# catapult: Sortie Setup

One small program, written in FREAK, that installs Sortie, updates it and
uninstalls it. Everything comes from the GitHub releases of
[FREAK-lang-dev/sortie](https://github.com/FREAK-lang-dev/sortie/releases).

```
SortieSetup.exe              the window: install, update, or uninstall
SortieSetup.exe --quiet      install or update without a window
SortieSetup.exe --uninstall --quiet
SortieSetup.exe --check      is there a newer Sortie?
SortieSetup.exe --help       every option
```

(`./sortie-setup-linux-x64` on Linux.) No administrator is needed: Sortie
goes into `%LOCALAPPDATA%\Programs\Sortie`, or `~/.local/share/sortie` on Linux
(`$XDG_DATA_HOME/sortie` when that is set).

## What it does

1. Asks GitHub's API for the releases and picks the newest one that has files
   for this computer. Pre-releases count with `--preview`, or while there is
   no stable release.
2. Downloads the archive over TLS with the certificate checked. The sockets
   and TLS are FREAK's std; `HTTPS_PROXY` works.
3. Compares its SHA-256 with the release's `SHA256SUMS` (and with the digest
   GitHub's API reports). A download that doesn't match is never unpacked.
4. Unpacks it (zip or tar.gz, `src/unpack.fk`) into `app.new`, next to the
   installed `app`.
5. Swaps the two folders with two renames, undone if the second one fails. On
   Windows it waits for Sortie to be closed first.
6. Adds the Start menu entry, the desktop shortcut if asked for, and the
   entry in Settings > Apps; on Linux the menu entry and a `sortie` command
   in `~/.local/bin`.

Uninstalling deletes the files `app/installed.txt` lists and nothing else.
Projects and Sortie's settings stay.

The checksums protect against broken downloads and swapped files, not against
someone who can publish releases in the repository: releases aren't signed.
The Windows program isn't code-signed either, so SmartScreen asks before the
first start.

## Layout

| File | What |
|---|---|
| `src/wire.fk` | HTTPS GET with redirects and progress |
| `src/manifest.fk` | the release list, picking a version, SHA256SUMS |
| `src/unpack.fk` | DEFLATE, zip, tar.gz |
| `src/bay.fk` | the install folder: place, swap, uninstall; Linux menu entry |
| `src/lnk.fk` | Windows shortcuts, byte by byte |
| `src/crew.fk` | the command line, and the second copy that does the work |
| `src/deckhand.fk` | the steps from release to installed |
| `src/bridge.fk` | the window |
| `setup/` | the program, with the Windows calls |

Build: `tools/pack-setup.sh` (see BUILD.md). Tests: `cd catapult && freak test`,
and `tools/test-setup.sh dist/sortie-setup-linux-x64` for the whole trip against a pretend GitHub.

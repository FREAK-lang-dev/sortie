# Building Sortie

Sortie builds with the FREAK 0.16.2 release. Linux needs nothing else;
Windows needs three runtime patches that haven't landed upstream yet. cockpit
and kagami come from Hangar; sumi and cockpit-sumi are in this repo.

## Toolchain patches (`patches/`)

| Patch | Applies to | Why |
|---|---|---|
| `0000-ui-move-pixels.patch` | Freak-lang repo root (`git am`) | `ui::move_pixels`, used to scroll by moving pixels |
| `0001-mingw-argv.patch` | `runtime/freak_runtime.c` (`patch -p1`) | command-line args when cross-compiling with mingw |
| `0002-win32-...patch` | `runtime/ui/win32_backend.c` (`patch -p1`) | Direct3D 11 present, Home/End/PgUp/PgDn key codes 62-65, the / key as 66, + and - as 67 and 68, mouse capture while dragging, signed mouse coords |
| `0003-win32-child-processes-without-console-window.patch` | `runtime/freak_v35_process.inc` (`patch -p1`) | Sortie.exe has no console, so each `freak check` / `freak run` it starts would flash a console window; children get `CREATE_NO_WINDOW` when the parent has no console |
| `0004-child-process-stdin-pipes.patch` | Freak-lang repo root (`git am`, after 0000) | `process::command_stdin_pipe` / `command_write` / `command_stdin_pending` / `command_close_stdin`, so the output panel can type into a running program (Freak-lang PR #438, due in 0.16.1) |
| `0005-win32-window-icon.patch` | `runtime/ui/win32_backend.c` (`patch -p1`, after 0002) | the window and taskbar show the exe's icon (resource 1) |

FREAK 0.16.2 has 0000, 0003 and 0004 already: apply only 0001, 0002 and
0005, in the runtime folder of the Windows toolchain. The release zip's
runtime files have CRLF line ends; convert `freak_runtime.c` and
`ui/win32_backend.c` to LF first, or the patches don't apply. Remove the
toolchain's `runtime/prebuilt/` too if it has one, so the patched sources
are the ones compiled.

## Linux (X11)

FREAK 0.16's runtime has no Linux window, so Sortie brings one:
`tools/linux/ui_x11.c` implements the `freak_ui_*` calls on Xlib (a pixel
buffer sent with `XPutImage`, keys, mouse, resize, and the CLIPBOARD
selection). Build it as a shared library and link it in:

```
cc -shared -fPIC -O2 -I$FREAK_HOME/runtime tools/linux/ui_x11.c -lX11 -o <dir>/libfreakui_x11.so
cd sortie/examples/window
freak build src/main.fk --c --link=freakui_x11 --link=X11 --lib-dir=<dir>
```

`tools/pack-linux.sh` does both and makes `sortie-<version>-linux-x64.tar.gz`
(the binary finds the `.so` next to itself). Needs the X11 headers
(`libx11-dev` / `libX11-devel`). Test without a desktop under `Xvfb`.

## Linux, headless (screenshots and timings)

```
cd sortie/examples/window
hangar update
freak build src/main.fk --c --link=freakui_headless --lib-dir=<dir with libfreakui_headless.so>
FREAK_HEADLESS_SCRIPT=big.txt FREAK_HEADLESS_FRAMES=12 FREAK_HEADLESS_SHOT=shots/b_%d.ppm \
SORTIE_TIMINGS=1 ./src/main some/file.fk
```

Script lines: `frame kind key char button pressed x y dy` (kinds 1 quit, 2 key,
3 char, 4 mouse, 5 wheel, 6 resize, 7 focus). `SUMI_PLAN_DEBUG=1` prints each
damage plan (moved rect, repainted rows). `SUMI_FULL_REPAINT=1` turns damage
repaint off.

## Discord

`CL_APP` in `sortie/src/callsign.fk` is Sortie's application ID on
discord.com/developers (public, not a secret). `SORTIE_DISCORD_APP=<id>` uses
another one, for trying a change without touching Sortie's.

## Windows (cross-compiled from Linux)

```
cd sortie/examples/window
x86_64-w64-mingw32-windres -I ../../../tools/windows ../../../tools/windows/sortie.rc -O coff -o <dir>/libsortie_icon.a
FREAK_HOME=<windows toolchain> freak build src/main.fk --c --target=windows-x64 --link=sortie_icon --lib-dir=<dir>
```

The icon file is a plain object under a library's name, so the linker keeps
its resource without anything calling into it.

The CLI reports "Clang did not produce ... src/main" because it looks for a
file without `.exe`; `src/main.exe` is fine. `tools/pack-windows.sh` strips it,
makes a GUI-subsystem copy (`Sortie.exe`) next to the console one, and zips.

## Sortie Setup (`catapult/`)

Linux: `tools/pack-setup.sh linux` makes `dist/sortie-setup-linux-x64`, with
the X11 backend built in. `tools/pack-linux.sh` runs it too, and puts Setup
into the tarball.

Windows: like Sortie, from `catapult/setup`, before `tools/pack-windows.sh`,
which makes `dist/SortieSetup.exe` and puts it into the zip:

```
cd catapult/setup
FREAK_HOME=<windows toolchain> freak build src/main.fk --c --target=windows-x64 --link=sortie_icon --lib-dir=<dir>
```

Test: `tools/test-setup.sh dist/sortie-setup-linux-x64`. To look at the
window with made-up releases, run `tools/pretend-github.py <folder>` and
start Setup with the two variables it prints.

## What a release needs

GitHub makes it: raise the version, write `docs/releases/v<version>.md` (the
first line is the title), merge, then run Actions > Release > Run workflow
with "publish" ticked. Without the tick it only builds and checks. The same
build on your own Linux machine is `tools/build-release.sh`.

Setup finds its files by name, so a release tagged `v<version>` has to have
all five:

| File | From |
|---|---|
| `sortie-<version>-windows-x64.zip` | `tools/pack-windows.sh` |
| `SortieSetup.exe` | `tools/pack-windows.sh` |
| `sortie-<version>-linux-x64.tar.gz` | `tools/pack-linux.sh` |
| `sortie-setup-linux-x64` | `tools/pack-linux.sh` |
| `SHA256SUMS` | `cd dist && sha256sum sortie-* SortieSetup.exe > SHA256SUMS` |

Without `SHA256SUMS`, or with a wrong line in it, Setup refuses the release.
A tag with a `-` (`v0.2.0-rc1`) or a release marked as pre-release only goes
to people who asked for previews (`--preview`), unless there is no stable
release at all.

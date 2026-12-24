# Building Sortie

Sortie needs a FREAK 0.16 toolchain from Freak-lang `main` (with PR #429, which
lets the window app's own `src/main.fk` declare the clipboard `extern`
blocks) plus a few runtime patches that haven't landed upstream yet. cockpit
0.4 and sumi 0.1 come from Hangar; cockpit-sumi stays in this repo until a
FREAK release has `ui::move_pixels`.

## Toolchain patches (`patches/`)

| Patch | Applies to | Why |
|---|---|---|
| `0000-ui-move-pixels.patch` | Freak-lang repo root (`git am`) | `ui::move_pixels`, used to scroll by moving pixels |
| `0001-mingw-argv.patch` | `runtime/freak_runtime.c` (`patch -p1`) | command-line args when cross-compiling with mingw |
| `0002-win32-...patch` | `runtime/ui/win32_backend.c` (`patch -p1`) | Direct3D 11 present, Home/End/PgUp/PgDn key codes 62-65 and the / key as 66, mouse capture while dragging, signed mouse coords |
| `0003-win32-child-processes-without-console-window.patch` | `runtime/freak_v35_process.inc` (`patch -p1`) | Sortie.exe has no console, so each `freak check` / `freak run` it starts would flash a console window; children get `CREATE_NO_WINDOW` when the parent has no console |
| `0004-child-process-stdin-pipes.patch` | Freak-lang repo root (`git am`, after 0000) | `process::command_stdin_pipe` / `command_write` / `command_stdin_pending` / `command_close_stdin`, so the output panel can type into a running program (Freak-lang PR #438, due in 0.16.1) |
| `0005-win32-window-icon.patch` | `runtime/ui/win32_backend.c` (`patch -p1`, after 0002) | the window and taskbar show the exe's icon (resource 1) |

0000 and 0004 change the compiler, so build a toolchain from the patched
Freak-lang; 0001-0003 and 0005 patch the runtime folder of that toolchain. Once a
FREAK release has 0004 (0.16.1), only 0000-0003 and 0005 are needed.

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

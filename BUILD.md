# Building Sortie

Sortie needs a FREAK 0.16 toolchain from Freak-lang `main` (with PR #429, which
lets the window app's own `src/main.fk` declare the Win32 clipboard `extern`
blocks) plus a few runtime patches that haven't landed upstream yet, and a clone of Freak-lang next to
this repo (the packages use `../../Freak-lang/packages/cockpit`, cockpit 0.4).

```
GitHub/
  Freak-lang/   <- main
  sortie/       <- this repo
```

## Toolchain patches (`patches/`)

| Patch | Applies to | Why |
|---|---|---|
| `0000-ui-move-pixels.patch` | Freak-lang repo root (`git am`) | `ui::move_pixels`, used to scroll by moving pixels |
| `0001-mingw-argv.patch` | `runtime/freak_runtime.c` (`patch -p1`) | command-line args when cross-compiling with mingw |
| `0002-win32-...patch` | `runtime/ui/win32_backend.c` (`patch -p1`) | Direct3D 11 present, Home/End/PgUp/PgDn key codes 62-65, mouse capture while dragging, signed mouse coords |

0000 changes the compiler, so build a toolchain from the patched Freak-lang;
0001/0002 patch the runtime folder of that toolchain.

## Linux, headless (screenshots and timings)

```
cd sortie/examples/window
freak hangar update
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
FREAK_HOME=<windows toolchain> freak build src/main.fk --c --target=windows-x64
```

The CLI reports "Clang did not produce ... src/main" because it looks for a
file without `.exe`; `src/main.exe` is fine. `tools/pack-windows.sh` strips it,
makes a GUI-subsystem copy (`Sortie.exe`) next to the console one, and zips.

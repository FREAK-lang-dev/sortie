Sortie 0.1.0 Developer Preview (Windows x64)
============================================

The FREAK IDE: file explorer, tabs, editor with FREAK colours, errors as you
save, and F5 to run. Agents (wingmen) come later.

Needs
  FREAK 0.16 installed so freak.exe is on PATH (or set FREAK_HOME, or point
  SORTIE_FREAK at freak.exe).

Run it
  Sortie.exe                     opens the current folder
  Sortie.exe C:\path\to\project  opens that folder
  Sortie.exe C:\path\file.fk     opens the file and its folder
  Drag a folder or .fk file onto Sortie.exe works too.
  Sortie-console.exe is the same program with a console window, so you can
  see errors. Set SORTIE_TIMINGS=1 first to print per-frame timings, or
  SORTIE_EVENTS=1 to print every key and mouse event.

Run and errors
  F5                   run the project (the folder with hangar.toml above the
                       open file), or the open .fk file on its own
  Shift+F5             stop it
  F7 / Ctrl+Shift+B    build        Ctrl+Shift+T  freak test
  Ctrl+J               show / hide the output panel
  Ctrl+Shift+M         problems: saving or opening a .fk file runs freak check;
                       errors get a red squiggle, and the status bar shows the
                       message for the line the cursor is on
  Program input        type in the line under the output and press Enter;
                       it goes to the running program's stdin
  Ctrl+Shift+J         terminal tab: a shell on a pipe (no full-screen
                       programs); Ctrl+L clears. Ctrl+C stops the whole
                       shell; the next command starts a fresh one in the
                       project folder, so a cd is forgotten

Finding your way
  Ctrl+O               open a folder (type or paste a path; recent ones listed)
  Ctrl+P               go to a file in the project
  Ctrl+F               find in the file; Enter / F3 next, Shift for previous
  Ctrl+G               go to a line
  F12 / Ctrl+click     go to where a name is defined
  Rest the mouse on a name to see its signature and docs. Completion pops
  up as you type: Up/Down, then Enter or Tab; Esc closes it.

Editing
  Ctrl+S save          Ctrl+W close tab (twice if unsaved)
  Ctrl+Z / Ctrl+Y      undo / redo
  Ctrl+A select all    Ctrl+C / Ctrl+X / Ctrl+V  copy / cut / paste
                       (the Windows clipboard)
  Ctrl+D duplicate line
  Tab / Shift+Tab      indent / outdent
  Ctrl+Left/Right      word jumps; Shift adds to the selection
  Home / End / PgUp / PgDn, Ctrl+Home / Ctrl+End
  Ctrl+B               show / hide the explorer
  Ctrl+Tab             next tab
  Double click         select a word
  Mouse wheel          scroll (Shift+wheel scrolls sideways)

Built by cross-compiling from Linux. If it crashes or looks wrong, a
screenshot plus what you clicked helps.

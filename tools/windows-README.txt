Sortie S0 preview (Windows x64)
================================

The FREAK IDE, milestone S0: window, file explorer, tabs, editor with FREAK
colours, smooth scrolling, save. No language server, build or agents yet.

Run it
  Sortie.exe                     opens the current folder
  Sortie.exe C:\path\to\project  opens that folder
  Sortie.exe C:\path\file.fk     opens the file and its folder
  Drag a folder or .fk file onto Sortie.exe works too.
  Sortie-console.exe is the same program with a console window, so you can
  see errors. Set SORTIE_TIMINGS=1 first to print per-frame timings, or
  SORTIE_EVENTS=1 to print every key and mouse event.

Keys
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

Not tested on real Windows yet (built by cross-compiling). If it crashes or
looks wrong, a screenshot plus what you clicked helps.

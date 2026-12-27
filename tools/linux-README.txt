Sortie 0.1.1 Developer Preview (Linux x64, X11)
===============================================

The FREAK IDE: file explorer, tabs, editor with FREAK colours, errors as you
save, and F5 to run. Agents (wingmen) come later.

Needs
  An X11 desktop, or Wayland with XWayland (most Wayland desktops have it),
  glibc 2.34 or newer (Ubuntu 22.04, Debian 12, Fedora 35 and later), and
  FREAK 0.16 installed. Sortie finds it on PATH, in the installer's folder
  or on your shell's PATH (else set FREAK_HOME, or point SORTIE_FREAK at the
  freak executable).

Run it
  ./sortie                      start page: open a folder, a file, or a recent one
  ./sortie .                    opens the current folder
  ./sortie ~/code/my-project    opens that folder
  ./sortie ~/code/app/main.fk   opens the file and its folder
  Keep libfreakui_x11.so next to the sortie executable.
  SORTIE_EVENTS=1 prints every key and mouse event, SORTIE_TIMINGS=1 frame times.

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
  Ctrl+K Ctrl+O        open a folder (system folder picker)
  Ctrl+O               open a file          Ctrl+R  open a recent folder
                       (a folder reopens the files it had open last time)
  Ctrl+P               go to a file in the project
  Ctrl+F               find in the file; Enter / F3 next, Shift for previous
  Ctrl+Shift+F         search in files (Ctrl+Shift+H with replace); Alt+C
                       match case, Alt+R regex; .gitignore'd files are skipped
  Ctrl+G               go to a line
  Ctrl+Shift+O         go to a task, shape or pilot in the file (Ctrl+T: the folder)
  F12 / Ctrl+click     go to where a name is defined
  F8 / Shift+F8        next / previous problem
  Click a file:line    in the output or terminal panel to open it there
  Rest the mouse on a name to see its signature and docs. Completion pops
  up as you type: Up/Down, then Enter or Tab; Esc closes it.

Files (the File menu and a right click in the explorer)
  Ctrl+N               new untitled file    Ctrl+Alt+N  new file in the explorer
  Ctrl+Shift+S         save as              Ctrl+K S    save all
  File > Settings and Keys  settings.txt: auto save, your own key bindings
                       Pickers use zenity or kdialog when installed, otherwise
                       you type the path.
  Click a file in the explorer and it opens; the explorer keeps focus:
  F2                   rename (tabs follow)
  Del                  delete to the trash (tabs close)
  Ctrl+C / Ctrl+X / Ctrl+V  copy / cut / paste files and folders
  Shift+Alt+C          copy the path       Shift+Alt+R  open containing folder
  Up / Down / Enter, Left / Right fold folders. Typing goes back to the editor.
  Menus open with a click or Alt+F/E/V/G/R/T/H; arrows and Enter pick.

Editing
  Ctrl+S save          Ctrl+W close tab (twice if unsaved)
  Ctrl+Z / Ctrl+Y      undo / redo
  Ctrl+A select all    Ctrl+C / Ctrl+X / Ctrl+V  copy / cut / paste
                       (the system clipboard)
  Ctrl+D duplicate line
  Alt+Up / Alt+Down    move lines; Shift+Alt+Up / Down copies them
  Ctrl+Shift+K         delete lines
  Ctrl+Enter           new line below (Ctrl+Shift+Enter above)
  Ctrl+/               toggle comments (Ctrl+K Ctrl+C / Ctrl+K Ctrl+U also work)
  Ctrl+H               replace in the file; Ctrl+Enter replaces every match
  Tab / Shift+Tab      indent / outdent
  Ctrl+Left/Right      word jumps; Shift adds to the selection
  Home / End / PgUp / PgDn, Ctrl+Home / Ctrl+End
  Ctrl+B               show / hide the explorer
  Ctrl+Tab             next tab
  Double click         select a word
  Mouse wheel          scroll (Shift+wheel scrolls sideways)

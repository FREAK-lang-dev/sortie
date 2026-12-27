# Changelog

## 0.1.1 Developer Preview

- Discord rich presence: while Sortie is open, your Discord profile shows
  the open file, the line and column, the project, and for how long. In
  settings.txt, `discord = private` keeps those to yourself and only says
  "Writing FREAK", and `discord = off` turns it off. Needs the Discord
  desktop app on the same computer.
- Sortie finds FREAK when it is started from the desktop or Start menu. It
  used to look only on its own PATH, but on Linux the installer adds FREAK to
  the PATH in `.bashrc` / `.zshrc`, which only terminals read. Now it also
  looks in the usual install folders, and on Linux asks your shell for its
  PATH. The built-in terminal and tasks can run `freak` and `hangar` too.
- Setup no longer says FREAK isn't installed in that case.

## 0.1.0 Developer Preview

The first release of Sortie, the FREAK IDE written in FREAK. Native on
Windows x64 (Direct3D 11) and Linux x64 (X11, or Wayland through XWayland).
Needs FREAK 0.16 installed.

Setup and updates
- Sortie Setup: one program (`SortieSetup.exe`, `sortie-setup-linux-x64`)
  that installs Sortie from its GitHub releases, updates it and uninstalls
  it. No administrator needed. It checks each download's SHA-256 before
  touching anything, and a download that fails leaves the installed Sortie
  as it was.
- An installed Sortie looks for a newer release once a day. A green "Update
  to ..." appears in the status bar; click it and Setup updates Sortie and
  opens your folder again. Help > Check for Updates looks right away, and
  `check_updates = off` in settings.txt stops the daily look.

Speed
- Typing no longer waits on the disk. The explorer asked the disk for the
  real path of every visible file on every frame, which took seconds per
  key on a network folder; now it compares names. Watching open files for
  outside changes and copying a project for live checks moved to a helper
  process (Sortie starts itself a second time, without a window).
- A folder that takes over a quarter of a second to list isn't listed
  again each time the window gets focus; Refresh Explorer (right-click the
  explorer's background) still does it.

Look
- Sortie has a logo, made by Akumarin: the icon of the Windows exe, its
  window and its taskbar button, and on the start page.
- Zoom: Ctrl+wheel, Ctrl and + or -, or View > Zoom In / Zoom Out make the
  whole window bigger or smaller, 88 to 200 %, output panel included.
  View > Actual Size goes back. The size is kept (`zoom` in settings.txt).

Templates (kamishibai's `.koma` files)
- `.koma` files have colours: directives, tags, cues, `{holes}` and the
  FREAK in them.
- Mistakes show while you type: a name nothing declares in a `{hole}`
  ("Did you mean count?"), an unknown cue, hold, koma or gift, a tag or
  block that is never closed.
- Saving a template presses it (`KS_PRESS=1 freak run`), and a build, run
  or test presses templates that changed first. What the press refuses
  shows in Problems at its line, and then the old program isn't started.
  `press_on_save = off` waits for the next run. This is for projects whose
  main() calls `press_dir` when `KS_PRESS` is set.

Hangar
- Sign in and publish from the Hangar view. Sign in opens the browser and
  shows the code. Publish... does a dry run, then asks before it uploads;
  when the changelog has no entry for the version, it opens.

Files, links and the terminal
- Reveal in File Explorer works on Windows again.
- Ctrl+click opens web links in the output and the terminal.
- Tab in the terminal finishes file and folder names and the commands of
  freak, hangar and git; `cd` offers folders only.

Autocomplete
- A finished word stays as typed: Enter after `task` no longer turns it into
  `tls_handshake`. Names that only contain the typed letters somewhere show
  up only when no name starts with them, and need an arrow key before Enter
  or Tab takes them.
- Completing a task types its `()` too, with the caret inside when it takes
  arguments.
- No suggestions in string text or comments; `{interpolation}` still gets
  them.

Typing
- `(`, `[`, `{` and `"` bring their closer along. Typing the closer steps
  over it, Backspace in an empty pair removes both, Enter between a pair
  opens an indented line, and typing one with text selected wraps it.
  `auto_close = off` in settings.txt turns it off.

Run and tasks
- Run configurations in a `sortie.toml` next to `hangar.toml`: each
  `[run.NAME]` table sets the file to run, program `args`, `env`, the
  working folder (`cwd`) and extra `freak run` flags. Run > Select Run
  Configuration... picks the one F5 runs (the folder remembers it), Run >
  Edit Run Configurations opens the file with an example.
- Tasks: `[task.NAME]` tables run a shell command (`command`, `cwd`, `env`)
  from Run > Run Task... into the output panel. Lines sortie.toml can't use
  show in Problems with their line number.

Testing
- Testing view (the flask icon, or Run > Show Testing): every test of
  hangar.toml with its last result, live while `freak test` runs, and a red
  count of failures on the icon. Run All, Stop, or run one test from its
  row.
- A run arrow in the gutter on a test file's `main()` runs that test and
  turns green or red with the result.

Hangar
- Hangar view (the crate icon): the project's dependencies with their
  versions; Add Package, Search, Install, Update (all or one), Outdated,
  Tree and Remove (asks first). The list follows hangar.toml. They run
  the `hangar` installed next to freak.

Terminals
- Up to four terminals, each in its own tab with its own shell: + opens
  another, the X kills one, Alt+Left / Alt+Right switches. Terminal > New
  Terminal, Next / Previous Terminal and Kill Terminal.
- Split Terminal (Ctrl+Shift+5, or the Terminal menu) shows a new shell
  beside the current one; click a half to type there. Unsplit Terminal
  puts them back in tabs.

Viewers
- Markdown preview beside the editor (Ctrl+K V, Ctrl+Shift+V, or View >
  Markdown Preview to the Side): headings, emphasis, code, links, lists,
  quotes, tables and rules, updated as you type and following the
  editor's scroll.
- Images open in a read-only viewer tab: PNG, JPEG, BMP, QOI and PNM.
  It fits the view; click for 100%, Ctrl+wheel zooms, the wheel and arrow
  keys pan, 0 fits and 1 shows actual size.

Fixes
- FREAK completions no longer pop up in Markdown, TOML or other non-.fk
  files.
- The second key of a Ctrl+K chord (Ctrl+K S, Ctrl+K V) no longer types
  its letter.

Git
- Changed files are coloured in the explorer and on their tabs (modified,
  added, deleted, conflicted, ignored); folders with changes get a dot.
- Gutter bars mark changed, added and deleted lines against the staged
  text. Click one to peek: stage or revert just that change, or step to
  the next one (Alt+F5 / Shift+Alt+F5).
- Source control view (Ctrl+Shift+G, or the branch icon): commit message
  box (Enter commits, Shift+Enter adds a line), staged / changes / merge
  groups with stage, unstage and discard per file or all at once, Push
  (Publish for a new branch), Pull, Fetch and Stash.
- Branch picker: switch to a local or remote branch, or type a name to make
  one. Stash and Pop Stash in the Git menu.
- Diff view, side by side or inline: open it from a source control row or
  Git > Open Changes.
- Line blame (Git > Toggle Line Blame) after the cursor line, File History
  (pick a commit to see its change) and Git Log with the branch graph.
- Merge conflicts are highlighted with Accept Current, Accept Incoming and
  Accept Both above each block; Git > Next Conflict jumps between them.

Live checks
- .fk files are checked a moment after you stop typing, before you save:
  the unsaved text is checked in a copy of the project in a temp folder, and
  its errors show as squiggles and in Problems like saved ones. Settings:
  live_checks = on/off and live_checks_delay_ms.
- A module checked on its own no longer reports a missing main().
- Signature help: inside a call, the signature shows above the line with
  the current parameter picked out (Esc hides it, Ctrl+Shift+Space shows it).
- Rename symbol (F2 in the editor): a task, shape, route or global changes
  across the project, a local only inside its task. Open files change in
  the editor (Ctrl+Z undoes), closed ones are written.
- Quick fixes (Alt+Enter, or Edit > Quick Fix): import a name from the
  project module that defines it, change a misspelled name to a close one,
  give a binding the type it is given, write `and` / `or` for `&&` / `||`.

Editing
- Line commands: move lines (Alt+Up/Down), copy lines (Shift+Alt+Up/Down),
  delete lines (Ctrl+Shift+K), new line below / above (Ctrl+Enter /
  Ctrl+Shift+Enter, indented one step after a brace), toggle comments
  (Ctrl+/, or the Visual Studio chords Ctrl+K Ctrl+C / Ctrl+K Ctrl+U).
- Replace in the find bar (Ctrl+H); Ctrl+Enter replaces every match as one
  undo step.
- More cursors: Alt+click, Ctrl+Alt+Up/Down, Alt+J (next occurrence) and
  Ctrl+Shift+L (all occurrences). Typing, Enter, Backspace, Delete and the
  arrow keys work at every cursor as one undo step; copy joins the
  selections, and a paste with one line per cursor gives each its line.
  Esc goes back to one cursor.
- Menus taller than the window scroll (wheel or arrow keys).
- Folding: click the arrow in the gutter, or Ctrl+K Ctrl+L at the caret;
  Ctrl+K Ctrl+0 folds every top-level block and Ctrl+K Ctrl+J unfolds them
  all (also in the View menu). The arrow keys step over a folded block, and
  a jump, find or undo into one opens it. Folds stay with their line as
  you edit above them.

Search
- Search view (Ctrl+Shift+F, or the search icon): find and replace in every
  file of the folder, results grouped by file, click a hit to jump to it.
  Replace in files asks first and edits open tabs in place.
- Match Case (Alt+C) and regex (Alt+R) toggles, powered by FreakGrep's regex
  engine with exact match highlights.
- Files that .gitignore leaves out are skipped by search and Go to file.

Files
- Open files that change on disk reload by themselves (Ctrl+Z brings back
  the old text); a file with unsaved changes keeps them and the status bar
  says the disk changed.
- Opening a folder again reopens the files it had open, at the same lines.

Navigation
- Go to symbol: Ctrl+Shift+O lists the file's tasks, shapes, doctrines,
  routes and pilots; Ctrl+T searches the whole folder.

Settings
- File > Settings and Keys opens settings.txt (next to the recent folders
  list); saving it applies it. auto_save = delay saves a moment after you
  stop typing, focus saves a tab when you leave it.
- "key ctrl+shift+p = goto_file" lines bind keys to any menu command;
  mistakes show in the status bar with their line number.

Problems
- F8 / Shift+F8 jump to the next / previous problem, across files.
- Locations like `src/a.fk:12:3` in the output and terminal panels are
  underlined; click one to open the file at that line.

Editing
- Editor with FREAK highlighting, bracket matching and highlights of the word
  under the cursor; undo / redo, duplicate line, indent / outdent, word jumps
  and selection, double-click to select a word.
- System clipboard on both platforms (Ctrl+C / Ctrl+X / Ctrl+V).
- File explorer and tabs; open a folder or file from the command line or
  by dragging it onto the exe.

Files
- Menu bar like VS Code (File, Edit, View, Go, Run, Terminal, Help), with
  the mouse or Alt+letter.
- Start page when no folder is open: New File, Open File, Open Folder and
  recent folders.
- Open Folder / Open File / Save As use the system dialogs (Windows, or
  zenity / kdialog on Linux; a typed path otherwise). Ctrl+K Ctrl+O opens
  a folder, Ctrl+O a file, Ctrl+R a recent folder.
- Untitled files (Ctrl+N) and Save As (Ctrl+Shift+S).
- Explorer file management from the right-click menu or keys: New File,
  New Folder (a/b makes both), Rename (F2), Delete to the Recycle Bin or
  trash (Del), cut / copy / paste of files and folders, Copy Path, Copy
  Relative Path, Open Containing Folder, Open in Terminal. Open tabs follow
  renames and close when their file is deleted.
- Go to file (Ctrl+P), find (Ctrl+F, F3), go to line (Ctrl+G).
- Completion as you type, hover signatures and docs, go to definition
  (F12 or Ctrl+click), for the project's own tasks and the standard library.

Build and run
- F5 run, Shift+F5 stop, F7 / Ctrl+Shift+B build, Ctrl+Shift+T test, all
  through the `freak` command, with output in the bottom panel (Ctrl+J).
- Programs that read input get it from the line under the output.
- Opening or saving a `.fk` file runs `freak check`: errors get a red squiggle, the
  status bar shows the message, and the problems list (Ctrl+Shift+M) has
  them all.
- Terminal tab (Ctrl+Shift+J): the system shell on a pipe.

Known limits
- The terminal has no prompt and can't run full-screen programs.
- There is no language server yet: errors come from `freak check`.
- No debugger, and no AI wingmen yet.
- Built with a patched FREAK toolchain (patches/); building Sortie yourself
  needs those patches until they ship in a FREAK release (BUILD.md).

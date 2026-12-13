# Changelog

## 0.1.0 Developer Preview

The first release of Sortie, the FREAK IDE written in FREAK. Native on
Windows x64 (Direct3D 11) and Linux x64 (X11, or Wayland through XWayland).
Needs FREAK 0.16 installed.

Editing
- Editor with FREAK highlighting, bracket matching and highlights of the word
  under the cursor; undo / redo, duplicate line, indent / outdent, word jumps
  and selection, double-click to select a word.
- System clipboard on both platforms (Ctrl+C / Ctrl+X / Ctrl+V).
- File explorer and tabs; open a folder or file from the command line,
  by dragging it onto the exe, or with Ctrl+O (recent folders remembered).
- Go to file (Ctrl+P), find (Ctrl+F, F3), go to line (Ctrl+G).
- Completion as you type, hover signatures and docs, go to definition
  (F12 or Ctrl+click), for the project's own tasks and the standard library.

Build and run
- F5 run, Shift+F5 stop, F7 / Ctrl+Shift+B build, Ctrl+Shift+T test, all
  through the `freak` command, with output in the bottom panel (Ctrl+J).
- Programs that read input get it from the line under the output.
- Saving a `.fk` file runs `freak check`: errors get a red squiggle, the
  status bar shows the message, and the problems list (Ctrl+Shift+M) has
  them all.
- Terminal tab (Ctrl+Shift+J): the system shell on a pipe.

Known limits
- The terminal has no prompt and can't run full-screen programs.
- Errors appear on save, not as you type; there is no language server yet.
- No debugger, and no AI wingmen yet.
- Built with a patched FREAK toolchain (patches/); building Sortie yourself
  needs those patches until they ship in a FREAK release (BUILD.md).

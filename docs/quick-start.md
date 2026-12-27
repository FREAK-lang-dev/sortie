# Sortie quick start (for C# developers)

Sortie is an IDE for FREAK, written in FREAK. This page gets you from zero
to editing and running a FREAK program in about five minutes.

## 1. Install FREAK

Sortie runs the `freak` command for you, so FREAK 0.16 has to be installed
first (https://freaklang.dev, or the installers in the Freak-lang repo).

- Windows: `irm https://raw.githubusercontent.com/FREAK-lang-dev/Freak-lang/main/install.ps1 | iex`
- Linux: `curl -fsSL https://raw.githubusercontent.com/FREAK-lang-dev/Freak-lang/main/install.sh | bash`

Check with `freak --version` and `hangar --version`: the installer puts both
in the same folder, and the steps below need both on `PATH`.
Sortie looks on `PATH`, in the installer's folder and in your shell's `PATH`.
If it still can't find `freak`, set `SORTIE_FREAK` to the full path of `freak` / `freak.exe`.

## 2. Make a project

```
mkdir hello && cd hello
hangar init
```

That writes `hangar.toml` (the project file, like a `.csproj`) and
`src/main.fk`.

## 3. Open it in Sortie

With Sortie Setup: run `SortieSetup.exe` (or `sortie-setup-linux-x64`) from
the releases page, then start Sortie from the Start or applications menu.
Newer versions show up as a green "Update to ..." in the status bar.
Windows may say it doesn't know the program, because it isn't code-signed:
**More info**, then **Run anyway**.

Without it: download the zip (Windows) or tarball (Linux) for Sortie 0.1.0.

- Windows: unzip `sortie-0.1.0-windows-x64.zip` and run `Sortie.exe`. The
  start page has **Open Folder** (or File > Open Folder, Ctrl+K Ctrl+O) and
  your recent folders. Dragging the folder onto `Sortie.exe` works too.
- Linux: untar `sortie-0.1.0-linux-x64.tar.gz` and run `./sortie/sortie`
  for the start page, or `./sortie/sortie ~/hello` to open the folder.

Press **F5**. Sortie saves, runs `freak run`, and shows the output in the
panel at the bottom. If the program reads input (`ask("Name: ")`), type it
in the line under the output and press Enter. Saving a `.fk` file checks
it: errors get a red squiggle, and **Ctrl+Shift+M** lists them.

The icons on the far left open the file tree (Ctrl+B), search in files (Ctrl+Shift+F)
and the problems list (Ctrl+Shift+M, with a red count when there are any).

The menu bar works like VS Code's: File has New Text File, Open File, Open
Folder, Open Recent, Save As and Save All. Right-click the explorer for New
File, New Folder, Rename (F2), Delete (Del, to the Recycle Bin or trash),
cut / copy / paste of files, Copy Path and Open Containing Folder.

## Keys you'll reach for

| Visual Studio / VS Code | Sortie |
|---|---|
| F5 run, Shift+F5 stop | same |
| Ctrl+Shift+B build | same (or F7) |
| Ctrl+P go to file | same |
| Ctrl+F find, F3 next | same |
| Ctrl+H replace | same |
| Ctrl+Shift+F find in files, Ctrl+Shift+H replace in files | same; Alt+C match case, Alt+R regex |
| Alt+Up/Down move line, Shift+Alt+Up/Down copy line | same |
| Ctrl+Shift+K delete line | same |
| Alt+click, Ctrl+Alt+Up/Down add a cursor; Ctrl+D (VS Code) / Shift+Alt+. (VS) next occurrence; Ctrl+Shift+L all occurrences | same, but next occurrence is Alt+J (JetBrains), since Ctrl+D duplicates the line like Visual Studio; Esc goes back to one cursor |
| Ctrl+K Ctrl+C / Ctrl+K Ctrl+U comment, Ctrl+/ toggle | same |
| Ctrl+Enter / Ctrl+Shift+Enter new line below / above | same |
| Ctrl+Shift+[ / Ctrl+Shift+] fold / unfold, Ctrl+K Ctrl+0 / Ctrl+K Ctrl+J fold / unfold all | Ctrl+K Ctrl+L toggles the fold at the caret (or click the gutter arrow); Ctrl+K Ctrl+0 / Ctrl+K Ctrl+J the same |
| Ctrl+wheel zoom | same, for the whole window; also Ctrl and + or -, View > Actual Size for 100% |
| Ctrl+G go to line | same |
| Ctrl+Shift+O go to symbol, Ctrl+T in workspace | same |
| F12 go to definition | same, or Ctrl+click |
| F8 next problem, Shift+F8 previous | same |
| Ctrl+Space completion | shows up as you type |
| Ctrl+J panel | same |
| Ctrl+` terminal | Ctrl+Shift+J |
| Ctrl+O open file | same |
| Ctrl+K Ctrl+O open folder | same |
| Ctrl+N new file, Ctrl+Shift+S save as | same |
| F2 rename, Del delete (explorer) | same |
| F2 rename symbol (editor) | same: a top-level name changes across the project, a local only in its task |
| Ctrl+. / Alt+Enter (JetBrains) quick fix | Alt+Enter: import a name from its module, change a misspelled name, fix a binding's type, write `and` / `or` |
| Ctrl+Shift+Space parameter info | shows by itself inside a call; Esc hides it, Ctrl+Shift+Space brings it back |
| Ctrl+Shift+G source control | same: commit box (Enter commits), stage / unstage / discard, push, pull, fetch, stash, branch picker |
| Alt+F5 / Shift+Alt+F5 next / previous change | same; click a gutter bar to peek, stage or revert that change |
| Git: Open Changes, file history, blame | Git menu: Open Changes (diff side by side or inline), File History, Git Log, Toggle Line Blame |
| Settings (Ctrl+,) and Keyboard Shortcuts | File > Settings and Keys: settings.txt with auto save and `key ctrl+shift+p = goto_file` lines |
| launchSettings.json / run configurations | `sortie.toml` `[run.NAME]` tables; Run > Select Run Configuration... |
| Tasks (tasks.json) | `sortie.toml` `[task.NAME]` tables; Run > Run Task... |
| Test Explorer | Testing view (flask icon): Run All, run one test, a gutter arrow on `main()` |
| NuGet package manager | Hangar view (crate icon): add, update, remove, search, sign in, publish |
| Several terminals, Ctrl+Shift+5 split | + in the terminal tabs, Alt+Left / Alt+Right switch; Ctrl+Shift+5 splits |
| Markdown preview (Ctrl+K V) | same, or Ctrl+Shift+V |

## Run configurations and tasks

Put a `sortie.toml` next to `hangar.toml` (Run > Edit Run Configurations
writes an example):

```toml
[run.demo]
args = ["--level", "3"]          # the program's arguments
env = { LOG = "debug" }          # extra environment variables
cwd = "."                        # working folder, relative to this file
flags = ["--c"]                  # extra `freak run` flags
# file = "src/tool.fk"           # another entry file

[task.outdated]
command = "hangar outdated"  # any shell command
cwd = "."
```

Run > Select Run Configuration... picks what F5 runs; Run > Run Task...
starts a task in the output panel.

## Discord

With the Discord desktop app running, your profile shows the open file, the
line and column, and the project. In settings.txt (File > Settings and Keys),
`discord = private` only says that you're writing FREAK, and `discord = off`
shows nothing.

## kamishibai templates

In a project whose `main()` presses its templates when `KS_PRESS=1` is set
(as kamishibai's README shows), saving a `.koma` file presses it, and F5
presses changed ones first. Mistakes show in the template as you type.
`press_on_save = off` in settings.txt leaves pressing to F5.

## FREAK for C# developers

```fk
-- C# class -> FREAK shape (data) + impl (methods)
shape Fighter {
    name: word,
    power: int
}

impl Fighter {
    task greet(self) -> word {
        give back "I'm {self.name}"
    }
}

task add(a: int, b: int) -> int {
    give back a + b
}

task main() {
    pilot f = Fighter { name: "Takeru", power: 9000 }
    say f.greet()
    pilot mut total = 0
    pilot nums: List<int> = [1, 2, 3]
    for each n in nums {
        total += n
    }
    nums.push(4)
    when total {
        6 -> say "six"
        _ -> say "something else"
    }
    if total > 5 and nums.length() == 4 { say "big" } else { say "small" }
    fixed pilot LIMIT = 10
    say "sum {add(1, LIMIT)}"
}
```

| C# | FREAK |
|---|---|
| `var x = 1;` | `pilot x = 1` (immutable) |
| `int x = 1; x++;` | `pilot mut x = 1` then `x += 1` |
| `const int Max = 10;` | `fixed pilot MAX = 10` |
| `string` | `word` |
| `int`, `long`, `double`, `bool` | `int` (64-bit), `int`, `num`, `bool` |
| `List<int>`, `.Add`, `.Count` | `List<int>`, `.push`, `.length()` |
| `static int Add(int a, int b)` | `task add(a: int, b: int) -> int` |
| `return x;` | `give back x` |
| `Console.WriteLine($"hi {name}")` | `say "hi {name}"` |
| `class` / `struct` | `shape` + `impl` |
| `interface` | `doctrine` |
| `switch` | `when` (`_` is `default`) |
| `foreach (var n in xs)` | `for each n in xs` |
| `for (int i = 0; i < 3; i++)` | `for each i in 0..3` |
| `while (c)` | `repeat while c` |
| `&&`, `\|\|`, `!` | `and`, `or`, `not` |
| `// comment` | `-- comment` |
| `using System.IO;` | `use std::...`; file calls are `fs::...` |
| NuGet / `.csproj` | Hangar / `hangar.toml` (`hangar add <pkg>`) |

Statements end at the line end, no semicolons. `{name}` inside a string is
interpolation.

## What this preview doesn't do yet

- The terminal is a shell on a pipe, not a full console: commands that
  print lines work, full-screen programs (vim, less, top) don't, and there's
  no prompt.
- No debugger and no AI wingmen yet.
- Errors show while you type (live_checks in settings.txt, on by default):
  Sortie checks the unsaved text in a copy of the project in a temp
  folder, so the first check of a project fetches its packages once there.

Found something broken? A screenshot and what you pressed helps the most.

# Console script files

A text file of console commands, run one after the other with the console command `script.run <file>`.
The commands are the same as those typed into the console.
A related feature, the ten script settings `dsda_script_0` to `dsda_script_9`, runs commands stored in the configuration instead of a file; it is described at the end.

## Written by / read by

| | |
| --- | --- |
| Console command | `script.run <file>` (`console_ScriptRun`, `dsda/console.cpp`) |
| Read by | `console_ScriptRun` (`M_ReadFileToString`) |
| Each command run by | `console_ScriptRunLine` → `dsda_ExecuteConsole` (`dsda/console.cpp`) |
| Written by | nothing in the game; the player writes it |

## Name and location

Any name; there is no default extension.
The argument is the first word after `script.run` (read with `%s`, so it cannot contain a space).
The file is looked up with `I_FindFile(name, "")`, which tries the name in each directory listed on the [WAD page](wad/README.md#the-iwad), in that order: the executable's directory first, then (not on Windows) the configuration directory, then the current directory, and so on. The empty extension adds nothing.
An absolute path is found as it is; a relative one is found in the first of those directories that has it, so a file of the same name in the executable's directory wins over one in the current directory.
Whether the name's case must match the file depends on the file system.
If it is not found, `Cannot find script file (<name>)` is logged and the command fails; if it cannot be read, `Unable to read script file (<path>)`.

The console, and so `script.run`, only works during a level.

## Format

Plain text. The file is cut into commands with `strtok(buffer, "\n;")`:

- every newline and every `;` ends a command, so several commands can share a line;
- empty pieces (blank lines, `;;`) are skipped.

Each piece is then handled by `console_ScriptRunLine`:

| Piece | Handling |
| --- | --- |
| First character `#`, `!` or `/` | A comment, skipped. `//` comments work because they start with `/`. |
| 64 characters or more (`CONSOLE_ENTRY_SIZE`) | Error `Script line too long`, the script stops. |
| Anything else | Run as a console command. |

A command is `<command> <arguments>`: `dsda_ExecuteConsole` reads the first word as the command name and the rest of the piece, after the spaces, as the arguments.
The name must equal a name in `console_commands` (`dsda/console.cpp`) as a whole word, ignoring case (`stricmp`); there are no prefixes or abbreviations.
The command must be allowed at that moment (`dsda_AuthorizeCommand`): some commands are refused while recording or playing back a demo, or in strict mode.
An unknown, refused or failing command logs `Script line failed: "<line>"`, and the script stops there; commands before it stay done.

Example:

```
# give everything, then god mode and invulnerability
idkfa
// a comment
iddqd; idbeholdv
```

The commands themselves are listed in `console_commands` (`dsda/console.cpp`), with their flags; the [console guide](../guides/console.md) lists them with their arguments.
A command is refused while a demo is recorded or played back unless its entry has `ConsoleCommandFlag::Demo`, and in strict mode unless it has `ConsoleCommandFlag::Strict`.

## Script settings

`dsda_script_0` ... `dsda_script_9` (empty by default) each hold a line of commands separated by `;`.
The key bound to `input_script_<n>` runs script `<n>` through `dsda_ExecuteConsoleScript`, during a level only.
The pieces go through the same `console_ScriptRunLine`, so comments and the length limit work the same way.
The game reports `Script <n> executed` or `Script <n> failed`.

## Limits

- A command, with its arguments, is at most 63 characters.
- The file name is at most 63 characters (the console entry size).

## Quirks

- `;` splits even inside a comment: in `# note; iddqd`, `iddqd` is run.
- The comment test looks at the first character only: an indented `#` line is run as a command, fails as unknown and stops the script.
- `\r` is not a separator, so with Windows line endings each piece keeps a trailing `\r`. The command name still parses (`%s` stops at it), but the arguments keep it; whether each command copes was not checked.
- A piece of only spaces (or only `\r`, which is what a blank line becomes in a file with Windows line endings) is not skipped. `dsda_ExecuteConsole` then finds no command: `sscanf` returns `EOF`, which the code treats as success, and the command name it compares is uninitialised.
- `script.run` without a file name: `sscanf` returns `EOF`, which the `if` takes as success, and the uninitialised name buffer is passed to `I_FindFile`.
- A script that runs `script.run` itself breaks the outer script: both use `strtok`, so after the inner script the outer one continues from the inner one's state.
- The script settings are split the first time each one is run and then kept, so changing a setting later in the same session has no effect on that script (`dsda_console_script_lines` is never cleared).

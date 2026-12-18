# DEH log (`-dehout`)

A text log of what the DEHACKED/BEX parser did: every line it read and every change it made or refused.
It is meant for authors debugging a DEHACKED file or lump.

## Written by / read by

| | |
| --- | --- |
| Command-line argument | `-dehout <file>`, or its alias `-bexout <file>` (`ArgId::Dehout`) |
| Name passed by | `D_dehout` (`d_main.cpp`), to every `ProcessDehFile` call for `-deh` files and `DEHACKED` lumps |
| Opened and closed by | `ProcessDehFile` (`d_deh.cpp`) |
| Written by | `deh_log` (`d_deh.cpp`), a `vfprintf` wrapper that does nothing while no log is open |
| Read by | nothing in the game |

## Name and location

The file name given to `-dehout`, used as is: a relative name is relative to the current working directory.
The name `-` sends the log to standard output.
If the file cannot be opened, a warning is logged and the log goes to standard output instead.

## Mode

- The first DEH file or lump of the session opens the log with `"wt"`: the file is created or truncated.
- Every later one opens it with `"at"`: it is appended to.
- Each top-level `ProcessDehFile` call closes the log at its end (unless it is standard output); a file pulled in by `INCLUDE` writes into the open log.

So one run of the game leaves one log covering every DEH file and lump it loaded, in load order.
Text mode: lines end in `\n`, or `\r\n` on Windows.

## Format

The messages are `printf` format strings in `d_deh.cpp`; there is no fixed record layout.
For each DEH file or lump the log has:

| Message | When |
| --- | --- |
| `\nLoading DEH file <name>\n\n` or `\nLoading DEH lump from <wad file>\n\n` | At the start of each file or lump. |
| `Line='<line>'` | For every line the main loop of `ProcessDehFile` reads, with `\r` and `\n` stripped, including blank and comment lines. Lines a block handler reads itself are logged by that handler, if at all. |
| `Processing function [<n>] for <block>` | For each line handled by a block handler (`deh_blocks`). |
| `Branching to include file <name>...` / `...continuing with <name>` | Around an `INCLUDE`. |
| `No files may be included from wads: <line>` | An `INCLUDE` inside a lump, which is refused. |
| Block messages | From the block handlers, for example `Thing line: '<line>'`, `Processing Frame at index <n>: <key>`, ` - tics = <value>`, `Changed par time for MAP<nn> from <old> to <new>`, `Bad data pair in '<line>'`, `Invalid frame pointer mnemonic '<name>' at <n>`. |

## Limits

None of its own; each message is printed with `vfprintf`.

## Quirks

- The log is only opened by `ProcessDehFile`, so when no DEH file or lump is loaded, no file is created.
- When a file is not found or a lump is empty, `ProcessDehFile` returns before its end and the log is not closed there; the next DEH file keeps writing to it.

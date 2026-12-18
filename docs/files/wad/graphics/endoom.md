# ENDOOM, ENDBOOM and ENDTEXT

The text screen shown when the game exits: 80 columns by 25 rows of characters with colours, in the format of a PC text-mode screen.
Doom uses `ENDBOOM` if there is one, else `ENDOOM`; Heretic uses `ENDTEXT`; Hexen shows nothing.

## Name and lookup

`dsda_CacheEndoom` finds the lump with `W_CheckNumForName`: the global namespace, the first 8 characters, case ignored, the last lump of the name.

| Game | Names tried |
| --- | --- |
| Doom | `ENDBOOM`; only if there is none, `ENDOOM`. |
| Heretic | `ENDTEXT`. |
| Hexen | None. |

A missing lump is not an error: nothing is shown.
Only the first name found is checked: an `ENDBOOM` that is not 4000 bytes long shows nothing, even when a valid `ENDOOM` exists.

## Read by / written by

Nothing writes these lumps; the game only reads them.

| Function | File | Role |
| --- | --- | --- |
| `dsda_CacheEndoom` | `dsda/endoom.cpp` | Called during shutdown from `I_EssentialQuit` (`SDL/i_main.cpp`), just before the WADs are closed: picks the lump and copies it into memory. |
| `dsda_DumpEndoom`, `dsda_WindowEndoom`, `dsda_TerminalEndoom` | `dsda/endoom.cpp` | Called from `I_Quit` (`SDL/i_main.cpp`), after the settings are saved: show it in a window or print it to the terminal. |

## Layout

The lump is 2000 cells, row by row, 80 cells per row; each cell is two bytes:

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 1 | uint8 | Character, in code page 437. |
| 1 | 1 | uint8 | Attribute: bits 0...3 foreground colour (0...15), bits 4...6 background colour (0...7), bit 7 blink. |

The cell at column x, row y is at offset (y × 80 + x) × 2.

## When it is shown

| Setting | Effect |
| --- | --- |
| `show_endoom` 0 | Never. |
| `show_endoom` 1 | Always. |
| `show_endoom` 2 | Only if the lump comes from a PWAD given with `-file` (or from such a PWAD's autoload directory, `W_PWADLumpNumExists`), or if neither the last `THINGS` lump nor the last `TEXTMAP` lump comes from such a PWAD or an autoload file (`W_PWADMapsExist`). |

It is never shown when the game was started to record or play a demo (`started_demo`: `-record`, `-recordfromto`, `-playdemo`, `-timedemo` or `-fastdemo`), and never in Hexen.

## Output

| Setting | Output |
| --- | --- |
| `export_endoom` 0 | A window drawn with libtextscreen (`textscreen/`), 80 × 25; waits for a key. |
| `export_endoom` 1 | Printed to the terminal with ANSI escape codes, a line break after every 80 cells. |

In the terminal, the colours are mapped from the PC order to ANSI (`color_lookup`), colours 8...15 printed as bold, and bit 7 as blink.
With `ansi_endoom` 2 each character is converted to UTF-8 through the table `cp437_to_utf8`; otherwise the byte is printed as it is.
A character 0 is printed as a space.

## Variants

| Game | Lump |
| --- | --- |
| Doom | `ENDBOOM`, else `ENDOOM` |
| Heretic | `ENDTEXT` |
| Hexen | None; nothing is shown. |

The layout is the same for all three lumps.

## Limits and validation

- The lump must be exactly 4000 bytes; any other length and nothing is shown.
- `ENDBOOM` is preferred over `ENDOOM` even when the `ENDOOM` comes from a later WAD.

## Quirks

- The `cp437_to_utf8` entry for 0x9A (`Ü`) is followed by a tab character, so the terminal output prints a tab after it.

## Checked against

Code only: no file in the repository contains `ENDOOM`, `ENDBOOM` or `ENDTEXT`.

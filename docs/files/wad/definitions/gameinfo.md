# `GAMEINFO`

A text lump with which a PWAD names the IWAD it needs, so that it can be started with `-file` alone.
The engine reads only the key `IWAD`.

## Read by

| Function | File | What it does |
| --- | --- | --- |
| `IdentifyVersion` | `d_main.cpp` | Without `-iwad`: loads the `-file` WADs and ZIPs and the WADs autoloaded for them, builds a temporary lump index (`W_Init`), calls `dsda_LoadGameInfo`, then drops the index again (`dsda_ResetInitLumpCache`). |
| `dsda_LoadGameInfo` | `dsda/gameinfo.cpp` | Parses the last `GAMEINFO` lump (`W_CheckNumForName`) into `iwadlump`. |
| `FindIWADFile` | `d_main.cpp` | Looks for the named IWAD (`I_FindWad`). |
| `Scanner` | `scanner.cpp` | The tokenizer, the same as for [`UMAPINFO`](umapinfo.md#tokens-scanner). |

## Name and lookup

- The lump is found by its name, `GAMEINFO`, in the global namespace, with `W_CheckNumForName`: case ignored, at most 8 characters compared.
- Only the last `GAMEINFO` lump loaded at that point is read (see [When it is used](#when-it-is-used) for which WADs are loaded then); earlier ones are ignored.
- The key `IWAD` is compared whole and ignoring case (`stricmp`); it may be written as an identifier or a quoted string.
- The value is a file name. `FindIWADFile` passes it to `I_FindWad`, which searches the directories listed on the [WAD page](../README.md#the-iwad); in each directory it tries the name as given, then with `.wad` appended. Whether the name's case must match the file on disk depends on the file system.

## Syntax

```
IWAD = "doom2.wad"
```

`dsda_ParseGameInfoLine` reads one item at a time:

- A string or identifier `IWAD` (any case) must be followed by `=` and a string or identifier; that value becomes the IWAD name. A later `IWAD` line replaces an earlier one.
- Any other string or identifier is skipped; the next token (usually `=`) is not a string, so the rest of its line is skipped.
- Any other token is skipped with the rest of its line.

Comments are `//` and `/* */`.
Write the value as a quoted string: an unquoted value is an identifier, which is lowercased and ends at the first character that is not a letter, digit, `_`, `/` or `\`, so `IWAD = doom2.wad` gives `doom2`.
`I_FindWad` still finds `doom2.wad` then, since it tries `.wad` appended (below); but the rest of the line (`.wad`) is read as the next item and skipped.

## When it is used

| Case | Result |
| --- | --- |
| `-iwad` given | `GAMEINFO` is not read. |
| `-heretic` or `-hexen` given (or the executable name ends in `-heretic` or `-hexen`) | `heretic.wad` or `hexen.wad` is used; `GAMEINFO` is read but its value is not used (`FindIWADFile`). |
| The named IWAD is found | It is used, and the start-up log says `Detected GAMEINFO lump: NAME`. |
| The named IWAD is not found | The name is dropped and the usual IWAD search runs (without the `ExMy` detection of the next row). |
| No `GAMEINFO` | If the loaded WADs contain an `ExMy` level, an episode-style IWAD is searched for (`dsda_DetectEpisodeStructure`; the log then says, for example, `Detected E1M1 lump: doom.wad`); otherwise the usual search. |

Only the WADs loaded at that point count: `-file` WADs and ZIPs and the WADs in their autoload folders.
The IWAD and the engine WAD are not loaded yet, and `.deh` files are ignored.

## Limits and validation

- `IWAD` without `=` or without a value stops the game (the scanner's error goes to `Log::Fatal`).
- Other keys are not checked.

## Checked against

Code only: there is no `GAMEINFO` lump in the repository.

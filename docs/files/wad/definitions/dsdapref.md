# `DSDAPREF`

A text lump with which a WAD says which renderer it is made for; the game then warns players who use the other one.
The keys and their meaning are described in [dsdapref.md](../../../dsdapref.md); this page adds how the lump is read.

## Read by

| Function | File | What it does |
| --- | --- | --- |
| `dsda_LoadWadPreferences` | `dsda/preferences.cpp` | Reads the last `DSDAPREF` lump (`W_CheckNumForName`), once at start-up after `R_Init` (`D_DoomMainSetup`). |
| `dsda_HandleWadPreferences` | `dsda/preferences.cpp` | Shows the alert once, at the first level start (`dsda_HandleMapPreferences`, from `p_setup.cpp`). |

## Name and lookup

- The lump is found by its name, `DSDAPREF`, in the global namespace, with `W_CheckNumForName`: case ignored, at most 8 characters compared.
- Only the last `DSDAPREF` lump loaded is read; earlier ones are ignored.
- The lump is read as a C string (`W_ReadLumpToString`), so a zero byte ends it.
- Keys are compared whole and ignoring case (`strcasecmp`).

## Parsing

- The lump is split into lines at CR and LF (`dsda_SplitString`); empty lines disappear.
- A line starting with `/` is a comment.
- Otherwise the line is read with `sscanf("%32s %d")`: a key of up to 32 characters and an optional decimal value. Without a value (or with a value that is not a number) the value is 1.
- Keys are compared case-insensitively (`strcasecmp`).
- An unknown key gives the warning `Unknown DSDAPREF key: ...`.
- A value other than 0 turns the preference on; 0 turns it off. A later line for the same key wins.

| Key | Alert |
| --- | --- |
| `prefer_opengl` | In software mode: "This wad may have rendering errors in software mode!" |
| `prefer_software` | In OpenGL mode: "This wad may have rendering errors in opengl mode!" |

The per-level alerts ("This level may have rendering errors ...") do not come from this lump: map loading sets them (`dsda_PreferOpenGL`, `dsda_PreferSoftware`).

## Quirks

- The fatal error `DSDAPREF lump has unknown format!` cannot happen: `%32s` always reads something from a non-empty line.
- A line of only blanks makes `sscanf` return `EOF`, which the check does not catch; the key of the previous line is then applied again with the value 1.
- `dsda_SplitString` sizes its result by counting LF only, but splits at CR too; a lump with CR-only line ends has more lines than slots.

## Checked against

Code only: there is no `DSDAPREF` lump in the repository.

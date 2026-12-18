# MUSINFO

`MUSINFO` is a text lump that gives a map up to 65 numbered music lumps.
Music changer things placed in the map switch to one of them when the player enters their sector.
Entry 0 is the map's own music, unless `MUSINFO` sets it.

**Read by:** `S_ParseMusInfo` in `s_advsound.cpp`, called by `P_SetupLevel` (`p_setup.cpp`) with the map's lump name each time a map is loaded, before `S_Start`.
**Used by:** `S_Start` in `s_sound.cpp` (entry 0); `MusInfoThinker` and `T_MAPMusic` in `s_advsound.cpp` (the changers); `S_ChangeMusInfoMusic` in `s_sound.cpp` (playing).

## Name and lookup

- `S_ParseMusInfo` checks for `MUSINFO` with `W_LumpNameExists` and opens it with `SC_OpenLump` (`W_GetNumForName`): the global namespace, case ignored, the last `MUSINFO` loaded. Only that one is read; lumps of the same name in earlier WADs are not merged.
- Inside, a map is found by its map lump name (`E1M1`, `MAP01`, ...), compared without regard to case.
- Each entry's music lump is any global lump, found with `W_CheckNumForName` (first 8 characters, case ignored).

## Tokens

`SC_GetString` (`sc_man.cpp`), as for Hexen's `SNDINFO` ([sndinfo.md](sndinfo.md#tokens-sc_getstring-in-sc_mancpp)): tokens are separated by whitespace (bytes of value 32 or less), `;` starts a comment to the end of the line, `"..."` is one token.

## Syntax

```
musinfo = { token } map-name { entry } ...
entry   = number lump
```

There is no block syntax: the parser looks for one token, the current map's lump name, and reads entries after it.

1. Tokens are read until one equals the map's lump name (`E1M1`, `MAP01`; `SC_Compare`, without regard to case). Every token is compared, including the numbers and lump names of other maps' entries.
2. From the token after the map name, each token is handled in turn:
   - A token whose first character is `E`, `e`, `M` or `m` ends the map's entries (it is taken as the next map's name). Parsing stops.
   - A number from 0 to 64 (`MAX_MUS_ENTRIES` is 65) is an entry number. The next token is its lump.
   - Anything else gives the error `Number not in range 0 to 64` and is dropped; the next token is handled as a new entry.

| Element | Meaning |
| --- | --- |
| `map-name` | The map's lump name, as given by `dsda_MapLumpName`. |
| `number` | Read by `M_StrToInt`: decimal, `0x` hexadecimal or leading-`0` octal; characters after the number are ignored. |
| `lump` | Any lump name. It must exist when the map is loaded (`W_CheckNumForName`); otherwise the error `Unknown MUS lump` is logged and the entry is left empty. The format is whatever the music code accepts ([music.md](music.md)). |

A later entry with the same number replaces an earlier one.
Errors are logged (`Log::Error`) and parsing goes on; none is fatal.

## Behaviour

- **Map start.** `S_ParseMusInfo` clears all entries (entry 0 to -1, the others to 0) and then reads the lump. If MUSINFO music is playing, its lump stays recorded as the current item (`musinfo.current_item`; the comment says this avoids restarting it). In `S_Start`:
  - if the map's music comes from a lump given by a map definition lump (UMAPINFO `music`), that lump becomes entry 0, replacing a `MUSINFO` entry 0;
  - otherwise, if `MUSINFO` set entry 0, the map starts with that lump instead of its normal music;
  - otherwise entry 0 becomes the map's normal music.
- **Changers.** A music changer (`MobjType::Musicsource`) checks every tic whether the display player's object is in its sector (`MusInfoThinker`). If so, and it is not already the current changer, it becomes the current one and a 30-tic countdown starts.
- **Change.** When the countdown ends (`T_MAPMusic`), the changer's entry number is `iden_nums & 0xFFFF`. If that entry holds a lump number above 0, that lump plays, looping (`S_ChangeMusInfoMusic`; nothing happens if it is already playing). Otherwise the warning `MUSINFO entry N not defined` is printed and the music stops.

## Map things

`P_SpawnMapThing` (`p_mobj.cpp`), not in Heretic or Hexen (`!raven`):

| Thing type | Entry |
| --- | --- |
| 14100-14164 | Type - 14100, so 0-64. |
| 14165, in maps of the Hexen format (`map_format.hexen`) | The first argument, clamped to 0-64. |

Both spawn thing type 14164 (`MT_MUSICSOURCE`).

## Variants

- Doom: as above.
- Heretic and Hexen: the lump is read, but no music changer can be placed, so only entry 0 has an effect: it replaces the map's starting music as described above (from the code; not checked at runtime).
- Shareware (`GameMode::Shareware`): the lump is ignored, as if absent.

## Limits and validation

| Case | Result |
| --- | --- |
| No `MUSINFO` lump | Entries cleared; maps start with their normal music. |
| Map not listed | All entries but 0 are empty: every changer but those for entry 0 stops the music. |
| Entry number outside 0-64, or not a number | Error logged, token dropped. |
| Unknown lump | Error logged, entry empty. |
| Changer for an empty entry | Warning, music stops. |

## Quirks

- The end of a map's entries is recognised only by the first letter of a token. After an out-of-range number, its lump token is read as the next entry: a lump name starting with `E` or `M` there ends the map's entries early.
- A lump token that happens to equal the map's lump name in an earlier map's entries starts the map's entries there.
- Only the last `MUSINFO` loaded is read (`SC_OpenLump`).

## Checked against

Code only: no `MUSINFO` lump exists in the repository.

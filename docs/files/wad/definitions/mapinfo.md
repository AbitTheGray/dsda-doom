# `MAPINFO` (Hexen)

Hexen's text lump of level information: each level's name, cluster (hub), warp number, next level, skies, lightning and fade table.
Only Hexen reads it.
This is Hexen's original format, not ZDoom's MAPINFO; Doom and Heretic use [`UMAPINFO`](umapinfo.md) instead.

## Read by

| Function | File | What it does |
| --- | --- | --- |
| `dsda_HexenLoadMapInfo` | `dsda/mapinfo/hexen.cpp` | Parses the lump into the `MapInfo` table, once at start-up (`dsda_LoadMapInfo`, from `D_DoomMainSetup`). Does nothing outside Hexen. |
| `dsda_HexenUpdateMapInfo`, `dsda_HexenInitSky`, `dsda_HexenApplyFadeTable`, `dsda_HexenNextMap`, `dsda_HexenResolveWarp`, ... | `dsda/mapinfo/hexen.cpp` | Use the table during play. |
| `SC_OpenLump`, `SC_GetString`, `SC_GetNumber`, `SC_MustMatchString` | `sc_man.cpp` | Hexen's script tokenizer; its rules are on the [`ANIMDEFS`](animdefs.md#tokens-sc_mancpp) page. |

## Name and lookup

- The lump is found by its name, `MAPINFO` (`MapInfoScriptName`), in the global namespace, with `W_GetNumForName`: case ignored, at most 8 characters compared.
- Only the last `MAPINFO` lump loaded is read; earlier ones (the IWAD's included) are ignored, so a PWAD's lump must define every level it needs.
- The game stops if there is none.
- `map` and the commands are matched whole and ignoring case (`SC_Compare`, `SC_MustMatchString`).
- Texture names (`SKY1`, `SKY2`) are looked up in the texture list, and `FADETABLE` names any lump in the global namespace (`W_GetNumForName`); both ignore case and compare at most 8 characters.
- `-nomapinfo` does not affect this lump (it only turns off [`UMAPINFO`](umapinfo.md)).

## Syntax

```
; comment
map 1 "WINNOWING HALL"
warptrans 1
next 2
cluster 1
sky1 SKY2 0
sky2 SKY3 0
lightning
```

A definition starts with `map`, the level number (1 to 99) and the level's name (one token: quote it if it has blanks).
The commands after it apply to that level until the next `map`.
Keywords are compared case-insensitively; numbers follow the tokenizer's rules (decimal, `0x` hex, leading `0` octal).

| Command (`MapCmdNames`) | Arguments | Sets | Default |
| --- | --- | --- | --- |
| `SKY1` | texture, number | The level's sky texture (`dsda_HexenInitSky`; drawn through `dsda_LegacySkyTexture`, as the map format has `doublesky`), and its scroll speed, stored as `number << 8` (16.16 fixed point) and added to `Sky1ColumnOffset` every tic (`P_AnimateHexenSurfaces`). The renderer code that reads the offset in `r_plane.cpp` is commented out, so whether the sky scrolls was not checked. | `SKY1` (`SKY2` in shareware), 0 |
| `SKY2` | texture, number | Second sky texture and its scroll speed. During a lightning flash `P_LightningFlash` makes it the first sky (`Sky1Texture`) until the flash ends. | same texture as the first sky, 0 |
| `DOUBLESKY` | none | Draw the second sky behind the first. Stored in `DoubleSky`, but the only code that reads it (`r_plane.cpp`) is commented out, so it has no effect here. | off |
| `LIGHTNING` | none | Lightning in the level: random flashes that light sectors with a sky ceiling or a lightning special and play the thunder sound (`P_InitLightning`, `P_LightningFlash`). Without such sectors there is no lightning. | off |
| `FADETABLE` | lump name | Colour map used for the level, for fog (`dsda_HexenApplyFadeTable` puts it in `colormaps[0]`); full-bright sprites only when it is `COLORMAP` | `COLORMAP` |
| `CLUSTER` | number | Hub (cluster) number. Leaving for a level of the same cluster keeps the level's state for a later return (`SV_MapTeleport`) and keeps the player's keys and flight; leaving for another cluster clears them, and leaving clusters 1 to 5 shows the text lump `CLUS1MSG`...`CLUS5MSG` of the cluster left (`InitStats`, `hexen/in_lude.cpp`). | 0 |
| `WARPTRANS` | number | Warp number: the number `-warp`, the level warp cheat and a new game use for the level (`P_TranslateMap`) | the level number |
| `NEXT` | number | Level after this one, for `dsda_NextMap` only: the next-level key (`G_GotoNextLevel`), the hint of the level-change cheat (`cheat_clev0`) and `-chain_episodes`; the previous-level key searches it backwards (`dsda_HexenPrevMap`). A normal exit does not read it: Hexen's exit specials (`Teleport_NewMap`, `Teleport_EndGame`) name their target. | 1 |
| `CDTRACK` | number | Read and ignored | |
| `CD_START_TRACK`, `CD_END1_TRACK`, `CD_END2_TRACK`, `CD_END3_TRACK`, `CD_INTERMISSION_TRACK`, `CD_TITLE_TRACK` | number | Read and ignored | |

The name is copied into 32 bytes (`mapInfo_t::name`), so at most 31 characters are kept.
It is the level title on the automap (`dsda_HexenHUTitle`).
A level's music is not set here: no command sets it, and the `songLump` field of `mapInfo_t` is never written or read. It comes from the `SNDINFO` command `$MAP` (`dsda_SndInfoMapSongLumpName`; see [sndinfo.md](../sound/sndinfo.md#hexen) and the [sound page](../sound/README.md#music-names)).

## Defaults

Before parsing, `MapInfo[0]` gets the defaults in the table above, with the name `DEVELOPMENT MAP`.
Each `map` definition starts as a copy of `MapInfo[0]`, with the warp number set to the level number.
After parsing, `MapCount` is the highest level number defined.
A level above `MapCount` uses `MapInfo[0]` (`QualifyMap`).

## Writing a lump

- Start every definition with `map N "Name"`, `N` from 1 to 98 (see [Quirks](#quirks) for 99), and quote the name if it has blanks or a `;`.
- Define every level from 1 up to the highest one you use: a gap gets a zero-filled entry, not the defaults (see [Quirks](#quirks)).
- Give `WARPTRANS` numbers that are unique: `P_TranslateMap` takes the first level (from 1 up) with the number. A new game goes to the level whose warp number equals the map number asked for (`dsda_HexenNewGameMap`; level 1 if none has it); `-warp` without a number uses `dsda_HexenFirstMap`, which stops the game if no level has warp number 1.
- Only use texture names that exist in `SKY1`/`SKY2` and lump names that exist in `FADETABLE`; a missing one stops the game.
- Give the whole list: the lump replaces the IWAD's.

## Limits and validation

| Case | Result |
| --- | --- |
| A token other than `map` where a definition must start | Game stops: `Script error, "MAPINFO" line ...: Bad syntax.` |
| Level number below 1 or above 99 | Game stops (same message). |
| Unknown command | Game stops (same message, `SC_MustMatchString`). |
| Unknown texture in `SKY1`/`SKY2` | Game stops (`R_TextureNumForName`). |
| Unknown lump in `FADETABLE` | Game stops (`W_GetNumForName`). |
| Same level defined twice | The later definition replaces the earlier one completely. |

## Quirks

- `map 99` passes the range check, but `MapInfo` has 99 entries (0 to 98), so level 99 is written past the end of the table.
- A level number between 1 and `MapCount` that has no definition keeps the zero-filled entry, not the defaults: cluster 0, warp number 0, next level 0, sky texture 0, fade table lump 0, empty name.

## Checked against

Code only: there is no `MAPINFO` lump in the repository.

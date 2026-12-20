# Savegame (`*.dsg`)

A savegame holds the state of a game in progress: a short header that names the save and the WADs it was made with, then the level, its things and thinkers, the players, the random number generator and the automap.
The header and some sections have a fixed layout, but most of the file is in-memory structures (`player_t`, `mobj_t`, the thinker structures) copied byte for byte.
So the file layout depends on the compiler, the platform (pointer size, padding, byte order) and the version of the code that wrote it: a savegame is only meant to be loaded by the same build that wrote it.
See [Compatibility.md](../../Compatibility.md), "Packed structures use `#pragma pack` on every compiler", for one such difference: the packing of `mapthing_t`, which is part of `mobj_t`. The same file explains, in "Forcing a mismatched savegame load works again", how the forced load described below was repaired.

## Read by / written by

| Function | File | Role |
| --- | --- | --- |
| `G_SaveGame`, `G_DoSaveGame` | `g_game.cpp` | Writes the header, calls `dsda_ArchiveAll`, writes the end marker and the file. |
| `G_LoadGame`, `G_DoLoadGame`, `G_ForcedLoadGame` | `g_game.cpp` | Reads the file, checks version and WAD signature, calls `dsda_UnArchiveAll`, checks the end marker. |
| `dsda_ArchiveAll`, `dsda_UnArchiveAll` | `dsda/save.cpp` | The order of the sections after the header. |
| `dsda_SaveGameName`, `dsda_SaveDir`, `dsda_InitSaveDir` | `dsda/save.cpp` | File name and directory. |
| `P_Archive*`, `P_UnArchive*`, `P_SAVE_*`, `P_LOAD_*` | `p_saveg.cpp`, `p_saveg.hpp` | Players, world, thinkers, RNG, automap and the Hexen-format sections. |
| `SV_StoreMapArchive`, `SV_RestoreMapArchive` | `hexen/sv_save.cpp` | Hexen only: the stored hub maps. |
| `M_ReadSaveStrings`, `M_AutoSaveSlot`, `M_QuickSave`, `M_DeleteSaveGame` | `m_menu.cpp` | The menu: reads the description, rotates quicksaves, finds autosave slots, deletes files. |
| `M_WriteFile`, `M_ReadFile` | `m_file.cpp` | Whole-file write and read. |

The whole file is built in memory (`P_InitSaveBuffer`, grown by `CheckSaveGame`) and written in one call; loading reads the whole file into memory first.

## File name and directory

`dsda_SaveGameName` builds the name as `"%s/%s%d.dsg"`: directory, base name, slot number.

| Part | Value |
| --- | --- |
| Directory | With `-save <dir>`: that directory if it exists. Without `-save`: if `dsda_organized_saves` is 1 (the default), the per-WAD data directory (`dsda_DataDir`, below). Otherwise (or if the `-save` directory does not exist): the `DOOMSAVEDIR` environment variable, or else the configuration directory (`I_ConfigDir`). |
| Base name | `dsda-doom-savegame` (`savegamename`, which a DEHACKED `SAVEGAMENAME` string can change). `demosav` for saves made by a demo's save command while the demo plays back. |
| Slot | 0 to 9999; any other value is a fatal error. |

Example: `dsda-doom-savegame3.dsg`.

The per-WAD data directory (`dsda_InitDataDir`, `dsda_InitWadDataDir` in `dsda/data_organizer.cpp`) is `<data>/dsda_doom_data/<iwad>/<pwad 1>/<pwad 2>/...`:

- `<data>` is the `-data` directory if it exists, else `$DOOMDATADIR`, else the configuration directory.
- `<iwad>` and `<pwad n>` are the file names of the IWAD and of the `-file` WADs (`WadSource::Pwad`) in load order, without the directory and the `.wad` extension, in lower case. Only files whose name ends in `.wad` (any case) count, and at most 8 PWADs.
- The directories are created when first needed.

So the same savegame slot means a different file for each combination of WADs.

## Name and lookup

- The game only opens names it builds itself with `dsda_SaveGameName`: no search in other directories, no other extension. A file must be named `<base name><slot>.dsg`, with the slot in decimal without leading zeros, in the directory above.
- The letters are used as written (`dsda-doom-savegame`, `.dsg` in lower case); on a case-sensitive file system another case is not found.
- `M_AutoSaveSlot` lists the save directory with the pattern `*savegame*.dsg`, case-sensitive and unsorted, and reads the slot number from the first digits of the name.
- The menu shows a slot as used when the file can be opened and its first 24 bytes read (`M_ReadSaveStrings`).

Slots as the menu uses them:

| Slots | Use |
| --- | --- |
| First page (0 to 6 in Doom, 0 to 4 in Heretic and Hexen) | Quicksaves. `M_QuickSave` deletes the last slot of the page, renames each file one slot up, and saves the new quicksave in slot 0. Its description is the local date and time (`strftime` `"%x %X"`). |
| Pages 1 to 16 (17 pages in all) | Saves made from the menu. |
| Found by `M_AutoSaveSlot` | Autosaves (`dsda_config_auto_save`), made at the start of each new map. The description is `auto-` and the map lump name. A file whose description matches is overwritten; otherwise the first free slot from the second page on is used. |

`-loadgame <slot>` loads a slot at startup (the argument accepts 0 to 118).

## What a tool can read and write

Only the build that wrote a savegame can be sure to load it: the same source version, compiler, platform and build options.
Another build may read the sections wrongly without noticing, because they carry no lengths or markers (see [Validation on load](#validation-on-load)).
A tool can rely on these parts only:

| Part | Read | Write |
| --- | --- | --- |
| Description (offset 0, 24 bytes) | Text up to the first zero byte. | Any text of up to 23 bytes, then zero bytes up to offset 24. The menu shows it, and `M_AutoSaveSlot` compares it with the autosave name (`auto-` and the map lump name) to find the slot to overwrite. |
| Version (offset 24, int32, host byte order) | 7 for this code (`SaveGameVersion`, `p_saveg.hpp`). | Leave as it is: another value makes the game ask before loading. |
| WAD signature (offset 28, uint64, host byte order) | See `G_Signature` below. | Leave as it is: another value makes the game ask before loading. |
| WAD list (offset 36) | One path per entry of `wadfiles` (the IWAD, `dsda-doom.wad` and the other files, as they were found), each followed by `\n`, then a zero byte. | Can be rewritten (the game only shows it after a failed signature check); the rest of the file then moves. |
| Game context (right after the WAD list) | The first four bytes: complevel, skill (0-based), episode, map. | Not safely. |
| End marker (last byte) | `0xE6`. | Must stay. |

Everything between the context's first bytes and the end marker is build-specific.
A savegame from a 64-bit build is read wrongly by a 32-bit build and the other way round (pointer-sized fields), and so is a file from a machine of the other byte order.

## Layout

All numbers are in host byte order (they are copied with `memcpy`).
Sizes of `int` fields are 4 bytes; sizes of pointer-sized fields (marked *ptr*) are 8 bytes on 64-bit builds and 4 on 32-bit builds.

### Header

Written by `G_DoSaveGame`.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 24 | char[24] | Description (`SaveStringSize`), normally NUL-terminated. The bytes after the NUL are whatever was left in `savedescription`. |
| 24 | 4 | int32 | Savegame version, `SaveGameVersion` (7). |
| 28 | 8 | uint64 | WAD signature, `G_Signature` (see below). |
| 36 | *n* | text | The loaded files: for each entry of `wadfiles`, its path and a `\n`. |
| 36 + *n* | 1 | uint8 | 0, the end of the file list. |

### Sections

`dsda_ArchiveAll` writes these, in this order, right after the header.
`dsda_UnArchiveAll` reads them in the same order (except `P_ThinkerToIndex` and `P_IndexToThinker`, which only renumber thinkers in memory and write nothing).

| # | Writer | Present | Content |
| --- | --- | --- | --- |
| 1 | `dsda_ArchiveContext` (`dsda/save.cpp`) | Always | Game context, see below. |
| 2 | `P_ArchiveACS` | `map_format.acs` | ACS world variables and the ACS store. |
| 3 | `P_ArchivePlayers` | Always | One `player_t` per player in game. |
| 4 | `P_ArchiveWorld` | Always | Sectors, lines, sides, music. |
| 5 | `P_ArchivePolyobjs` | `map_format.polyobjs` | Polyobject positions. |
| 6 | `P_ArchiveThinkers` | Always | Thinkers and the lists that refer to them. |
| 7 | `P_ArchiveScripts` | `map_format.acs` | ACS script states and map variables. |
| 8 | `P_ArchiveSounds` | `map_format.sndseq` | Running sound sequences. |
| 9 | `P_ArchiveAmbientSound` | Heretic | Ambient sound state. |
| 10 | `P_ArchiveMisc` | Partly | Hexen animation, quake and hub data. |
| 11 | `P_ArchiveRNG` | Always | `rng_t rng`, a struct copy. |
| 12 | `P_ArchiveMap` | Always | Automap state and marks. |
| 13 | `SV_StoreHexenMapStats` | Hexen | Kill counts of the hub's maps. Since v0.30.1. |
| 14 | `dsda_ArchiveGameModifiers` | Always | Game modifiers. |
| 15 | `dsda_ArchiveCustomSkill` | Custom skill | The custom skill. Since v0.30.2. |
| 16 | `dsda_ArchiveInternal` | Always | Kill requirement, damage tic, used features. |

The file ends with one byte, `0xE6`, the consistency marker.

#### 1. Game context

Written by `dsda_ArchiveContext`. Offsets are from the start of the section.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 1 | uint8 | `compatibility_level`. |
| 1 | 1 | uint8 | `gameskill` (`G_DoSaveGame` logs it as `gameskill + 1`). |
| 2 | 1 | uint8 | `gameepisode`. |
| 3 | 1 | uint8 | `gamemap`. |
| 4 | 32 | uint8[32] | `playeringame[i]` for each of the `g_maxplayers` players (4, or 8 in Hexen), then zeros up to `FutureMaxPlayers` (32). |
| 36 | 1 | uint8 | `idmusnum`; 255 means none (-1). |
| 37 | 4 | int32 | `musinfo.current_item` (`dsda_ArchiveMusic`); loaded into `music_queue`. |
| 41 | *k* | bytes | Game options, written by `G_WriteOptions`: the MBF block (64 bytes) or, at complevel 21, the MBF21 block (`dsda_WriteOptions21`, 46 bytes). `G_BeginRecording` writes the options of a demo header with the same function, see [demo/](demo/README.md). On load, the size follows the complevel byte at offset 0. |

Then, from 41 + *k*:

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 16 | `leave_data_t` | `leave_data` (struct copy: map, position, `LeaveFlag` flags, angle). |
| 16 | 4 | int32 | `map_colormap`. |
| 20 | 4 | int32 | `leveltime`. |
| 24 | 4 | int32 | `totalleveltimes`. |
| 28 | 4 | int32 | `levels_completed`. |
| 32 | 4 | int32 | `boom_logictic`. |
| 36 | 4 | int32 | `true_logictic`. |

Loading calls `G_InitNew` right after `leave_data`, so the level is loaded fresh before the rest of the file is applied to it.

#### 2. ACS (`P_ArchiveACS`)

`WorldVars` (`MaxAcsWorldVariables`, 64 ints), then `ACSStore` (`MaxAcsStore` + 1 entries of its own struct type), both as raw arrays.

#### 3. Players (`P_ArchivePlayers`)

For each player with `playeringame` set, in player order: one `player_t`, copied as it is.
The pointers to `psprites[].state` are replaced by indices into `states`.
On load, `mo`, `attacker`, `rain1`, `rain2` and `poisoner` are cleared; `mo` is set again when the player's thing is loaded.

#### 4. World (`P_ArchiveWorld`)

Field by field, each at the size of its declared type (sizes checked with Clang on x86-64 Linux).
One record per sector, in sector order:

| Offset | Size | Type | Field |
| --- | --- | --- | --- |
| 0 | 4 | `fixed_t` | `floorheight` |
| 4 | 4 | `fixed_t` | `ceilingheight` |
| 8 | 2 | int16 | `floorpic` |
| 10 | 2 | int16 | `ceilingpic` |
| 12 | 2 | int16 | `lightlevel` |
| 14 | 2 | int16 | `special` |
| 16 | 2 | int16 | `tag` |
| 18 | 4 | `SeqType` (int32) | `seqType` |
| 22 | 4 | `SectorFlag` (uint32) | `flags` |
| 26 | 4 | `fixed_t` | `gravity` |
| 30 | 4 | `damage_t` | `damage` (int16 amount, uint8 leak rate, uint8 interval) |
| 34 | 2 | int16 | `lightlevel_floor` |
| 36 | 2 | int16 | `lightlevel_ceiling` |
| 38 | 4 | `angle_t` | `floor_rotation` |
| 42 | 4 | `angle_t` | `ceiling_rotation` |
| 46 | 16 | `fixed_t`[4] | `floor_xscale`, `floor_yscale`, `ceiling_xscale`, `ceiling_yscale` |
| 62 | 16 | `fixed_t`[4] | `floor_xoffs`, `floor_yoffs`, `ceiling_xoffs`, `ceiling_yoffs` |

Then one record per line, in line order, each followed by a side record for each side the line has (front, then back):

| Offset | Size | Type | Field |
| --- | --- | --- | --- |
| 0 | 4 | `LineFlag` (uint32) | `flags` |
| 4 | 2 | int16 | `special` |
| 6 | 2 | int16 | `id` |
| 8 | 1 | uint8 | `player_activations` |
| 9 | 20 | int32[5] | `special_args` |
| 29 | 4 | `AutomapStyle` (int32) | `automap_style` |
| 33 | 4 | int32 | `health` |
| 37 | 4 | float | `alpha` |

Side record:

| Offset | Size | Type | Field |
| --- | --- | --- | --- |
| 0 | 4 | `fixed_t` | `textureoffset` |
| 4 | 4 | `fixed_t` | `rowoffset` |
| 8 | 2 | int16 | `toptexture` |
| 10 | 2 | int16 | `bottomtexture` |
| 12 | 2 | int16 | `midtexture` |

When `map_format.zdoom` is set, each side record continues with 66 more bytes: `textureoffset_top`, `_mid`, `_bottom`, `rowoffset_top`, `_mid`, `_bottom`, `scalex_top`, `scaley_top`, `scalex_mid`, `scaley_mid`, `scalex_bottom`, `scaley_bottom` (12 `fixed_t`), `lightlevel`, `lightlevel_top`, `_mid`, `_bottom` (4 int32), `flags` (`SideFlag`, uint16).

The section ends with `musinfo.current_item` (int32).

#### 5. Polyobjects (`P_ArchivePolyobjs`)

For each polyobject, for each of its segs: both vertices (`x`, `y`), the seg's `angle`, the line's `slopetype`, `bbox`, `dx`, `dy`, and the seg's entries of `originalPts` and `prevPts`; then the polyobject's `angle` and `startSpot.x`, `startSpot.y`. Each value is written at the size of its type.

#### 6. Thinkers (`P_ArchiveThinkers`)

Pointers between things are saved as numbers: before this section `P_ThinkerToIndex` numbers every thing (mobj thinker) from 1, in thinker-list order, and stores the number in the thinker's `prev` field.
A pointer to a thing is saved as its number, or 0 for none (or for a pointer to something that is not a thing). These numbers are stored in pointer-sized fields.

The section starts with `brain` (`struct brain_s`: two ints, 8 bytes).
Then one record per thinker, in thinker-list order: a one-byte class (`TrueThinkerClass` in `p_saveg.cpp`), then the structure copied as it is.
Inside the copy, pointers are replaced by numbers before writing: sectors by sector index, lines by line index (or -1), `state` by an index into `states`, `player` by player number + 1, and things by their number.

| Class | Name | Structure | Notes |
| --- | --- | --- | --- |
| 0 | `Mobj` | `mobj_t` | `target`, `tracer`, `lastenemy` (and `special1.m`, `special2.m` in Heretic and Hexen) as thing numbers. A thing waiting for deletion is kept, with `index` set to -2. |
| 1 | `Ceiling` | `ceiling_t` | Also ceilings in stasis (on `activeceilings`). |
| 2 | `Door` | `vldoor_t` | |
| 3 | `Floor` | `floormove_t` | |
| 4 | `Plat` | `plat_t` | Also platforms in stasis (on `activeplats`). |
| 5 | `Flash` | `lightflash_t` | |
| 6 | `Strobe` | `strobe_t` | |
| 7 | `Glow` | `glow_t` | |
| 8 | `ZDoomGlow` | `zdoom_glow_t` | |
| 9 | `Elevator` | `elevator_t` | |
| 10 | `ScrollSide` | `scroll_t` | |
| 11 | `ScrollSideControl` | `control_scroll_t` | |
| 12 | `ScrollFloor` | `scroll_t` | |
| 13 | `ScrollFloorControl` | `control_scroll_t` | |
| 14 | `ScrollCeiling` | `scroll_t` | |
| 15 | `ScrollCeilingControl` | `control_scroll_t` | |
| 16 | `ScrollFloorCarry` | `scroll_t` | |
| 17 | `ScrollFloorCarryControl` | `control_scroll_t` | |
| 18 | `ZDoomScrollFloor` | `scroll_t` | |
| 19 | `ZDoomScrollCeiling` | `scroll_t` | |
| 20 | `Thrust` | `scroll_t` | |
| 21 | `Pusher` | `pusher_t` | |
| 22 | `Flicker` | `fireflicker_t` | |
| 23 | `ZDoomFlicker` | `zdoom_flicker_t` | |
| 24 | `Friction` | `friction_t` | |
| 25 | `Light` | `light_t` | |
| 26 | `Phase` | `phase_t` | |
| 27 | `Acs` | `acs_t` | `activator` as a thing number, `line` as a line index. |
| 28 | `Pillar` | `pillar_t` | |
| 29 | `FloorWaggle` | `planeWaggle_t` | |
| 30 | `CeilingWaggle` | `planeWaggle_t` | |
| 31 | `PolyRotate` | `polyevent_t` | |
| 32 | `PolyMove` | `polyevent_t` | |
| 33 | `PolyDoor` | `polydoor_t` | |
| 34 | `Quake` | `quake_t` | `location` as a thing number. |
| 35 | `AmbientSource` | `ambient_source_t` | `mobj` as a thing number. |
| 36 | `Button` | `button_t` | Not a thinker: one record per active switch in `buttonlist`, written after all thinkers. |
| 37 | `End` | none | End of the list. |

After the `End` byte:

| Part | Present | Content |
| --- | --- | --- |
| Polyobject links | `map_format.polyobjs` | For each polyobject thinker, in thinker-list order: int32 count, then that many int32 polyobject numbers whose `specialdata` is this thinker. |
| Sound targets | Always | One thing number (*ptr*) per sector: `soundtarget`. |
| Block links | Always | For each blockmap cell: int32 count, then that many thing numbers (*ptr*), in `bnext` order. |
| Friends, Enemies | Always | For each of the two thinker class lists: int32 count, then that many thing numbers (*ptr*), in list order. |
| Sector thing lists | Always | `dsda_ArchiveMSecNodes` (`dsda/msecnode.cpp`): for each sector, int32 count, then the thing numbers (*ptr*) of its `touching_thinglist`. |

##### Internal flags of a thing

`mobj_t::intflags` (`MobjIntFlag`, `p_mobj.hpp`) is stored as its number. Version 7 (v0.30.0) added four flags and moved `Fake`:

| Flag | Bit in version 6 | Bit in version 7 |
| --- | --- | --- |
| `Falling` | 0 | 0 |
| `Armed` | 1 | 1 |
| `Scrolling` | 2 | 2 |
| `PlayerDamagedBarrel` | 3 | 3 |
| `SpawnedByIcon` | 4 | 4 |
| `SpawnedByDSparil` | - | 5 |
| `DSparilFirstPhase` | - | 6 |
| `Fake` | 5 | 7 |
| `Linedone` | - | 8 |
| `InterpCapture` | - | 9 |

#### 7. Scripts (`P_ArchiveScripts`)

`ACSInfo` (`ACScriptCount` entries) and `MapVars` (`MaxAcsMapVariables`, 32 ints), as raw arrays.

#### 8. Sound sequences (`P_ArchiveSounds`)

int32 `ActiveSequences`, then for each running sequence: int32 sequence, int32 delay tics, int32 volume, int32 offset in the sequence, int32 current sound, uint8 origin (0 = sector, 1 = polyobject), int32 sector or polyobject number.

#### 9. Ambient sound (`P_ArchiveAmbientSound`, Heretic)

`AmbSfxTics`, `AmbSfxVolume`, `AmbSfxPtrIndex` (ints); if the index is not -1, a `size_t` offset of `AmbSfxPtr` in its sequence.

#### 10. Misc (`P_ArchiveMisc`)

| Part | Present | Content |
| --- | --- | --- |
| `AnimDefs` | `map_format.animdefs` | The whole array (`MaxAnimDefs` entries of `animDef_t`). |
| `localQuakeHappening` | `map_format.hexen` | `MaxMaxPlayers` (8) ints. |
| `PlayerClass` | Hexen | The whole array. |
| `NextLightningFlash`, `LightningFlash` | Hexen | Two ints. |
| Map archive | Hexen | `SV_StoreMapArchive`, see [Hexen](#hexen). |

#### 11. RNG (`P_ArchiveRNG`)

`rng_t rng`: the seed of each random class and the two indices (268 bytes on x86-64 Linux with Clang).

#### 12. Automap (`P_ArchiveMap`)

int32 `automap_full`, int32 `markpointnum`, then `x` and `y` of each mark (int32 each).

#### 13. Hub statistics (`SV_StoreHexenMapStats`, Hexen)

`hub_mapstats`: `MaxMaps` (99) entries of `HubMapStats` by map number, as a raw array: int32 visited, then `MaxMaxPlayers` (8) int32 each of kills, kill discounts, items and secrets, then int32 `totalkills` and int32 kill requirement.

v0.30.1 added this section, and the same entry at the end of every [map buffer](#hexen), without a new savegame version.
So a Hexen savegame from v0.30.0 is also version 7, but cannot be loaded: the game stops with "Bad savegame". Other games are not affected.

#### 14. Game modifiers (`dsda_ArchiveGameModifiers`)

Five int32: pistol start, respawn monsters, fast monsters, no monsters, co-op spawns.
On load they are copied back into the configuration (`dsda_pistol_start` and the others) only when `allow_incompatibility` is set; the code comment says this keeps demos from touching the configuration.
`dsda_pistol_start` is left alone when `dsda_always_pistol_start` is on.

#### 15. Custom skill (`dsda_ArchiveCustomSkill`)

The `skill_info_t` of the skill, copied as it is, only if the game is on the last skill (`gameskill` is `num_skills - 1`).
That is the custom skill (5), or, where there is none (a net game, `-solo-net` included, or a demo), the hardest of the game's own (4).
So a game on skill 4 is stored without this section normally and with it in a net game or while recording; the file does not say which.
The three text pointers in it (`must_confirm`, `name`, `pic_name`) belong to the process that wrote the file and are ignored on load.

#### 16. Internal (`dsda_ArchiveInternal`)

int32 `dsda_max_kill_requirement`, int32 `player_damage_last_tic`, then `FEATURE_SLOTS` (16) bytes of used-feature flags.
On load the feature flags are merged into the current ones (`dsda_MergeFeatures`), not replaced.

## Variants

The same writer is used for all games; the sections depend on the game and on `map_format`:

| Game, map format | Extra sections |
| --- | --- |
| Doom, Boom, MBF, MBF21 | None. |
| Heretic | Ambient sound (9). |
| Hexen | ACS (2), polyobjects (5), scripts (7), sound sequences (8), misc (10) with the map archive, hub statistics (13). |
| Doom in Hexen format, UDMF | As set by the map format: `map_format.zdoom` adds the extended side fields; `polyobjs`, `acs`, `sndseq`, `animdefs` and `hexen` add the matching sections. |

### Hexen

Hexen keeps the maps of the current hub (cluster) in memory, so that returning to a map finds it as it was left.
`SV_MapTeleport` saves the current map with `SV_SaveMap` before leaving it for a map of the same cluster, and clears all of them (`SV_Init`) when entering a new cluster.
These buffers are not separate files: the savegame embeds all of them in section 10 (`SV_StoreMapArchive`):

| Size | Type | Meaning |
| --- | --- | --- |
| *ptr* | `size_t` | Buffer size of map 0; 0 if there is none. |
| *size* | bytes | The buffer, if the size is not 0. |
| ... | | The same for maps 1 to 98 (`MaxMaps` = 99 slots, by map number). |

Unlike the rest of the savegame, a map buffer is written field by field (`SV_WriteByte`, `SV_WriteWord`, `SV_WriteLong`, `SV_WriteFlags`: 1, 2, 4 and 8 bytes, host byte order). It is a list of segments, each starting with an int32 marker from `GameArchiveSegment`, which `AssertSegment` checks on load:

| Marker | Segment | Writer | Content |
| --- | --- | --- | --- |
| 102 | `MapHeader` | `SV_SaveMap` | int32 `leveltime`. |
| 103 | `World` | `ArchiveWorld` | Per sector: floor and ceiling height (whole units, 16 bits), floor and ceiling flat, light, special, tag, sequence type (16 bits each). Per line: int32 flags, uint8 special, 5 int32 args, then per side: x and y offset (whole units), top, bottom and middle texture (16 bits each). |
| 104 | `Polyobjs` | `ArchivePolyobjs` | int32 count; per polyobject: tag, angle, start spot x, y (int32). |
| 105 | `Mobjs` | `ArchiveMobjs` | int32 count; per thing except players' things: the fields listed in `StreamOut_mobj_t`. |
| 106 | `Thinkers` | `ArchiveThinkers` | Per thinker: uint8 `ThinkClass`, then the fields listed in its `StreamOut_*` function; a 0 byte ends the list. |
| 107 | `Scripts` | `ArchiveScripts` | Per script: state and wait value (16 bits each); then the map variables (int32). |
| 109 | `Sounds` | `ArchiveSounds` | int32 count; per sequence: seven int32. |
| 110 | `Misc` | `ArchiveMisc` | `localQuakeHappening` for each player (int32). |
| 111 | `End` | `SV_SaveMap` | End of the map, then this map's entry of `hub_mapstats` (section 13). |

101 (`GameHeader`) and 108 (`Players`) are defined but not written.
Thing pointers in a map buffer are archive numbers (`archiveNum`), -1 for none and -2 for a player's thing; on return, pointers to a player's thing are redirected to the first player's new thing.

## Validation on load

`G_DoLoadGame` checks, in order:

| Check | Failure |
| --- | --- |
| The file can be read. | Fatal error "Couldn't read file". |
| The version at offset 24 equals `SaveGameVersion`. | The menu asks "Unrecognised savegame version! Are you sure? (y/n)". |
| The WAD signature at offset 28 equals `G_Signature()`. | The menu shows "Incompatible Savegame!!!", the file list stored in the header ("Wads expected:") and "Are you sure?". |
| The byte after the last section is `0xE6`. | Fatal error "G_DoLoadGame: Bad savegame". |

The question is asked by `M_ForcedLoadGame` (`m_menu.cpp`). Its response handler, `M_VerifyForcedLoadGame`, calls `G_ForcedLoadGame` for any answer other than "no"; that loads the file again with `forced_loadgame` set, and both checks are then skipped.
A load started by a demo's load command, and a load in a net game, are always forced.
If a check fails for a `-loadgame` given on the command line, the game goes to the title screen behind the question.

`G_Signature` is computed once, from the WADs loaded now, starting from `s = 0`:

1. The maps are taken from the last to the first: `MAP30` (or `MAP32` when `haswolflevels` is set) down to `MAP01` in the `Commercial` game mode; otherwise episode 4 (`Retail`), 1 (`Shareware`) or 3 down to 1, and in each episode map 9 down to 1 (`dsda_MapLumpName`).
2. Each map marker is looked up with `W_CheckNumForName` (the last one loaded). A map that is missing, or whose marker has fewer than 10 lumps after it in the merged directory, is skipped.
3. For a map whose marker is lump `n`, the lumps `n + 10` down to `n + 1` are read in that order, and every byte of each is shifted in: `s = (s << 1) + byte`, in unsigned 64-bit arithmetic (`G_UpdateSignature`).
It depends on the map data only, so two WAD sets with the same maps give the same signature.

The sections themselves are not checked: no section has a marker or a length, so a file from another build or with another map is read wrongly.
`P_UnArchiveThinkers` stops with a fatal error for an unknown thinker class, and `P_GetMobj` ("Corrupt savegame") for a thing number out of range.
Hexen map buffers stop with a fatal error when a segment marker does not match or a read passes the end of the buffer.

## What the menu reads

`M_ReadSaveStrings` opens the files of the current page and reads the first 24 bytes: the description.
If the file cannot be opened or read, the slot shows the empty-slot text and cannot be loaded.
Nothing else is read until the save is loaded: no version or signature check happens in the menu.

`M_AutoSaveSlot` lists the files matching `*savegame*.dsg` in the save directory, takes the slot number from the name (`%*[^0-9]%d.dsg`), and compares the description with the autosave name.

## Quirks

- Struct copies make the file depend on the build. Pointer-sized fields (thing numbers, the Hexen map buffer sizes, the Heretic ambient offset) change size between 32-bit and 64-bit builds; padding and field order follow the compiler; numbers are in host byte order.
- Pointers inside copied structures that are not converted (for example the thinker list links) are written as they are, and overwritten on load.
- Only the first 24 of the 32 bytes of `savedescription` (`SaveDescriptionLength`) are stored.
- A `SAVEGAMENAME` patch that removes the word `savegame` from the base name hides the saves from `M_AutoSaveSlot`'s `*savegame*.dsg` pattern, so autosaves no longer find their old slot.
- `NEWFORMATSIG` (`"\xff\xff\xff\xff"`) is still defined in `g_game.cpp`, but nothing writes or reads it.
- `musinfo.current_item` is written twice: in the context section and at the end of the world section.
- A Hexen map buffer is stored with its allocated size (grown in steps of 1024 bytes), not the number of bytes used, so the unused tail of each buffer is written too.
- Hexen map buffers keep only whole-unit sector heights and side offsets, and the line special as one byte (the code notes this with a TODO).
- Loading clears `rain1`, `rain2` and `poisoner` of every player; they are not restored.

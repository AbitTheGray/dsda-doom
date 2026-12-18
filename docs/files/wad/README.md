# WAD files

A WAD file is a container of named data blocks, called lumps: a 12-byte header, the lumps' data, and a directory of 16-byte entries that gives each lump's position, size and name.
The game loads one IWAD, its own `dsda-doom.wad`, autoloaded files and the files given with `-file`, and merges all their directories into one list.
A lump name is looked up in that list; when several files have a lump of the same name, the one loaded last wins.
Lumps between marker lumps such as `S_START` and `S_END` are moved into a namespace of their own (sprites, flats, ...).
Single files with another extension (such as `.lmp`) are loaded as one lump each, and `.zip` files are unpacked to a temporary directory and their WADs loaded from there.

## Names and lookup

Files on disk:

| What | Rule |
| --- | --- |
| WAD or single lump | Decided by the file name only: a name that ends in `.wad`, in any case, and has at least one character before it (`dsda_HasFileExt`, `strcasecmp`) is a WAD; any other name is one lump. The header does not decide it. |
| Extensions on the command line and in autoload directories | Compared in any case: `DoLooseFiles` (`stricmp`), `dsda_Loadfiles` (`dsda_HasFileExt`), and the `*.wad`, `*.lmp`, `*.zip`, `*.deh`, `*.bex` patterns of the autoload directories and unpacked zips (`I_StartMultiGlob` with `GlobFlag::NoCase`). |
| Searching for a named file | `I_FindFileInternal` opens the name exactly as given (`M_FileExists`, `M_OpenFile`), so on a case-sensitive file system the case must match. `-iwad DOOM2` does not find `doom2.wad` there, and the built-in IWAD names (`doom2.wad`, `heretic.wad`, ...) are all lower case, so an IWAD stored as `DOOM2.WAD` is not found without `-iwad DOOM2.WAD`. See [The IWAD](#the-iwad). |
| Recognising IWAD names | Any case, by the end of the path: `AddIWAD` and `D_AddFile` (`strnicmp` on the last characters), `DoLooseFiles` (`FileMatchesIWAD`, `stricmp` on the base name). |
| Autoload directory names | Built from the IWAD's or PWAD's base name as given or found (`GetAutoloadDir`); on a case-sensitive file system the directory name must have the same case. |

Lumps in the merged directory:

| What | Rule |
| --- | --- |
| Name | 1 to 8 bytes, padded with zero bytes. An 8-byte name has no terminating zero. Lookups stop at the first zero byte. |
| Case | Ignored by every lookup through the `W_` name functions (`strncasecmp(..., 8)`, see [Lump names and lookups](#lump-names-and-lookups)). |
| Namespace | A name is found only in its namespace. Lumps between marker lumps are in the sprite, flat, colormap, `B_` or `HI_` namespace and are not found by a plain `W_CheckNumForName` (see [Namespaces and marker lumps](#namespaces-and-marker-lumps)). |
| Duplicates | The lump that comes last in the merged directory wins: a later file overrides an earlier one, and within one file the later lump wins. A few lumps (`DEHACKED`, for example) are read from every file. |
| Map lumps | Found by position after the map's marker lump, not by name; see [maps/README.md](maps/README.md#name-and-lookup). |

Places that compare names **case-sensitively** (`strncmp`, `strcmp`, `memcmp`, `sscanf`), so that a lower-case name does not match:

| Code | Names |
| --- | --- |
| `W_AddFile`, `CheckIWAD` | The header's `IWAD` or `PWAD` (a lower-case `pwad` stops the game). |
| `CheckIWAD` | The IWAD's map lumps (`ExMy`, `MAPxx`), `DMENUPIC`, `TITLEPIC`, `HACX...`, `FREEDM...`. |
| `IsMarker` | The first character of a doubled marker (`SS_START`, `FF_END`, ...). |
| `W_GetAnimatedOrSwitchesLump` | The IWAD's `SWITCHES` or `ANIMATED` lump, when the one found is in `dsda-doom.wad`. |
| `DemoEx_LumpForName` | The lumps of a demo footer (`FEATURES`, `PORTNAME`, `CMDLINE`). |
| `dsda_CreateWadStats` (`dsda/wad_stats.cpp`) | The map name before a `THINGS` or `TEXTMAP` lump, read with `sscanf("MAP%d")` or `sscanf("E%dM%d")`. |

All these compare with upper-case literals, so a writer that stores every lump name in upper case matches both kinds of comparison.

## Read by / written by

| Code | What it does |
| --- | --- |
| `w_wad.cpp`: `W_AddFile` | Opens one file, reads the header and directory (or makes one entry for a single-lump file) and appends the entries to `lumpinfo`. |
| `w_wad.cpp`: `W_Init` | Calls `W_AddFile` for every file in `wadfiles`, moves marked lumps into namespaces (`W_CoalesceMarkedResource`), builds the hash table (`W_HashLumps`) and sets up the lump cache. |
| `w_wad.cpp`: `W_FindNumFromName2`, `W_CheckNumForName`, `W_GetNumForName`, `W_ListNumFromName` | Name lookups. |
| `w_mmap.cpp` or `w_memcache.cpp`: `W_LumpByNum`; `w_wad.cpp`: `W_ReadLump`, `W_ReadLumpToString` | Read a lump's data. The build uses `w_mmap.cpp` where `mmap` or `CreateFileMapping` exists (`prboom2/src/CMakeLists.txt`), otherwise `w_memcache.cpp`. |
| `d_main.cpp`: `D_AddFile` | Adds a file name and its source kind to `wadfiles`. |
| `d_main.cpp`: `CheckIWAD`, `AddIWAD`, `FindIWADFile`, `IdentifyVersion` | Find the IWAD and tell the game from its directory. |
| `d_main.cpp`: `dsda_Loadfiles`, `D_AutoloadIWadDir`, `D_AutoloadPWadDir`, `LoadWADsAtPath`, `D_AddZip` | `-file`, autoload directories and zips. |
| `dsda/zipfile.cpp`: `dsda_UnzipFile` | Unpacks a zip to a temporary directory. |
| `wadtbl.cpp`: `AddPWADTableLump`, `ReadPWADTable`; `dsda/exdemo.cpp` | Write and read the small PWAD appended to a demo. This is the only WAD data the game writes. |

## Layout

All numbers are little-endian 32-bit signed integers (`int` in `wadinfo_t` and `filelump_t`, `w_wad.hpp`, passed through `LittleLong`).
Sizes and offsets below were checked with `static_assert` against the structures.

### Header (`wadinfo_t`, 12 bytes, at offset 0)

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | `char[4]` | `identification`: `IWAD` or `PWAD`, no terminating zero. |
| 4 | 4 | `int32` | `numlumps`: number of directory entries. |
| 8 | 4 | `int32` | `infotableofs`: file offset of the directory. |

### Directory entry (`filelump_t`, 16 bytes, `numlumps` of them at `infotableofs`)

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | `int32` | `filepos`: file offset of the lump's data. |
| 4 | 4 | `int32` | `size`: size of the lump's data in bytes. |
| 8 | 8 | `char[8]` | `name`: the lump name, padded with zero bytes. An 8-character name has no terminating zero. |

The code does not require any order: it seeks to `infotableofs` for the directory and to each `filepos` for the data.
Lumps may have size 0 (markers, map header lumps such as `MAP01`).

Example, `spec/support/wads/analysis_test.wad` (2,846 bytes): header `PWAD`, 11 lumps, directory at 2,670 (2,670 + 11 × 16 = 2,846, the end of the file).

| # | `filepos` | `size` | `name` |
| --- | --- | --- | --- |
| 0 | 12 | 0 | `MAP01` |
| 1 | 12 | 190 | `THINGS` |
| 2 | 202 | 350 | `LINEDEFS` |
| ... | | | |
| 10 | 2442 | 228 | `BLOCKMAP` |

### Lump names and lookups

- A name is at most 8 characters. Lookups compare with `strncasecmp(..., 8)` (`W_FindNumFromName2`): case is ignored, and the comparison stops at the first zero byte or after 8 characters. Bytes after a zero in the directory name are ignored.
- A lookup name longer than 8 characters matches on its first 8 characters. The `std::string_view` overloads in `w_wad.hpp` cut the name to 8 characters on purpose (`W_TerminatedLumpName`), so they find what the `const char*` versions find.
- Names are stored as read; nothing converts them to upper case or checks their characters. Only single-lump files get an upper-case name (see below).
- Every lookup is in one namespace. `W_CheckNumForName` uses the global namespace; `W_CheckNumForName2` takes one (see [Namespaces and marker lumps](#namespaces-and-marker-lumps)).
- The hash table (`W_HashLumps`) chains the lumps of each bucket so that the last lump of a name comes first. `W_CheckNumForName` therefore returns the **last** lump of that name in the merged directory: a later file overrides an earlier one. `W_FindNumFromName` walks on to older lumps of the same name; `W_ListNumFromName` returns them oldest first (used to load every `DEHACKED` lump, not only the last).
- The hash function, `W_LumpNameHash`, differs from upstream's but finds the same lumps; see [Lump and texture names use a plain hash](../../../Compatibility.md#lump-and-texture-names-use-a-plain-hash).
- `W_GetNumForName` stops the game when the name is not found; `W_CheckNumForName` returns `LUMP_NOT_FOUND` (-1).

Some lookups prefer a particular file:

| Function | Rule |
| --- | --- |
| `W_GetAnimatedOrSwitchesLump` | If the lump found is in `dsda-doom.wad`, use the first lump of that name in the IWAD instead, if the IWAD has one (name compared with `strncmp`, case-sensitive). Called for `SWITCHES` (`p_switch.cpp`) and `ANIMATED` (`p_spec.cpp`). |
| `W_CheckNumForNameInternal` | Only lumps marked as coming from `dsda-doom.wad` (`LumpFlag::PrBoom`); the oldest one. Used for crosshairs (`hu_stuff.cpp`). |
| `W_PWADLumpNameExists`, `W_PWADLumpNameExists2`, `W_PWADMapsExist` | Whether the lump that wins comes from a PWAD (`WadSource::Pwad`, `PwadAutoLoad`; the `2` variants also accept `AutoLoad`). These decide by how the file was added, not by its header. |

### Namespaces and marker lumps

After all files are added, `W_Init` calls `W_CoalesceMarkedResource` five times, in this order:

| Start marker | End marker | Namespace (`LumpNamespace`) | Used for |
| --- | --- | --- | --- |
| `S_START` | `S_END` | `Sprites` | Sprites. |
| `F_START` | `F_END` | `Flats` | Flats. |
| `C_START` | `C_END` | `Colormaps` | Extra colormaps (`r_data.cpp`). |
| `B_START` | `B_END` | `Prboom` | Lumps of `dsda-doom.wad` such as `SINETABL`, `BFGBEX`, shaders. |
| `HI_START` | `HI_END` | `Hires` | No lookup in this namespace was found in the code. |

Each pass works on the whole merged directory, not file by file:

1. Markers are found by `IsMarker`. The plain name (`S_START`) is compared ignoring case (`strncasecmp(..., 8)`), so `s_start` is accepted. For a marker whose second character is `_`, a name with the first character doubled is accepted too: `SS_START`, `FF_END`, `CC_START`, `BB_END`. In that doubled form the **first** character must equal the marker's exactly (`*name == *marker`, so upper case), and the rest is compared ignoring case from the second character on: `Ss_START` and `Ss_start` are accepted, `sS_START` and `ss_start` are not. `HHI_START` is not accepted.
2. Every lump after a start marker and before the next end marker, from any file, is moved to a list of marked lumps and tagged with the namespace. Other lumps keep their order and stay in the global namespace.
3. All start and end markers of the pair are removed. One new start marker (the plain name, such as `S_START`, size 0) is put before the marked lumps, and the marked lumps are appended after all unmarked lumps. If any end marker was seen, one new end marker follows them.
4. In the sprite pass, lumps of 8 bytes or less between the markers are dropped from the directory.

A pair that never appears gets **no** block: the new start marker is created only when the first start marker is met, and the new end marker only when an end marker was met. With no `HI_START` and no `HI_END` in any file, the directory has neither marker.
An end marker with no start marker before it is still removed and replaced by one new end marker at the end of the directory, with no start marker and no block lumps before it.

Afterwards the directory is: all global lumps, then the sprite block, flat block, colormap block, `B_` block and `HI_` block, each between its two markers; a block whose markers never appeared is missing.
Within each block the lumps keep their file order, so a later file still wins a lookup.
`r_data.cpp` finds the blocks with `W_GetNumForName("F_START")` and friends; the marker lumps themselves are in the global namespace.
Any other lump between the markers, whatever its name or size, is moved into the block like the rest (except the small sprite lumps above).

Checked against `dsda-doom.wad` plus `analysis_test.wad` with a Python port of `IsMarker` and `W_CoalesceMarkedResource`: the engine WAD's `SS_START`/`SS_END` and `FF_START`/`FF_END` become one `S_START`...`S_END` and one `F_START`...`F_END` block; 83 sprite lumps, 21 `B_` lumps; `MAP01` stays global.

The `Demos` namespace is given to lumps of files added as `WadSource::Lmp`, and `LoadDemo` (`g_game.cpp`) looks a demo name up there before the global namespace. No code adds a file as `WadSource::Lmp`, so this namespace is always empty.

## Variants

### IWAD and PWAD

`W_AddFile` accepts either identification and treats both the same.
What makes a file the IWAD is how it was added (`WadSource::Iwad`), not its header.
`CheckIWAD` only warns (`CheckIWAD: IWAD tag ... not present`) when the IWAD's header says `PWAD`.

`D_AddFile` keeps one IWAD: adding a new one marks earlier IWAD entries `WadSource::Skip`, and `W_AddFile` skips them.

`CheckIWAD` reads the IWAD's directory and tells the game from its lump names (names compared case-sensitively):

| Rule | Result |
| --- | --- |
| A name with `E` first, `M` third and at most 4 characters; second character `4` / `3` or `2` / `1` | Counted for Retail / Registered / Shareware. The fourth character is not looked at. |
| A name starting `MAP` with at most 5 characters | Counted for Commercial; `MAP31` and `MAP32` count as secret levels. |
| At least 30 `MAP??`, or at least 20 and a name starting `HACX` | `GameMode::Commercial`; Wolfenstein levels present if both secret levels are. |
| Otherwise 9 or more `E4M?` / 18 or more `E2M?`+`E3M?` / 9 or more `E1M?` | Retail / Registered / Shareware. |
| None of these | `GameMode::Indetermined`, warning "Unknown Game Version". |
| `DMENUPIC` present and no `TITLEPIC` larger than 68,168 bytes | BFG Edition. |
| A name starting `FREEDM` | FreeDM. |

`AddIWAD` then refines the game from the end of the file's path, in any case (`strnicmp` on the last characters, so `myhexen.wad` counts as `hexen.wad`): `heretic.wad` and `heretic1.wad` select Heretic (`heretic1.wad` also Shareware), `hexen.wad` selects Hexen and sets `GameMode::Commercial`; `chex.wad`, `chex3v.wad`, `rekkrsa.wad`, `freedoom1.wad` (Doom 1 modes), `doom2f.wad` (French), `tnt.wad`, `plutonia.wad`, `chex3d2.wad`, `hacx.wad`, `freedoom2.wad` and `freedm.wad` (Commercial mode) select a mission.
`D_AddFile` sets the No Rest for the Living mission for any file whose name ends in `nerve.wad` (any case).
For Hexen, after `W_Init`, a missing `MAP05` (shareware) or `CLUS1MSG` (version 1.0) stops the game.

### Single-lump files

`W_AddFile` treats a file whose name does not end in `.wad` (any case) as one lump: position 0, size the file's length.
This holds for any extension, and even a WAD renamed to `.lmp` is loaded as one lump.
`-file` and the autoload directories only pass `.wad` and `.lmp` files to it.

The lump name comes from `ExtractFileBase`:

1. Take the part after the last `/`, `\` or `:`.
2. Stop at the first `.`: `my.demo.lmp` gives `MY`.
3. Keep at most 8 characters and convert them to upper case: `verylongname.lmp` gives `VERYLONG`.

A `.lmp` file that cannot be opened is skipped without a message; any other file that cannot be opened stops the game.

Checked against `dsda-doom.wad`: every lump built from `prboom2/data/lumps/*.lmp` has the upper-cased file name and the file's bytes.

### `dsda-doom.wad`

The engine's own WAD (`WAD_DATA` in `prboom2/CMakeLists.txt`) is found with `I_RequireFile` (`m_misc.cpp`) and added as `WadSource::PortWad`.
`W_AddFile` marks its lumps `LumpFlag::PrBoom` when the file name ends in `dsda-doom.wad` (any case).
It is a PWAD built by `rdatawad` (`prboom2/data`): global lumps (`SWITCHES`, `ANIMATED`, `SNDFONT`, `DSDAHUD`, ...), then `C_START`/`C_END`, `B_START`/`B_END`, sounds, graphics, `FF_START`/`FF_END` and `SS_START`/`SS_END`, with the directory at the end of the file.

### Zip files

A `.zip` given with `-file` (or as a loose file), or found in an autoload directory, is handled by `D_AddZip`.
libzip reads the zip format itself.
It does not support the old PKZIP methods Shrink and Implode; see [Old PKZIP compression methods in zip loading](../../../TODO.md#old-pkzip-compression-methods-in-zip-loading).

1. `dsda_UnzipFile` makes the directory `<temp>/<n>-<zip name>`: `<temp>` is `/tmp` on POSIX and the user's temporary directory on Windows (`I_GetTempDir`), `<n>` counts the zips unpacked in this run. An existing directory of that name is emptied first.
2. Every member is written into that one directory under its base name only: paths inside the zip are dropped, so a member overwrites an earlier one with the same base name. Directory entries are skipped.
3. `LoadWADsAtPath` adds the directory's `*.wad` and `*.lmp` files (sorted by name, ignoring case) with the zip's source kind.
4. `*.deh` and `*.bex` files are queued as DEHACKED files (only in the main pass, see [Loading order](#loading-order)). Other members (text files, nested zips) are unpacked but not used.
5. `dsda_CleanZipTempDirs` (called at exit from `SDL/i_main.cpp`) deletes the directories.

When the IWAD is not given with `-iwad`, zips from `-file` are unpacked in the first pass, and the main pass reuses those directories (`D_AddUnzippedFile`, `dsda_ReadUnzippedFile`), which only rebuilds the same path from a counter of its own.

### The demo footer (`wadtbl`)

`wadtbl.hpp` builds a PWAD in memory (`wadtbl_t`: a header, a growing directory and a growing data block).
Its only user is `dsda/exdemo.cpp`, which appends it to a recorded demo after the demo's end marker (`dsda_WriteExDemoFooter`) and reads it back on playback (`dsda_LoadExDemo`).
The lumps it holds (`FEATURES`, `PORTNAME`, `CMDLINE`) are described in [../demo/README.md](../demo/README.md).

Layout as `DemoEx_WritePWADTable` writes it; offsets are from the start of the footer, not of the demo file:

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 12 | `wadinfo_t` | `PWAD`, number of lumps, offset of the directory (12 + size of the data). |
| 12 | varies | bytes | The data of all lumps, in the order added, with unnamed bytes between them. |
| directory offset | 16 × number of lumps | `filelump_t[]` | One entry per named lump; `filepos` is an offset from the start of the footer. |

- `InitPWADTable` starts with the directory offset at 12. `AddPWADTableLump` with a name adds a directory entry whose `filepos` is the current directory offset; with data it appends the data and moves the directory offset on by its size.
- With a `nullptr` name it appends data with no directory entry: `dsda_WriteExDemoFooter` writes `\n` this way, two before the first lump and one after each lump, so the footer reads as text in an editor.
- The numbers are written as they are in memory, without `LittleLong`.
- On playback, `PartitionDemo` searches for the first `PWAD` after the end marker; `ReadPWADTable` accepts `IWAD` or `PWAD`, checks that the directory fits in the footer (`infotableofs` + 16 × number of lumps, computed unsigned), and for each entry that `filepos` is not negative, `filepos` is not past the directory, and `filepos` + `size` is not past the directory. A negative `size` or `infotableofs` is not rejected. A footer that fails is reported as "demo footer is corrupted" and ignored; the demo still plays.

Checked against `spec/support/lmps/reality.lmp` (footer written by PrBoom-Plus 2.5.1.4, as its `PORTNAME` lump says): `PWAD`, 3 lumps (`VERSION`, `PORTNAME`, `CMDLINE`), directory at 82, data starting with `\n\n` at offset 12, every lump inside the footer.
That older footer has a `VERSION` lump where this code writes `FEATURES`.

### `wadlink` and `idlink`

The comments above `W_AddFile` and `W_Init` call `.wad` files "wadlink files" and "idlink files with multiple lumps".
Both words only mean a file with a directory of many lumps, as opposed to a single-lump file; nothing in the code has these names.

## Loading

### Loading order

`wadfiles` is filled in this order (`D_DoomMainSetup`), and this is the order in which later files override earlier ones:

| # | Files | `WadSource` |
| --- | --- | --- |
| 1 | The IWAD (`IdentifyVersion`, `AddIWAD`) | `Iwad` |
| 2 | `dsda-doom.wad` | `PortWad` |
| 3 | Files named in the `CMDLINE` lump of a demo footer, when neither `-iwad` nor `-file` was given (`HandlePlayback`): its IWAD is added here and replaces entry 1; its PWADs join the `-file` list | `Iwad`, `Pwad` |
| 4 | Autoload: `all-all`, then the game's directory, then the IWAD's directory (`D_AutoloadIWadDir`) | `AutoLoad` |
| 5 | `-file` and loose files, in command-line order (`dsda_Loadfiles`) | `Pwad` |
| 6 | Autoload directory of each PWAD (`D_AutoloadPWadDir`) | `PwadAutoLoad` |

`-noautoload` turns off 4 and 6.

When `-iwad` is not given, `IdentifyVersion` first runs a separate pass to choose the IWAD: it adds only the `-file` files and their PWAD autoload directories, runs `W_Init`, reads the `IWAD` key of a `GAMEINFO` lump (`dsda/gameinfo.cpp`), or, without one, looks for a lump named `E0M0`...`E9M9`, which selects the episode IWAD list.
It then clears the directory (`dsda_ResetInitLumpCache`) and the main pass above starts.
In the first pass an empty directory is not an error (`W_Init` returns quietly) and DEHACKED files from zips are not queued.

### The IWAD

`FindIWADFile` chooses the IWAD name:

1. `-iwad <name>`.
2. Otherwise `heretic.wad` for `-heretic` or an executable name ending in `-heretic`, `hexen.wad` likewise.
3. Otherwise the IWAD named by `GAMEINFO`, or the first found of the episode IWAD list if the first pass found `ExMy` maps.
4. Otherwise the first found of `standard_iwads` (`d_main.cpp`): `doom2f.wad`, `doom2.wad`, `plutonia.wad`, `tnt.wad`, `doom.wad`, `doom1.wad`, `doomu.wad`, `freedoom2.wad`, `freedoom1.wad`, `freedm.wad`, `chex.wad`, `chex3v.wad`, `chex3d2.wad`, `hacx.wad`, `rekkrsa.wad`, `bfgdoom2.wad`, `bfgdoom.wad`, `heretic.wad`, `hexen.wad`, `heretic1.wad`.

A loose `.wad` on the command line whose base name is one of `standard_iwads` (ignoring case) becomes `-iwad` instead of `-file` (`DoLooseFiles`).
No IWAD found stops the game ("IdentifyVersion: IWAD not found").

Names are searched by `I_FindFileInternal` (`SDL/i_system.cpp`). In each directory it tries the name as given, then with `.wad` appended. The directories, in order: the executable's directory; the configuration directory (not on Windows); the current directory (an absolute path works here); `$DOOMWADDIR`; the build-time `DOOMWADDIR`; the build-time path of `dsda-doom.wad`; SDL's base path and its `../share/games/doom`; `$HOME/doom`; `$HOME`; the XDG data home's `games/doom` (not on Windows); each `$XDG_DATA_DIRS` entry with `games/doom`, then with `doom` (not on Windows); each `$DOOMWADPATH` entry.

### `-file` and loose files

`DoLooseFiles` turns command-line arguments before the first switch into switches by extension: `.wad`, `.zip` and everything else go to `-file`, `.lmp` to `-playdemo`, `.deh` and `.bex` to `-deh`.

`dsda_Loadfiles` handles each `-file` name:

| Name | What happens |
| --- | --- |
| No extension | Searched with `.wad`, `.lmp`, `.zip`, `.deh`, `.bex` in turn (`I_RequireAnyFile`); handled by the extension found. |
| `.wad`, `.lmp` | Searched (`I_RequireWad`) and added with `D_AddFile` as `WadSource::Pwad`. A `.lmp` is a single lump. |
| `.zip` | Unpacked, see [Zip files](#zip-files). |
| `.deh`, `.bex` | Passed on to `-deh`. |
| Any other extension | Stops the game: `File type "..." is not supported`. |

`D_AddFile` appends `.wad` to a name whose last path component has no extension (`AddDefaultExtension`).

"No extension" in the table means that `dsda_FileExtension` finds no `.` anywhere in the name, path included: it returns the text after the last `.`, even when that `.` is in a directory name. So `-file ../wads/scythe` has the "extension" `/wads/scythe` and stops the game (`File type ... is not supported`); `-file scythe` or `-file ../wads/scythe.wad` work.

### Autoload directories

The directories are under `<configuration directory>/autoload/` (`GetAutoloadDir`):

| Directory | Loaded for |
| --- | --- |
| `all-all` | Every game. |
| `doom-all`, `heretic-all`, `hexen-all`, `chex-all`, `freedoom-all` | That game. Other total conversions (HACX, REKKR) have none. |
| The IWAD's file name as found on disk, e.g. `DOOM2.WAD` | That IWAD. |
| A PWAD's file name, e.g. `scythe.wad` | Every file added as `WadSource::Pwad`: given with `-file`, unpacked from a zip given with `-file`, or named in a demo footer. Not created by the game. |

From each directory the `*.wad` and `*.lmp` files are added first, then the `*.zip` files, each group sorted by name ignoring case.
A matching file that cannot be read is skipped with a warning; see [Unreadable autoload files are skipped](../../../Compatibility.md#unreadable-autoload-files-are-skipped).
`*.deh` and `*.bex` files in these directories are loaded as DEHACKED files later; see [definitions/README.md](definitions/README.md).

## Limits and validation

| Check | Code | Result |
| --- | --- | --- |
| File cannot be opened | `W_AddFile` | Stops the game, except for `.lmp` files, which are skipped. |
| Identification not `IWAD` or `PWAD` (compared case-sensitively, `strncmp`) | `W_AddFile` | Stops the game. |
| Header or directory shorter than stated | `W_AddFile`, `I_Read` | Stops the game (`I_Read: read failed: EOF`). |
| `numlumps` or `infotableofs` negative or too large | `W_AddFile` | Not checked. |
| A lump's `filepos` and `size` outside the file | `W_AddFile`, `W_LumpByNum` | Not checked. With `w_memcache.cpp` the read stops the game at end of file; with `w_mmap.cpp` the pointer points outside the mapped file. |
| No lumps at all | `W_Init` | Stops the game (main pass only). |
| Lump number too large (`W_LumpLength`) or out of range (`W_GetLumpInfoByNum`) | `w_wad.cpp` | Stops the game. |
| Lump name not found | `W_GetNumForName` | Stops the game. |
| IWAD not readable, or its directory cannot be read | `CheckIWAD` | Stops the game. |
| Sprite lumps of 8 bytes or less | `W_CoalesceMarkedResource` | Dropped. |
| 1,000,000,000 bytes or more unpacked from one zip | `dsda_WriteContentToFile` | Stops the game. |
| Zip cannot be opened, a member cannot be read or written | `dsda/zipfile.cpp` | Stops the game. |
| Lump name longer than 8 characters for the demo footer | `AddPWADTableLump` | Stops the game. |
| Demo footer does not fit its own directory | `ReadPWADTable` | Error message; the footer is ignored. |

There is no limit on the number of files or lumps other than memory (`wadfiles` and `lumpinfo` grow with `Z_Realloc`).

## Writing a WAD the game accepts

Required:

1. A file name ending in `.wad` (any case). With any other extension the file is read as one lump.
2. The 12-byte header with `IWAD` or `PWAD` in upper case. Use `PWAD` for an add-on: whether the file is the IWAD depends on how it is loaded, not on the tag (`CheckIWAD` only warns about a `PWAD` tag).
3. `numlumps` directory entries of 16 bytes at `infotableofs`, entirely inside the file.
4. Every lump's `filepos` and `size` inside the file. The game does not check this, and a lump outside the file either stops the game or reads memory outside the mapped file (see [Limits and validation](#limits-and-validation)).

Recommended, because the code depends on it:

- Lump names in upper case, padded to 8 bytes with zero bytes (see [Names and lookup](#names-and-lookup) for the case-sensitive comparisons).
- Each map's lumps right after its marker lump, in the order of [maps/README.md](maps/README.md#the-lumps-after-the-marker), in the same file.
- Sprites between `S_START` and `S_END`, flats between `F_START` and `F_END` (or the doubled forms), each start marker closed by its end marker in the same file, since an open block takes in the lumps of later files.
- Sprite lumps larger than 8 bytes; those of 8 bytes or less are dropped.

Free:

- The order of the header, the lump data and the directory in the file; gaps and unused bytes between lumps.
- The order of lumps in the directory, apart from map lumps and marker blocks.
- Lumps of size 0 (markers, map markers).

## Quirks

- Whether a file is a WAD or a single lump depends only on its extension, and whether it is the IWAD or a PWAD only on how it was added; the header's `IWAD`/`PWAD` tag is checked but not used.
- Markers act on the merged directory. A start marker without an end marker in one PWAD pulls every later lump, from all later files, into its namespace until an end marker appears.
- The doubled-marker form is recognised only with an upper-case first character: `ss_start` is not a marker, while `s_start` is.
- When a demo footer names the IWAD, that IWAD is added after `dsda-doom.wad`, so for global lumps the IWAD wins over `dsda-doom.wad` instead of the other way round.
- `W_AddFile` recognises `dsda-doom.wad` ignoring case; `W_LumpNumInPortWad` (used by `W_GetAnimatedOrSwitchesLump`) compares the name case-sensitively and does not check the source kind.
- `CheckIWAD`, `W_GetAnimatedOrSwitchesLump` and the demo footer reader (`DemoEx_LumpForName`) compare names case-sensitively, unlike the lookups in the merged directory.

## Related pages

- [maps/README.md](maps/README.md): map lumps.
- [graphics/README.md](graphics/README.md): graphics, palettes, flats and sprites (the lumps in the `F_` and `S_` blocks).
- [sound/README.md](sound/README.md): sound and music lumps.
- [definitions/README.md](definitions/README.md): `DEHACKED`, `GAMEINFO`, `MAPINFO`, `DSDAHUD` and other definition lumps.
- [../demo/README.md](../demo/README.md): demos, the `DEMO1`...`DEMO4` lumps and the demo footer's lumps.
- [../../dsda_demo_format.md](../../dsda_demo_format.md): the dsda-doom demo header.

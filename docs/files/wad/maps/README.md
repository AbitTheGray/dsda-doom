# Maps

A map (level) is not one lump but a run of lumps in a WAD file: a marker lump named after the map, followed by the lumps that describe it.
dsda-doom reads three map formats: the Doom format, the Hexen format (Doom's lumps with larger `THINGS` and `LINEDEFS` records plus a `BEHAVIOR` lump) and UDMF (a text `TEXTMAP` lump).
This page says how the game finds a map's lumps and decides its format; each lump has a page of its own (see the [index](#pages)).

Read by: `P_SetupLevel`, `P_CheckLevelWadStructure`, `P_UpdateMapLoader`, `P_CheckForUDMF`, `P_UpdateLevelComponents`, `P_UpdateUDMFLevelComponents`, `P_VerifyLevelComponents`, `P_CheckForBehavior`, `P_UpdateMapFormat`, `P_GetNodesVersion` (all `p_setup.cpp`); `dsda_ApplyUDMF`, `dsda_ApplyZDoomMapFormat`, `dsda_ApplyBinaryMapFormat` (`dsda/map_format.cpp`).

For the WAD container itself (header, directory, how later files override earlier ones) see [../README.md](../README.md).

## Name and lookup

| What | Rule |
| --- | --- |
| Marker | Found by name (below), case ignored, in the global namespace; the last one loaded wins. |
| Binary map lumps (`THINGS` ... `BEHAVIOR`) | Found by position after the marker; their names are not compared, except `BEHAVIOR` (case ignored). `LINEDEFS` to `SECTORS` must be in the marker's file. |
| UDMF lumps | `TEXTMAP` by position (+1) and name; `ZNODES`, `BLOCKMAP`, `REJECT`, `ENDMAP` by name after it. All names compared with `strncasecmp(..., 8)` (case ignored). |
| Position | The position in the merged lump directory after `W_CoalesceMarkedResource` has moved the lumps between marker pairs (`S_START`, `F_START`, ...) to the end. Only global lumps keep their place, so a map's lumps must not sit between such markers. Within one file the merged order is the file's directory order. |
| Replacing a map | A PWAD must hold the whole map: the marker found decides the file, and the lumps after it must come from that file. A `THINGS` lump without a marker changes no map. |

Two other places find maps by the **name** of the lump after the marker, not by position:

- `W_PWADMapsExist` (`w_wad.cpp`): a PWAD "has maps" if the winning `THINGS` or `TEXTMAP` lump comes from a PWAD or an autoload file. This decides whether the IWAD's demo loop and help screens are replaced (`dsda_SimpleDemoLoop`, `d_main.cpp`; `M_DrawReadThis2`, `m_menu.cpp`) and, with `show_endoom` set to 2, whether `ENDOOM` is shown (`dsda/endoom.cpp`).
- `dsda_CreateWadStats` (`dsda/wad_stats.cpp`): walking the directory from the end, every lump named `THINGS` or `TEXTMAP` (case ignored) from the IWAD or a PWAD (`WadSource::Pwad`, not autoload files) makes the lump before it a map, once per name. Once a PWAD map has been seen the walk stops at the first IWAD lump, so IWAD maps count only when no PWAD has maps. The map's name is then read case-sensitively with `sscanf("MAP%d")` or `sscanf("E%dM%d")`.

A map whose lump at +1 is not named `THINGS` loads, but these two do not see it.

## Finding the marker lump

`P_SetupLevel` builds the marker name with `dsda_MapLumpName` (`dsda/mapinfo.cpp`).
That function first asks Hexen `MAPINFO` (`dsda_HexenMapLumpName`) and `UMAPINFO` (`dsda_UMapLumpName`), but both always answer "no name", so the name always comes from `VANILLA_MAP_LUMP_NAME` (`doomstat.cpp`):

| Condition | Name | Examples |
| --- | --- | --- |
| `gamemode == GameMode::Commercial` (Doom II-style IWADs; `AddIWAD` also sets it for Hexen) or `map_format.map99` (set only in `hexen_map_format`) | `MAP%02d`: `MAP` and the map number, at least two digits | `MAP01`, `MAP32`, `MAP100` |
| otherwise (Doom 1-style IWADs, Heretic) | `E%dM%d`: episode and map number, no padding | `E1M1`, `E5M9`, `E1M10` |

`map_format` here is the format in effect before this map is examined: the one set at start-up (`dsda_ApplyBinaryMapFormat`, `d_main.cpp`), then the previous map's.
So a map named anything else (`START`, `MAP1`, `E01M01`) is never loaded, whatever `MAPINFO` or `UMAPINFO` say.
`UMAPINFO` rejects map names that do not have these forms (`G_ValidateMapName`, `g_game.cpp`).

It looks the name up with `W_GetNumForName`, so:

- the search is in the global lump namespace, case is ignored, and the lump loaded last wins (a PWAD's map replaces the IWAD's);
- a missing marker is fatal (`W_GetNumForName: ... not found`).
  A new game (`G_InitNew`, `g_game.cpp`) first clamps the episode and map numbers into the game's usual range when the marker does not exist (for example map 1 to 99 in the Hexen format, episode at most 3 or 4 in Doom), so a `-warp` to a missing map can start another map instead.

The marker's own content is not read by the loader; it is usually empty (size 0).
It is hashed, though: see [Level checksum](#level-checksum).

## The lumps after the marker

### Doom and Hexen formats: by position

A binary map's lumps are found **by position**, not by name.
`P_UpdateLevelComponents` takes the marker's lump number and adds the offsets of the `MapLump` enum (`doomdata.hpp`):

| Offset | `MapLump` | Lump | Page |
| --- | --- | --- | --- |
| +0 | `Label` | the marker (`ExMy`, `MAPxx`, ...) | this page |
| +1 | `Things` | `THINGS` | [things.md](things.md) |
| +2 | `Linedefs` | `LINEDEFS` | [linedefs.md](linedefs.md) |
| +3 | `Sidedefs` | `SIDEDEFS` | [sidedefs.md](sidedefs.md) |
| +4 | `Vertexes` | `VERTEXES` | [vertexes.md](vertexes.md) |
| +5 | `Segs` | `SEGS` | [segs.md](segs.md) |
| +6 | `Ssectors` | `SSECTORS` | [ssectors.md](ssectors.md) |
| +7 | `Nodes` | `NODES` | [nodes.md](nodes.md) |
| +8 | `Sectors` | `SECTORS` | [sectors.md](sectors.md) |
| +9 | `Reject` | `REJECT` | [reject.md](reject.md) |
| +10 | `Blockmap` | `BLOCKMAP` | [blockmap.md](blockmap.md) |
| +11 | `Behavior` | `BEHAVIOR` (Hexen format only) | [behavior.md](behavior.md) |

What is checked (`P_VerifyLevelComponents`, `P_CheckLumpsForSameSource`):

- The lumps at +2 to +8 (`LINEDEFS` to `SECTORS`) must exist and come from the **same WAD file** as the marker. Otherwise: fatal, `Level wad structure is incomplete. There is no <name> lump.`
- Their **names are not checked**. Whatever lump sits at +4 is read as `VERTEXES`.
- `THINGS` (+1), `REJECT` (+9) and `BLOCKMAP` (+10) are not checked at all. A missing `REJECT` or `BLOCKMAP` is handled by its loader (see their pages); `THINGS` is read from +1 whatever it is.
- `BEHAVIOR` (+11) is the only binary map lump whose name is checked: it counts as present only if the lump at +11 is in the same file and is named `BEHAVIOR` (`P_CheckForBehavior`).

### UDMF: by name, up to `ENDMAP`

`P_CheckForUDMF` looks at the lump right after the marker (offset `UdmfTextMapOffset`, which is 1).
If it is in the same WAD file and is named `TEXTMAP`, the map is UDMF: `TEXTMAP` is parsed at once (`dsda_ParseUDMF`, any error is fatal) and the UDMF loader is used.

`P_UpdateUDMFLevelComponents` then scans the lumps after `TEXTMAP` by name until a lump named `ENDMAP` (or the end of the lump directory):

| Lump | Required | Page |
| --- | --- | --- |
| `TEXTMAP` | yes (it is what makes the map UDMF) | [textmap.md](textmap.md) |
| `ZNODES` | yes; missing is fatal (`There is no ZNODES lump.`) | [nodes.md](nodes.md) |
| `BLOCKMAP` | no; rebuilt when missing | [blockmap.md](blockmap.md) |
| `REJECT` | no; all zeros when missing | [reject.md](reject.md) |
| `ENDMAP` | ends the scan | - |

Any other lump in between (`BEHAVIOR` included) is ignored. There is no same-file check here, and if a name appears more than once the last one before `ENDMAP` wins.
`THINGS`, `LINEDEFS`, `SIDEDEFS`, `VERTEXES` and `SECTORS` come from `TEXTMAP`; there are no `SEGS`, `SSECTORS` or `NODES` lumps, the BSP comes from `ZNODES` only.

## Map format detection

`P_CheckLevelWadStructure` runs the steps in this order: UDMF check, finding the components, then `P_UpdateMapFormat`, which sets the global `map_format` (`map_format_t`, `dsda/map_format.hpp`):

| Condition (first that matches) | Format used | `map_format` |
| --- | --- | --- |
| A UDMF namespace is set (`udmf_namespace != UdmfNamespace::None`; this global is never reset, see [textmap.md](textmap.md#quirks)) | UDMF | by namespace: `doom` -> `doom_map_format`, `heretic` -> `heretic_map_format`, `hexen` -> `hexen_map_format`, `dsda` or `zdoom` -> `zdoom_map_format` |
| `BEHAVIOR` present, game is Heretic | - | fatal: `Hexen format maps are not supported in Heretic yet` |
| `BEHAVIOR` present, game is Doom | Hexen format, read as "Doom in Hexen" | `zdoom_map_format`; fatal unless the complevel is already MBF21 (`You must use complevel 21 when playing doom-in-hexen format maps.`, `dsda_ApplyZDoomMapFormat`) |
| game is Hexen | Hexen format | `hexen_map_format`, **whether or not** there is a `BEHAVIOR` lump |
| game is Heretic | Doom format | `heretic_map_format` |
| otherwise | Doom format | `doom_map_format` |

So in Doom and Heretic the `BEHAVIOR` lump decides the binary format; in Hexen every binary map is read in the Hexen format.

The complevel is chosen at start-up and at each new game, before the map loads (`G_ReloadDefaults`), so a Doom-in-Hexen map does not force it: it must already be 21 when the map loads.
21 is the default (`default_compatibility_level`), so a WAD needs no `COMPLVL` lump unless it wants to work for players who changed that setting; then it can hold `mbf21`.
`dsda_CompatibilityLevel` returns 21 only once a ZDoom-style level has been loaded (for a later new game or demo).
A UDMF level is not checked on load. See [complvl.md](../definitions/complvl.md#doom-in-hexen-maps).
"Doom in Hexen" maps are described in [doom_in_hexen.md](../../../doom_in_hexen.md); UDMF in [udmf.md](../../../udmf.md).

What the format changes for the lumps:

| | Doom format | Hexen format (Hexen) | Hexen format (Doom in Hexen) | UDMF |
| --- | --- | --- | --- | --- |
| `THINGS` record | 10 bytes, `doom_mapthing_t` | 20 bytes, `hexen_mapthing_t` | 20 bytes, `hexen_mapthing_t` | text |
| `LINEDEFS` record | 14 bytes, `doom_maplinedef_t` | 16 bytes, `hexen_maplinedef_t` | 16 bytes, `hexen_maplinedef_t` | text |
| Line flag translation | `P_TranslateCompatibleLineFlags` | `P_TranslateHexenLineFlags` | `P_TranslateZDoomLineFlags` | from UDMF keys |
| `BEHAVIOR` loaded (`map_format.acs`) | no | yes | no (only marks the format) | `hexen` namespace only, and then without a lump: see [behavior.md](behavior.md) |
| Polyobjects (`map_format.polyobjs`) | no | yes (things 3000-3002) | yes (things 9300-9303) | `hexen` namespace: 3000-3002; `dsda`/`zdoom`: 9300-9303 |
| Point-on-side functions | `R_CompatiblePointOnSide` and friends | same | `R_ZDoomPointOnSide` and friends | `R_ZDoomPointOnSide` and friends |

`SIDEDEFS`, `VERTEXES`, `SEGS`, `SSECTORS`, `NODES`, `SECTORS`, `REJECT` and `BLOCKMAP` have the same layout in the Doom and Hexen formats.

### Node format

Independently of the map format, `P_GetNodesVersion` picks the BSP loader from signatures at the start of `SSECTORS`, `ZNODES` or `NODES`: vanilla, DeePBSP V4, or ZDoom extended/GL nodes, compressed or not.
See [nodes.md](nodes.md).

## Writing a map the game accepts

Doom and Hexen formats:

1. A marker lump named `MAPxx` or `ExMy` (see [Finding the marker lump](#finding-the-marker-lump)), outside any marker block (`S_START` ... `S_END` and the others), usually of size 0.
2. Right after it, in this order and in the same file: `THINGS`, `LINEDEFS`, `SIDEDEFS`, `VERTEXES`, `SEGS`, `SSECTORS`, `NODES`, `SECTORS`, then `REJECT` and `BLOCKMAP`, then `BEHAVIOR` for the Hexen format.
   Write the names too: the loader ignores them, but `BEHAVIOR`, `W_PWADMapsExist` and the statistics look at them.
3. Each lump a whole number of records long; a trailing partial record is ignored.
4. What must not be empty: `THINGS` (at least one thing, and a start for every player in the game), `SSECTORS` and `SEGS` unless the nodes are ZDoom nodes, `NODES` unless the map has exactly one subsector.
   An empty `LINEDEFS`, `SIDEDEFS`, `VERTEXES` or `SECTORS` is not rejected by its loader (see each page).
5. `REJECT` and `BLOCKMAP` are optional in content but not in position: they are read from +9 and +10 whatever their names are.
   Leaving out `REJECT` makes `BLOCKMAP` the reject table and the next lump (often the next map's marker) the blockmap. Write an empty `REJECT` (size 0) and an empty `BLOCKMAP` instead: an empty reject table is handled like a missing one (see [reject.md](reject.md#limits-and-validation)), and a blockmap shorter than 8 bytes is built by the game.
6. In the Hexen game every binary map is read in the Hexen format and the lump at +11 is loaded as `BEHAVIOR` whatever it is, so a Hexen map needs a `BEHAVIOR` lump.
   In Doom a `BEHAVIOR` lump at +11 switches the map to "Doom in Hexen", which is fatal unless the complevel is already 21 (the default); in Heretic it is fatal.

UDMF:

1. The marker, then `TEXTMAP` right after it in the same file.
2. Then, in any order, `ZNODES` (required, GL nodes), and optionally `BLOCKMAP` and `REJECT`.
3. Then `ENDMAP`. Without it the name scan runs on into the lumps that follow (the next map's, or another file's) and may take their `ZNODES`, `BLOCKMAP` or `REJECT`.

## Load order

`P_SetupLevel` loads the lumps in this order; later steps rely on earlier ones (for example `SEGS` needs `LINEDEFS` and `SIDEDEFS`):

1. `VERTEXES`, `SECTORS`, then `SIDEDEFS` (count only), `LINEDEFS`, `SIDEDEFS` (content) - so that line specials can change how a sidedef's texture names are read.
2. `BLOCKMAP`.
3. The BSP: `SSECTORS`, `NODES`, `SEGS` (in this order), or the one ZDoom nodes lump.
4. `REJECT` (after `P_GroupLines`, which it needs for its overrun emulation).
5. `THINGS`, then polyobjects (`PO_Init`, which reads `THINGS` again), then `BEHAVIOR`.

When the same map is loaded again with the same node format (`samelevel` in `P_SetupLevel`), the arrays are reused and the blockmap is not reloaded unless an overrun emulation asked for it (see [blockmap.md](blockmap.md)).

## Level checksum

When playing (not recording or playing back a demo) at complevel MBF21, `dsda_ApplyLevelCompatibility` (`dsda/compatibility.cpp`) hashes the lumps at +0, +1, +2, +3 and +8 with MD5 (`dsda_GetLevelCheckSum`) and turns on comp options for a few known maps.
It uses positions even for UDMF maps.

## Byte order and packing

All numbers are little-endian (`LittleShort`, `LittleLong`, `m_swap.hpp`).
The lump records are C structures in `doomdata.hpp` read straight from the lump data; they are packed with `#pragma pack(push, 1)`, so the layouts in these pages have no padding.
See "Packed structures use `#pragma pack` on every compiler" in [Compatibility.md](../../../../Compatibility.md).

## Pages

| Page | Lump | What it is |
| --- | --- | --- |
| [things.md](things.md) | `THINGS` | Monsters, items, player starts and other map objects. |
| [linedefs.md](linedefs.md) | `LINEDEFS` | Lines between two vertexes: walls, triggers. |
| [sidedefs.md](sidedefs.md) | `SIDEDEFS` | The textures and offsets of each side of a line. |
| [vertexes.md](vertexes.md) | `VERTEXES` | Map points. |
| [segs.md](segs.md) | `SEGS` | Line pieces made by the node builder. |
| [ssectors.md](ssectors.md) | `SSECTORS` | Convex subsectors: runs of segs. |
| [nodes.md](nodes.md) | `NODES`, `ZNODES` | The BSP tree, and every node format the game reads. |
| [sectors.md](sectors.md) | `SECTORS` | Floor and ceiling heights, flats, light, special, tag. |
| [reject.md](reject.md) | `REJECT` | Sector-to-sector sight table. |
| [blockmap.md](blockmap.md) | `BLOCKMAP` | Grid of lines for collision checks. |
| [behavior.md](behavior.md) | `BEHAVIOR` | Compiled ACS scripts (Hexen). |
| [textmap.md](textmap.md) | `TEXTMAP` | The UDMF text map. |

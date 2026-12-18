# SECTORS

The map's areas: for each sector, the floor and ceiling heights, the floor and ceiling flats, the light level, a sector special and a tag.
[Sidedefs](sidedefs.md) say which sector each side of a line faces.
The lump is an array of 26-byte records with no header; the layout is the same in the Doom and Hexen formats.

Read by: `P_LoadSectors` (`p_setup.cpp`), with `P_InitializeSectorDefaults`. The specials are applied later, when the level starts (`P_SpawnSpecials` and the format's `init_sector_special`).
UDMF maps have no `SECTORS` lump: `P_LoadUDMFSectors` reads the `sector` blocks of [TEXTMAP](textmap.md).

## Name and lookup

- Conventional name `SECTORS`; found **by position**, marker +8, in the merged lump directory. The name is not compared, so any lump at +8 is read as `SECTORS`.
- It must come from the same WAD file as the marker, or the map does not load (`Level wad structure is incomplete. There is no SECTORS lump.`, `P_VerifyLevelComponents`).
- Duplicates: none possible. The marker found by name decides the file, and this lump is the one at its position there.
- The game does not need the name, but write `SECTORS` (upper case) so that the lump can be told apart by name.
- See [README.md](README.md#name-and-lookup).

## Layout

`mapsector_t` (`doomdata.hpp`), 26 bytes.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 2 | int16 | `floorheight`: height of the floor, map units. |
| 2 | 2 | int16 | `ceilingheight`: height of the ceiling, map units. Not checked against the floor. |
| 4 | 8 | char[8] | `floorpic`: floor flat name. |
| 12 | 8 | char[8] | `ceilingpic`: ceiling flat name. |
| 20 | 2 | int16 | `lightlevel`: brightness of the sector, 0 (dark) to 255 (full) by convention; not clamped. The software renderer picks a light table with `lightlevel >> LIGHTSEGSHIFT` (`GetLightTable`, `r_segs.cpp`). |
| 22 | 2 | int16 | `special`: sector special (damage, secret, light effects, ...). Started when the level starts; see [Variants](#variants). |
| 24 | 2 | int16 | `tag`: the sector's tag (ID). A line special whose tag (or ID argument) has this value acts on this sector. |

Flat names are up to 8 characters, NUL-padded, and looked up without regard to case among the flats (`R_FlatNumForName`, `r_data.cpp`: lumps between `F_START` and `F_END`, or `FF_START` and `FF_END`).

## Variants

- The special's meaning depends on the format: Doom and Boom (generalized specials in the upper bits), Heretic, Hexen, ZDoom ("Doom in Hexen"). See [things_and_specials.md](../../../things_and_specials.md#sector-specials).
- UDMF sectors have many more fields; see [textmap.md](textmap.md) and [udmf.md](../../../udmf.md#sectors).

## What the loader sets

- Heights are shifted into 16.16 fixed point.
- The tag is added to the sector ID list (`dsda_AddSectorID`), which line specials use to find sectors.
- Every sector starts with defaults that the lump cannot change (`P_InitializeSectorDefaults`): normal friction, gravity 1, flat offsets 0 and scale 1, no colormap, sound sequence `SeqType::Stone`, no linked height or light sectors.

## Limits and validation

- The count is `lump length / 26`, rounded down. An empty lump is not rejected here.
- An unknown flat name is replaced by the flat `-N0_TEX-` from `dsda-doom.wad` (debug log `R_FlatNumForName: NAME not found`). If `-N0_TEX-` is missing too: fatal.
- Heights, light level, special and tag are not checked.

## Quirks

- An empty `SECTORS` lump is not rejected, but every sidedef then falls back to sector 0 (see [sidedefs.md](sidedefs.md#limits-and-validation)), which does not exist.

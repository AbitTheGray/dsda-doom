# SIDEDEFS

The sides of the [lines](linedefs.md): for each side, the texture offsets, the three wall texture names and the [sector](sectors.md) the side faces.
The lump is an array of 30-byte records with no header. The layout is the same in the Doom and Hexen formats.

Read by: `P_AllocateSideDefs` (counts the records) and `P_LoadSideDefs` (reads them, after `LINEDEFS`), both `p_setup.cpp`; texture names go through the format's `post_process_sidedef_special` function (`P_PostProcessCompatibleSidedefSpecial` and friends).
UDMF maps have no `SIDEDEFS` lump: `P_LoadUDMFSideDefs` reads the `sidedef` blocks of [TEXTMAP](textmap.md).

## Name and lookup

- Conventional name `SIDEDEFS`; found **by position**, marker +3, in the merged lump directory. The name is not compared, so any lump at +3 is read as `SIDEDEFS`.
- It must come from the same WAD file as the marker, or the map does not load (`Level wad structure is incomplete. There is no SIDEDEFS lump.`, `P_VerifyLevelComponents`).
- Duplicates: none possible. The marker found by name decides the file, and this lump is the one at its position there.
- The game does not need the name, but write `SIDEDEFS` (upper case) so that the lump can be told apart by name.
- See [README.md](README.md#name-and-lookup).

## Layout

`mapsidedef_t` (`doomdata.hpp`), 30 bytes.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 2 | int16 | `textureoffset`: horizontal texture offset, map units. |
| 2 | 2 | int16 | `rowoffset`: vertical texture offset, map units. |
| 4 | 8 | char[8] | `toptexture`: upper texture name. |
| 12 | 8 | char[8] | `bottomtexture`: lower texture name. |
| 20 | 8 | char[8] | `midtexture`: middle texture name. |
| 28 | 2 | uint16 | `sector`: index of the sector this side faces. The struct declares it `short`; the loader reads it as unsigned. |

Texture names are up to 8 characters, padded with NUL bytes; an 8-character name has no terminating NUL.
Names are compared without regard to case (`R_CheckTextureNumForName`, `r_data.cpp`).
A name that starts with `-` means "no texture".

## How texture names are read

The front sidedef of a line carries the line's special (set by [LINEDEFS](linedefs.md)). That decides how the three names are read.

Doom format (`P_PostProcessCompatibleSidedefSpecial`):

| Line special | Names read as |
| --- | --- |
| 242 ("variable colormap" in the code) | Each name is first tried as a colormap (`R_ColormapNumForName`: `COLORMAP`, or a lump between `C_START` and `C_END`); that colormap goes to the sector's `bottommap`, `midmap` or `topmap` and the texture is 0. If it is not a colormap, it is a texture name, and an unknown texture is fatal (`R_TextureNumForName`). |
| 260 (translucent middle texture) | Middle name `TRANMAP`: the default translucency table. Middle name of a lump of exactly 65536 bytes: that lump is the table. Otherwise it is a texture name, and an unknown texture is fatal. Upper and lower names are textures (unknown: fatal). |
| any other | Texture names; an unknown name becomes "no texture" with a debug log (`R_SafeTextureNumForName`). |

Heretic, Hexen and Doom in Hexen (`P_PostProcessHereticSidedefSpecial`, `P_PostProcessHexenSidedefSpecial`, `P_PostProcessZDoomSidedefSpecial`): all three are texture names, unknown names become "no texture".

## Variants

- Doom and Hexen formats: the same 30-byte record; only the reading of texture names differs (above).
- UDMF: no `SIDEDEFS` lump; separate offsets, scales, lights and scrolling per wall part come from `TEXTMAP` ([udmf.md](../../../udmf.md#sidedefs)).

## Limits and validation

- The record count is `lump length / 30`, rounded down. An empty lump is not rejected here.
- A sector index at or past the number of sectors is replaced by sector 0 (debug log: `has out-of-range sector num`). Because the field is read as unsigned, a negative value counts as out of range.
- Linedefs that point to a sidedef index past the end of the lump are fixed in [LINEDEFS](linedefs.md), not here.
- All sidedefs get a texture scale of 1 (only UDMF can change it).

## Quirks

- The sidedefs are allocated before `LINEDEFS` and filled after it, so a line's special is known when its front sidedef's texture names are read (killough's "sidedef overloading").

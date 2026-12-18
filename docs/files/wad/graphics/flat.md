# Flats

A flat is a floor or ceiling picture: 4096 palette indices forming a 64×64 square, with no header.
Flats sit between the `F_START` and `F_END` markers (see [README.md](README.md)) and are numbered by their position in that block.
The same format is used by Doom, Heretic and Hexen.

## Read by / written by

| Function | File | Role |
| --- | --- | --- |
| `R_InitFlats` | `r_data.cpp` | Finds `F_START` and `F_END` (both required, fatal if missing) and counts the flats. |
| `R_FlatNumForName` | `r_data.cpp` | Turns a flat name (sector floor or ceiling, menu background) into a flat number. |
| `R_DrawPlanes` / `R_DoDrawPlane`, `R_DrawSpan` | `r_plane.cpp`, `r_draw.cpp` | Software renderer: draws floors and ceilings. |
| `gld_RegisterFlat` (`gld_RegisterRaw` with 64×64), `gld_BindRaw` | `gl_intern.hpp`, `gl_texture.cpp` | OpenGL renderer. |
| `V_FillFlat` | `v_video.cpp` | Tiles a flat as a screen background (menus, text screens). |

## Layout

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 4096 | uint8[64][64] | Palette indices, row by row: the pixel at column x, row y is at offset y × 64 + x. |

## Name and lookup

`R_FlatNumForName` searches the flat namespace only (`W_CheckNumForName2(name, LumpNamespace::Flats)`): the first 8 characters, case ignored.
The flat namespace holds every lump between `F_START` and `F_END` (or `FF_START`, `FF_END`) of all WADs, merged into one block (see [the WAD page](../README.md#namespaces-and-marker-lumps)).
So a flat outside the markers is not found, and a flat inside them is not found by global lookups (as a patch, for example).
When several WADs have a flat of the same name, the one later in the block, from the WAD loaded last, wins.
A flat number is the lump's position in the merged block (lump number − `firstflat`), which is why an `ANIMATED` flat animation (`P_InitPicAnims` in `p_spec.cpp`) runs over every flat between its first and last name, by position.

The code names a few flats itself, through the same lookup:

| Flat | Use |
| --- | --- |
| `F_SKY1` (Doom, Heretic), `F_SKY` (Hexen) | The sky flat (`g_skyflatname`, `dsda/global.cpp`): sectors with it show the sky. |
| `FLOOR4_6` (Doom), `FLOOR30` (Heretic), `F_032` (Hexen) | Background of some menu screens when the menu background option is 2 (`g_menu_flat`, `M_DrawBackground` in `m_menu.cpp`). |
| `FLOOR7_2` (Doom), `GRNROCK` (Doom II), `FLOOR30` (Heretic), `F_022` (Hexen) | Border around a reduced view (`dsda_BorderTexture` in `dsda/mapinfo.cpp`). UMAPINFO can name another. |
| `FLOOR16` | Heretic intermission background. |
| End-of-episode text backgrounds | Set by the finale code and DEHACKED (`d_deh.cpp`) or MAPINFO. |

A name that is not found is logged at debug level and replaced by the flat `-N0_TEX-` from the engine WAD (a pattern in palette indices 4 and 176).
If `-N0_TEX-` is missing too, the game stops with `R_FlatNumForName: -N0_TEX- not found`.
This fallback is for flats only; missing wall textures are handled in [textures.md](textures.md).

## Limits and validation

The code never checks the size of a flat lump.
Every reader assumes 64×64: the software span drawer masks its index to 0...4095, the OpenGL renderer registers every flat as 64×64, and `V_FillFlat` reads 64×64.

| Lump size | Result |
| --- | --- |
| 4096 bytes | Normal. |
| More than 4096 bytes | Only the first 4096 bytes are used. Other sizes (128×128 and so on) are not supported. |
| Less than 4096 bytes | Read past the end of the lump data (not checked). |

## Variants

Scrolling floors in the software renderer move the start of the flat data instead of the texture coordinates (`R_DoDrawPlane` in `r_plane.cpp`):

| Map format | Specials | Largest offset added to the flat start |
| --- | --- | --- |
| Hexen format (`map_format.hexen`) | Sector specials 201...224 (scroll north, east, south, west and diagonals) | 63 + 63 × 64 = 4095 bytes |
| Heretic | Sector specials 4 and 20...24 (scroll east) | 63 bytes |

The span drawer then adds its own index of up to 4095, so these specials read the first 8191 (Hexen format) or 4159 (Heretic) bytes from the start of a 4096-byte flat.

## Checked against

`dsda-doom.wad`: `-N0_TEX-` is 4096 bytes between `FF_START` and `FF_END`; its first row is index 4 repeated.

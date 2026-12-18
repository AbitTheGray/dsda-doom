# VERTEXES

The map's points. [Lines](linedefs.md) and [segs](segs.md) refer to them by index.
The lump holds the vertexes the map editor made and, after a node build, the extra vertexes where the node builder split lines.
It is an array of 4-byte records with no header; the layout is the same in the Doom and Hexen formats.

Read by: `P_LoadVertexes` (`p_setup.cpp`). ZDoom nodes add or replace vertexes in `P_LoadZNodes` (see [nodes.md](nodes.md)).
UDMF maps have no `VERTEXES` lump: `P_LoadUDMFVertexes` reads the `vertex` blocks of [TEXTMAP](textmap.md).

## Name and lookup

- Conventional name `VERTEXES`; found **by position**, marker +4, in the merged lump directory. The name is not compared, so any lump at +4 is read as `VERTEXES`.
- It must come from the same WAD file as the marker, or the map does not load (`Level wad structure is incomplete. There is no VERTEXES lump.`, `P_VerifyLevelComponents`).
- Duplicates: none possible. The marker found by name decides the file, and this lump is the one at its position there.
- The game does not need the name, but write `VERTEXES` (upper case) so that the lump can be told apart by name.
- See [README.md](README.md#name-and-lookup).

## Layout

`mapvertex_t` (`doomdata.hpp`), 4 bytes.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 2 | int16 | `x`: map units. |
| 2 | 2 | int16 | `y`: map units. |

Each coordinate is shifted into 16.16 fixed point (`<< FRACBITS`).

## Variants

- Doom and Hexen formats: the same.
- ZDoom extended and GL nodes ([nodes.md](nodes.md)) store more vertexes, as 32-bit fixed-point numbers, in the nodes lump. `P_LoadZNodes` keeps the first `orgVerts` vertexes of this lump and adds the nodes lump's vertexes after them.
- UDMF: coordinates are decimal numbers in `TEXTMAP`, converted to fixed point.

## Limits and validation

- The count is `lump length / 4`, rounded down. An empty lump is not rejected here.
- No coordinate is checked.

## Quirks

- `P_RemoveSlimeTrails` (`p_setup.cpp`) moves vertexes that a seg uses but that are not an end of the seg's line onto that line, to hide "slime trails". It always computes the moved position for rendering (`vertex_t::px`, `py`); it moves the real coordinates too only at complevel `Lxdoom1` or above, or when the PrBoom comp option `RemoveSlimeTrails` is on. When only the rendering position is moved, a move of more than 8 map units is undone. The seg loop stops (`break`) at the first seg without a line; the code's own comment asks whether it should be `continue`. With GL nodes that is the first miniseg, so later segs are not processed.
- `P_LoadVertexes` remembers the count as `firstglvertex`, and `checkGLVertex` maps a vertex index with bit 15 set to `firstglvertex + (index & 0x7FFF)`. Nothing calls `checkGLVertex`, and no code reads separate GL vertex lumps: it is dead code.

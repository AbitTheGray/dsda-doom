# SEGS

Line segments made by the node builder: each seg is the part of one side of a [line](linedefs.md) that lies in one [subsector](ssectors.md).
The renderer draws walls seg by seg; subsectors list their segs by index range.
The lump is an array of fixed-size records with no header. Its layout depends on the node format (see [nodes.md](nodes.md)), not on the map format.

Read by: `P_LoadSegs` (vanilla nodes) and `P_LoadSegs_V4` (DeePBSP V4 nodes), `p_setup.cpp`.
With ZDoom extended or GL nodes the `SEGS` lump is not read: the segs are inside the nodes lump (`P_LoadZSegs`, `P_LoadGLZSegs`; see [nodes.md](nodes.md#zdoom-extended-and-gl-nodes)).
UDMF maps have no `SEGS` lump.

## Name and lookup

- Conventional name `SEGS`; found **by position**, marker +5, in the merged lump directory. The name is not compared, so any lump at +5 is read as `SEGS`.
- It must come from the same WAD file as the marker, or the map does not load (`Level wad structure is incomplete. There is no SEGS lump.`, `P_VerifyLevelComponents`).
- It must be there even when the node format does not read it (ZDoom nodes); it may then be empty.
- Duplicates: none possible. The marker found by name decides the file, and this lump is the one at its position there.
- The game does not need the name, but write `SEGS` (upper case) so that the lump can be told apart by name.
- See [README.md](README.md#name-and-lookup).

`SEGS` is loaded after `SSECTORS` and `NODES`, and after `LINEDEFS` and `SIDEDEFS`, which it refers to.

## Layout: vanilla

`mapseg_t` (`doomdata.hpp`), 12 bytes. Used when `NODES` has no known signature.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 2 | uint16 | `v1`: start vertex index. |
| 2 | 2 | uint16 | `v2`: end vertex index. |
| 4 | 2 | int16 | `angle`: direction from `v1` to `v2`, as the top 16 bits of a binary angle (`angle << 16`); see [Angles](#angles). |
| 6 | 2 | uint16 | `linedef`: index of the line this seg is part of. |
| 8 | 2 | int16 | `side`: 0 = the line's front side, 1 = its back side. |
| 10 | 2 | int16 | `offset`: distance along the line to the seg's start. **Ignored**: recomputed, see below. |

## Layout: DeePBSP V4

`mapseg_v4_t` (`doomdata.hpp`), 16 bytes. Used when `NODES` starts with the 8 bytes `xNd4\0\0\0\0`. The `SEGS` lump itself has no header.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | int32 | `v1`: start vertex index. |
| 4 | 4 | int32 | `v2`: end vertex index. |
| 8 | 2 | uint16 | `angle`: as in the vanilla layout ([Angles](#angles)). |
| 10 | 2 | uint16 | `linedef`: line index. |
| 12 | 2 | int16 | `side`: 0 = front, 1 = back. |
| 14 | 2 | uint16 | `offset`: **ignored**, recomputed. |

## Angles

The angle is a binary angle (BAM, `angle_t`, `tables.hpp`): an unsigned 32-bit value where a full turn is 2^32, and the lump keeps its top 16 bits, so in the lump a full turn is 65536.

| Lump value | Direction |
| --- | --- |
| 0 (`0x0000`) | East, +x |
| 16384 (`0x4000`, `Angle90 >> 16`) | North, +y |
| 32768 (`0x8000`) | West, -x |
| 49152 (`0xC000`) | South, -y |

Angles grow counter-clockwise (from +x towards +y), as `R_PointToAngle2` (`r_main.cpp`) computes them with `SlopeDiv` and the `tantoangle` table (lump `TANTOANG` of `dsda-doom.wad`, entry 0 is 0): a step of one map unit east (65536, 0 in fixed point) gives 0, and one map unit north gives `Angle90 - 1`, one unit short of north (top 16 bits `0x3FFF`).
Write the angle of the seg's own direction, from `v1` to `v2`; for a seg on the back side (`side` 1) that is the line's direction plus a half turn.
That is what the game computes itself where the node format has no angle: `P_LoadZSegs` and `P_LoadGLZSegs` (`p_setup.cpp`) set `angle = R_PointToAngle2(v1, v2)`.

## Variants

The layout follows the node format, not the map format: vanilla and V4 above; ZDoom formats store segs in the nodes lump ([nodes.md](nodes.md#segs-xnod-znod)); UDMF maps have no `SEGS`.

## What the loader computes

- Front sector: the sector of the line's sidedef on the seg's side.
- Back sector: only if the line has `LineFlag::TwoSided`; the sector of the line's other sidedef. If that sidedef is missing, the vanilla loader uses `GetSectorAtNullAddress` (`g_overflow.cpp`: a fake sector in `demo_compatibility` with the missed-back-side emulation on, else none); the V4 loader uses none.
- Offset: always recomputed (`GetOffset`) as the distance from the line's start to the seg's `v1`, where the line's start is its `v1` for side 0 and its `v2` for side 1. The comment in the code says this fixes wrong offsets written by some node builders.
- Angle: taken from the lump (`angle << 16`) and used as it is by the game code (for example the polyobject thrust, `hexen/po_man.cpp`). The renderer uses a copy (`pangle`, for example `rw_normalangle` in `r_segs.cpp`) that `R_CalcSegsLength` recomputes from the vertexes; it falls back to the lump angle when the two differ by more than 30 degrees (`Angle60 / 2`).

## Limits and validation

Both loaders:

| Problem | Result |
| --- | --- |
| Lump empty (count `lump length / record size` is 0) | Fatal: `P_LoadSegs: no segs in level` (`P_LoadSegs_V4: ...`). |
| `linedef` at or past the number of lines | Fatal: `seg N references a non-existent linedef M`. |
| `side` neither 0 nor 1 | Treated as 1 (debug log). |
| The line has no sidedef on that side | Fatal: `linedef M for seg N references a non-existent sidedef`. |
| `v1` or `v2` at or past the number of vertexes | Warning `compatibility loss - seg N references a non-existent vertex M`; the seg takes the line's two vertexes instead (swapped for side 1). While recording a demo: fatal, `Demo recording on levels with invalid nodes is not allowed`. |

## Quirks

- The offset recomputation picks the line's start vertex from the raw `side` field, not from the corrected one; for a `side` other than 0 and 1 the two agree (both mean "back").
- V4 vertex indices are signed. A negative index passes the "at or past the number of vertexes" check and is used as it is.
- After loading, the segs' rendering length and angle are recomputed from the (possibly moved) vertexes (`R_CalcSegsLength`; see the slime-trail note in [vertexes.md](vertexes.md#quirks)).

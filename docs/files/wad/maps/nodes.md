# NODES and ZNODES

The BSP tree: each node splits space with a partition line and has two children, each either another node or a [subsector](ssectors.md).
The renderer, the sight check and the OpenGL flat builder walk it from the root, which is the **last** node (`numnodes - 1`).

dsda-doom reads four families of node data:

- vanilla: `SEGS`, `SSECTORS` and `NODES` with 16-bit indices;
- DeePBSP V4: the same three lumps with 32-bit indices, marked by a signature in `NODES`;
- ZDoom extended nodes (`XNOD`, `ZNOD`): vertexes, subsectors, segs and nodes in one lump, in place of `NODES`;
- ZDoom GL nodes (`XGLN`, `ZGLN`, `XGL2`, `ZGL2`, `XGL3`, `ZGL3`): the same in one lump, with GL segs, in place of `SSECTORS` or in `ZNODES`.

The `Z...` variants are the `X...` ones compressed with zlib.

Read by: `P_GetNodesVersion` (chooses the format), `P_LoadNodes`, `P_LoadNodes_V4`, `P_LoadZNodes`, `P_DecompressData`, `P_LoadZSegs`, `P_LoadGLZSegs` (all `p_setup.cpp`); the vanilla and V4 seg and subsector loaders are on [segs.md](segs.md) and [ssectors.md](ssectors.md).

## Name and lookup

- `NODES`: found **by position**, marker +7, in Doom and Hexen format maps. The name is not compared. It must come from the same WAD file as the marker, or the map does not load (`Level wad structure is incomplete. There is no NODES lump.`, `P_VerifyLevelComponents`). It must be there even when the GL nodes are in `SSECTORS`.
- `ZNODES`: only in UDMF maps, found **by name** among the lumps between `TEXTMAP` and `ENDMAP` (`P_UpdateUDMFLevelComponents`, `strncasecmp(..., 8)`, case ignored). It is not checked to be in the marker's file. When there are several, the last one before `ENDMAP` wins. Missing: fatal, `There is no ZNODES lump.`
- A `ZNODES` lump after a Doom or Hexen format map is never looked for.
- See [README.md](README.md#name-and-lookup).

## Node formats

`NodesVersion` (`p_setup.cpp`):

| `NodesVersion` | Signature | Lump read | Compressed | Seg record | Node record | Loader |
| --- | --- | --- | --- | --- | --- | --- |
| `DefaultBsp` | none | `SSECTORS`, `NODES`, `SEGS` | no | `mapseg_t`, 12 bytes | `mapnode_t`, 28 bytes | `P_LoadSubsectors`, `P_LoadNodes`, `P_LoadSegs` |
| `DeepBspV4` | `xNd4\0\0\0\0` (8 bytes) at the start of `NODES` | `SSECTORS`, `NODES`, `SEGS` | no | `mapseg_v4_t`, 16 bytes | `mapnode_v4_t`, 32 bytes | `P_LoadSubsectors_V4`, `P_LoadNodes_V4`, `P_LoadSegs_V4` |
| `ZDoomXnod` | `XNOD` in `NODES` | `NODES` | no | `mapseg_znod_t`, 11 bytes | `mapnode_znod_t`, 32 bytes | `P_LoadZNodes(..., 0)` |
| `ZDoomZnod` | `ZNOD` in `NODES` | `NODES` | yes | same as `XNOD` | same as `XNOD` | `P_LoadZNodes(..., 0)` |
| `ZDoomXgln` | `XGLN` | the GL nodes lump | no | GL seg, 11 bytes (`mapseg_znod_t`) | `mapnode_znod_t`, 32 bytes | `P_LoadZNodes(..., 1)` |
| `ZDoomZgln` | `ZGLN` | the GL nodes lump | yes | same as `XGLN` | same as `XGLN` | `P_LoadZNodes(..., 1)` |
| `ZDoomXgl2` | `XGL2` | the GL nodes lump | no | GL seg, 13 bytes (`mapseg_znod2_t`) | `mapnode_znod_t`, 32 bytes | `P_LoadZNodes(..., 2)` |
| `ZDoomZgl2` | `ZGL2` | the GL nodes lump | yes | same as `XGL2` | same as `XGL2` | `P_LoadZNodes(..., 2)` |
| `ZDoomXgl3` | `XGL3` | the GL nodes lump | no | GL seg, 13 bytes (`mapseg_znod2_t`) | `mapnode_znod2_t`, 40 bytes | `P_LoadZNodes(..., 3)` |
| `ZDoomZgl3` | `ZGL3` | the GL nodes lump | yes | same as `XGL3` | same as `XGL3` | `P_LoadZNodes(..., 3)` |

Separate glBSP-style GL lumps (`GL_VERT`, `GL_SEGS`, `GL_SSECT`, `GL_NODES`) are not read; no code looks for them.

### Where the signatures are looked for

`P_GetNodesVersion` checks in this order; the first match wins. A signature matches only if the lump is at least as long as the signature, and the comparison is exact (`memcmp`, case-sensitive).

1. If `SSECTORS` starts with `ZGL` or `XGL` (3 bytes), `SSECTORS` becomes the GL nodes lump.
   Otherwise the GL nodes lump is `ZNODES` in a UDMF map, and there is none in a Doom or Hexen format map.
2. With `-force_old_zdoom_nodes` ("force extended (non-gl) zdoom nodes"), and only during demo playback, the GL nodes lump is dropped.
3. The GL nodes lump's first 4 bytes: `XGLN`, `ZGLN`, `ZGL2`, `XGL2`, `ZGL3`, `XGL3`.
4. `NODES`'s first 4 bytes: `XNOD`, `ZNOD`.
5. `NODES`'s first 8 bytes: `xNd4` followed by four zero bytes.
6. Otherwise: vanilla.

So:

- In a Doom or Hexen format map, GL nodes are read only from `SSECTORS`. A `ZNODES` lump after a binary map is not looked for.
- In a UDMF map only the GL signatures work. An `XNOD` or `ZNOD` `ZNODES` lump is not recognised (step 4 looks at `NODES`, which a UDMF map does not have), and loading falls through to the vanilla loaders with no lump.
- When `SSECTORS` holds GL nodes, the `SEGS` and `NODES` lumps are not read, but they must still exist (see [README.md](README.md#doom-and-hexen-formats-by-position)).

## Variants

The node format does not depend on the map format, with one exception: UDMF maps have no `SEGS`, `SSECTORS` or `NODES` and need GL nodes in `ZNODES`.
Each format below has its own limits and validation.

## Vanilla `NODES`

`mapnode_t` (`doomdata.hpp`), 28 bytes, no header.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 2 | int16 | `x`: partition line start, map units. |
| 2 | 2 | int16 | `y` |
| 4 | 2 | int16 | `dx`: partition line direction (end minus start). |
| 6 | 2 | int16 | `dy` |
| 8 | 8 | int16 x 4 | `bbox[0]`: bounding box of child 0: top, bottom, left, right (`BoxEdge` order, `m_bbox.hpp`). |
| 16 | 8 | int16 x 4 | `bbox[1]`: bounding box of child 1, same order. |
| 24 | 2 | uint16 | `children[0]`: child for points where `R_PointOnSide` returns 0. |
| 26 | 2 | uint16 | `children[1]`: child for points where it returns 1. |

Which side is which: the partition runs from (`x`, `y`) towards (`x` + `dx`, `y` + `dy`), with x growing east and y growing north. `R_PointOnSide` (`r_main.cpp`; a pointer to `R_CompatiblePointOnSide`, or to `R_ZDoomPointOnSide` in UDMF and Doom in Hexen maps, which differ only in the precision of the product) returns 0, the front, for a point on the **right** of that direction, and 1, the back, for a point on the left.
So `children[0]` and `bbox[0]` are the right side: for a partition pointing east (`dx` > 0, `dy` = 0) child 0 is south of it, for one pointing north child 0 is east of it.
The walkers follow this: `R_RenderBSPNode` (`r_bsp.cpp`) draws the viewer's side first and then the other side if `bbox` of that side is visible; `R_PointInSubsector` (`r_main.cpp`) and the sight check (`p_sight.cpp`) take `children[side]`.

A point exactly on the partition line is not given a fixed side: it depends on the direction and on where the point lies (checked with a port of `R_CompatiblePointOnSide`). With `dx` and `dy` both 0 every point gets side 0.

A child with bit 15 set (`0x8000`) is a subsector, index in bits 0 to 14; otherwise it is a node index.
`P_LoadNodes` converts children to the internal 32-bit form, where `NodeSubsectorFlag` (`0x80000000`, `doomdata.hpp`) marks a subsector.

Limits and validation (`P_LoadNodes`):

- Count is `lump length / 28`. No nodes: accepted if there is exactly one subsector (log `trivial map (no nodes, one subsector)`); otherwise fatal, `P_LoadNodes: no nodes in level`.
- Child `0xFFFF` becomes -1. `R_RenderBSPNode` (`r_bsp.cpp`) and the sight-check walkers (`p_sight.cpp`) treat -1 as subsector 0; `R_PointInSubsector` (`r_main.cpp`) does not, and indexes subsector `0x7FFFFFFF`.
- A subsector child at or past the number of subsectors: error `BSP tree references invalid subsector N`, replaced by subsector 0.
- A node child is not checked against the number of nodes.

## DeePBSP V4

`NODES` starts with an 8-byte header, `xNd4` and four zero bytes; the nodes follow.
The `SEGS` and `SSECTORS` lumps change too but have no header: see [segs.md](segs.md#layout-deepbsp-v4) and [ssectors.md](ssectors.md#layout-deepbsp-v4).

`mapnode_v4_t` (`doomdata.hpp`), 32 bytes:

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 8 | int16 x 4 | `x`, `y`, `dx`, `dy`, as in vanilla. |
| 8 | 16 | int16 x 8 | `bbox[2][4]`, as in vanilla. |
| 24 | 4 | int32 | `children[0]`: bit 31 (`NodeSubsectorFlag`) set = subsector. |
| 28 | 4 | int32 | `children[1]` |

Count is `(lump length - 8) / 32`. No nodes: as in vanilla (trivial map or fatal `P_LoadNodes_V4: no nodes in level`).
Children are used as they are: neither subsector nor node indices are checked.

## ZDoom extended and GL nodes

One lump holds everything. Read by `P_LoadZNodes`; all numbers little-endian.

| Part | Size | Content |
| --- | --- | --- |
| Signature | 4 | `XNOD`, `ZNOD`, `XGLN`, `ZGLN`, `XGL2`, `ZGL2`, `XGL3` or `ZGL3`. Never compressed. |
| Vertex counts | 8 | uint32 `orgVerts`, uint32 `newVerts`. |
| New vertexes | `newVerts` x 8 | int32 `x`, int32 `y`, each 16.16 fixed point. |
| Subsector count | 4 | uint32 `numSubs`. |
| Subsectors | `numSubs` x 4 | `mapsubsector_znod_t`: uint32 `numsegs`. |
| Seg count | 4 | uint32 `numSegs`. |
| Segs | `numSegs` x 11 or 13 | See below. |
| Node count | 4 | uint32 `numNodes`. |
| Nodes | `numNodes` x 32 or 40 | See below. |

Anything after the nodes is ignored.

### Compression

For `ZNOD`, `ZGLN`, `ZGL2` and `ZGL3`, everything after the 4-byte signature is a zlib stream (read with `inflateInit`, so with the zlib header, not raw deflate).
`P_DecompressData` inflates all of it before reading: it starts with a buffer 2.5 times the compressed size and doubles it while `inflate` returns `Z_OK`.
The table above then applies to the decompressed bytes.
Failures are fatal: `P_DecompressData: Error during decompression initialization!`, `... Error during decompression!` (the stream did not end with `Z_STREAM_END`), `... Error during decompression shut-down!`.

### Vertexes

The map's own vertexes come from [VERTEXES](vertexes.md) (or `TEXTMAP`); the nodes lump adds `newVerts` more after the first `orgVerts`.

- If `orgVerts + newVerts` equals the number of map vertexes, the new vertexes overwrite the map's vertexes from index `orgVerts` on.
- Otherwise a new array of `orgVerts + newVerts` is made: the first `orgVerts` map vertexes are copied, the new ones follow, and every line's vertex pointers are moved to the new array. If the new total is smaller than the old count: warning `inconsistent nodes detected`, and the next load of this map does not reuse the level arrays.
- When the same map is loaded again with non-GL nodes, the vertex data is skipped and only the count is set.

### Subsectors

Each subsector stores only its seg count. The first subsector starts at seg 0, each next one at the first seg the previous ones did not use.
The sum of the counts must equal `numSegs`.

### Segs: `XNOD`, `ZNOD`

`mapseg_znod_t` (`doomdata.hpp`), 11 bytes, read by `P_LoadZSegs`:

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | uint32 | `v1`: start vertex index (into the combined vertex list). |
| 4 | 4 | uint32 | `v2`: end vertex index. |
| 8 | 2 | uint16 | `linedef`: line index. |
| 10 | 1 | uint8 | `side`: 0 = front, 1 = back. |

There is no angle and no offset field: the angle is computed from the two vertexes (`R_PointToAngle2`), the offset as for vanilla segs (`GetOffset`, see [segs.md](segs.md#what-the-loader-computes)).

### Segs: GL nodes

GL segs store only their start vertex; a seg ends where the next seg of the same subsector starts, and the last seg of a subsector ends at the first one's start.
`P_LoadGLZSegs` reads them subsector by subsector.

`XGLN`, `ZGLN`: 11 bytes, read through `mapseg_znod_t`:

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | uint32 | Start vertex index. |
| 4 | 4 | uint32 | Partner seg (the seg on the other side of the same line). **Ignored.** The struct calls this field `v2`. |
| 8 | 2 | uint16 | Line index; `0xFFFF` = none (a "miniseg", a seg with no line). |
| 10 | 1 | uint8 | `side`: 0 = front, 1 = back. |

`XGL2`, `ZGL2`, `XGL3`, `ZGL3`: 13 bytes, read through `mapseg_znod2_t`:

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | uint32 | Start vertex index. |
| 4 | 4 | uint32 | Partner seg. **Ignored.** |
| 8 | 4 | uint32 | Line index; `0xFFFFFFFF` = none (miniseg). |
| 12 | 1 | uint8 | `side`: 0 = front, 1 = back. |

A miniseg has no line and no sidedef, angle 0, offset 0, and the front sector of the subsector's first seg as both its front and back sector.
Other GL segs get their angle from their vertexes once the whole subsector is read.
Loading GL nodes sets `use_gl_nodes`; the OpenGL renderer then takes flat polygons from the subsectors (`gld_GetSubSectorVertices`) instead of carving them from the BSP (`gld_CarveFlats`).

### Nodes: `XNOD` to `ZGL2`

`mapnode_znod_t` (`doomdata.hpp`), 32 bytes: the same layout as the [DeePBSP V4 node](#deepbsp-v4). Coordinates and bounding boxes are 16-bit map units; children are int32 with bit 31 (`NodeSubsectorFlag`) marking a subsector.

### Nodes: `XGL3`, `ZGL3`

`mapnode_znod2_t` (`doomdata.hpp`), 40 bytes:

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | int32 | `x`: partition line start, 16.16 fixed point (used as it is, not shifted). |
| 4 | 4 | int32 | `y` |
| 8 | 4 | int32 | `dx` |
| 12 | 4 | int32 | `dy` |
| 16 | 16 | int16 x 8 | `bbox[2][4]`: map units, as in vanilla. |
| 32 | 4 | int32 | `children[0]`: bit 31 (`NodeSubsectorFlag`) set = subsector. |
| 36 | 4 | int32 | `children[1]` |

### Limits and validation (ZDoom nodes)

| Problem | Result |
| --- | --- |
| Any part runs past the end of the (decompressed) lump | Fatal: `P_LoadZNodes: incorrect nodes`. Each part's size is subtracted from the bytes left before it is read (`CheckZNodesOverflow`). |
| `numSubs` is 0 | Fatal: `P_LoadZNodes: no subsectors in level`. |
| Subsector seg counts do not add up to `numSegs` | Fatal: `P_LoadZNodes: Incorrect number of segs in nodes.` |
| Seg line index at or past the number of lines | Fatal: `P_LoadZSegs: seg N references a non-existent linedef M` (`P_LoadGLZSegs: seg N, J references ...`). |
| Seg `side` neither 0 nor 1 | Extended nodes: treated as 1 (debug log). GL nodes: fatal, `references a non-existent side`. |
| The line has no sidedef on that side | Fatal: `references a non-existent sidedef`. |
| Vertex index out of range | **Not checked.** |
| `orgVerts` larger than the map's vertex count | **Not checked**; the copy reads past the old vertex array. |
| Node children out of range | **Not checked.** |
| `numNodes` is 0 | Not rejected. |

## Quirks

- The "bytes left" checks in `CheckZNodesOverflow` take the part size as an `int`; a size computed from a huge count can wrap and pass the check.
- In `P_LoadGLZSegs`, a miniseg that is the first seg of its subsector copies its sector from itself, before any sector is set; the seg array is zeroed before loading, so the result is no sector.

# SSECTORS

Subsectors: the convex leaves of the BSP tree. Each subsector is a run of consecutive [segs](segs.md), given by the index of its first seg and the number of segs.
The [nodes](nodes.md) point to subsectors by index.
The lump is an array of fixed-size records with no header; its layout depends on the node format, not on the map format.

Read by: `P_LoadSubsectors` (vanilla nodes) and `P_LoadSubsectors_V4` (DeePBSP V4 nodes), `p_setup.cpp`. `P_GetNodesVersion` also looks at the lump's first bytes for a ZDoom GL nodes signature.
UDMF maps have no `SSECTORS` lump.

## Name and lookup

- Conventional name `SSECTORS`; found **by position**, marker +6, in the merged lump directory. The name is not compared, so any lump at +6 is read as `SSECTORS`.
- It must come from the same WAD file as the marker, or the map does not load (`Level wad structure is incomplete. There is no SSECTORS lump.`, `P_VerifyLevelComponents`).
- It must be there even when the node format does not read it (ZDoom nodes in `NODES`); it may then be empty. Its first bytes are also checked for a GL nodes signature (below).
- Duplicates: none possible. The marker found by name decides the file, and this lump is the one at its position there.
- The game does not need the name, but write `SSECTORS` (upper case) so that the lump can be told apart by name.
- See [README.md](README.md#name-and-lookup).

## Layout: vanilla

`mapsubsector_t` (`doomdata.hpp`), 4 bytes. Used when `NODES` has no known signature.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 2 | uint16 | `numsegs`: number of segs. |
| 2 | 2 | uint16 | `firstseg`: index of the first seg. |

## Layout: DeePBSP V4

`mapsubsector_v4_t` (`doomdata.hpp`), 6 bytes. Used when `NODES` starts with `xNd4\0\0\0\0`. The `SSECTORS` lump itself has no header.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 2 | uint16 | `numsegs`: number of segs. |
| 2 | 4 | int32 | `firstseg`: index of the first seg. |

## ZDoom GL nodes in `SSECTORS`

If the lump starts with the three characters `ZGL` or `XGL`, it is not read as subsectors: `P_GetNodesVersion` treats the whole lump as a ZDoom GL nodes lump (`XGLN`, `ZGLN`, `XGL2`, ...), as a `ZNODES` lump would be.
See [nodes.md](nodes.md#where-the-signatures-are-looked-for).
With ZDoom extended or GL nodes the subsectors are inside the nodes lump, and `SSECTORS` is not read as subsectors.

## Variants

| Node format | Subsectors come from |
| --- | --- |
| Vanilla | `SSECTORS`, `mapsubsector_t` |
| DeePBSP V4 | `SSECTORS`, `mapsubsector_v4_t` |
| ZDoom extended or GL | the nodes lump ([nodes.md](nodes.md#subsectors)) |
| UDMF | `ZNODES` only |

The Doom and Hexen map formats use the same layouts.

## Limits and validation

- An empty lump is fatal: `P_LoadSubsectors: no subsectors in level` (`P_LoadSubsectors_V4: ...`).
- `firstseg` and `numsegs` are **not** checked against the number of segs (the segs are loaded after the subsectors). A range past the end of `SEGS` is read outside the seg array later.
- `P_GroupLines` gives each subsector the sector of its first seg that has a sidedef. A subsector with no such seg is fatal: `P_GroupLines: Subsector a part of no sector!`.

## Quirks

- The GL check looks at three bytes only. A lump starting with `ZGL` or `XGL` but with an unknown fourth byte is taken as the GL nodes lump, matches no GL signature, and the search goes on with the `NODES` signatures; `SSECTORS` is then read as subsectors after all.

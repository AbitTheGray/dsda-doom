# LINEDEFS

The map's lines: each joins two [vertexes](vertexes.md), has a front and an optional back [sidedef](sidedefs.md), flags, and a line special.
The lump is an array of fixed-size records with no header; the record size depends on the [map format](README.md#map-format-detection): 14 bytes in the Doom format, 16 in the Hexen format.

Read by: `P_LoadLineDefs` (`p_setup.cpp`), with `P_CalculateLineDefProperties`, `P_SetLineID` and the format's `translate_line_flags` function; `P_PostProcessLineDefs` once the sidedefs are loaded.
UDMF maps have no `LINEDEFS` lump: `P_LoadUDMFLineDefs` reads the `linedef` blocks of [TEXTMAP](textmap.md).

## Name and lookup

- Conventional name `LINEDEFS`; found **by position**, marker +2, in the merged lump directory. The name is not compared, so any lump at +2 is read as `LINEDEFS`.
- It must come from the same WAD file as the marker, or the map does not load (`Level wad structure is incomplete. There is no LINEDEFS lump.`, `P_VerifyLevelComponents`).
- Duplicates: none possible. The marker found by name decides the file, and this lump is the one at its position there.
- The game does not need the name, but write `LINEDEFS` (upper case) so that the lump can be told apart by name.
- See [README.md](README.md#name-and-lookup).

## Layout: Doom format

`doom_maplinedef_t` (`doomdata.hpp`), 14 bytes.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 2 | uint16 | `v1`: start vertex index. |
| 2 | 2 | uint16 | `v2`: end vertex index. |
| 4 | 2 | uint16 | `flags`: see [Doom-format flags](#doom-format-flags). |
| 6 | 2 | int16 | `special`: line special number. |
| 8 | 2 | int16 | `tag`: sector tag the special acts on. |
| 10 | 2 | uint16 | `sidenum[0]`: front (right) sidedef index. |
| 12 | 2 | uint16 | `sidenum[1]`: back (left) sidedef index; `0xFFFF` = none. |

The tag is stored both as the line's ID (`line_t::id`, for specials that find lines by tag) and as `special_args[0]`.

## Layout: Hexen format

`hexen_maplinedef_t` (`doomdata.hpp`), 16 bytes. Used for Hexen and for "Doom in Hexen" maps.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 2 | uint16 | `v1`: start vertex index. |
| 2 | 2 | uint16 | `v2`: end vertex index. |
| 4 | 2 | uint16 | `flags`: see [Hexen-format flags](#hexen-format-flags). |
| 6 | 1 | uint8 | `special`: line special number. |
| 7 | 5 | uint8 x 5 | `arg1` to `arg5`: the special's arguments. |
| 12 | 2 | uint16 | `sidenum[0]`: front sidedef index. |
| 14 | 2 | uint16 | `sidenum[1]`: back sidedef index; `0xFFFF` = none. |

There is no tag field. The line ID is 0, except in "Doom in Hexen" maps, where `P_SetLineID` takes it from the arguments:

| Special (`ZDoomLineSpecial`) | Line ID |
| --- | --- |
| 121 `LineSetIdentification` | `arg5 * 256 + arg1`; the special is then cleared to 0 |
| 208 `TranslucentLine` | `arg1` |
| 215 `TeleportLine`, 222 `ScrollTextureModel` | `arg1` |
| 1 `PolyobjStartLine` | `arg4` |
| 5 `PolyobjExplicitLine` | `arg5` |

(`arg1` is `special_args[0]` in the code.)

## Flags

The 16-bit field is translated to the internal `LineFlag` (`doomdata.hpp`) by the format's `translate_line_flags` function, which also sets the activation type (`LineActivation`).

### Doom-format flags

`P_TranslateCompatibleLineFlags` keeps the bits of `LineFlag` the complevel knows and drops the rest. The activation type is `LineActivation::None` (Doom specials encode their trigger in the special number).

| Bit | `LineFlag` | Meaning |
| --- | --- | --- |
| 0 | `Blocking` | Blocks players and monsters. |
| 1 | `BlockMonsters` | Blocks monsters. |
| 2 | `TwoSided` | Has a back side. |
| 3 | `DontPegTop` | Upper texture unpegged. |
| 4 | `DontPegBottom` | Lower texture unpegged. |
| 5 | `Secret` | Shown as one-sided on the automap. |
| 6 | `SoundBlock` | Sound needs two of these to be blocked. |
| 7 | `DontDraw` | Not drawn on the automap. |
| 8 | `Mapped` | Already on the automap. |
| 9 | `PassUse` | Boom: a use passes through to lines behind. |
| 10 | `Eternity` | Reserved by Eternity (3D middle texture); kept by the mask, not used. |
| 11 | `Reserved` | Must be 0; see below. |
| 12 | `BlockLandMonsters` | MBF21: blocks walking monsters. |
| 13 | `BlockPlayers` | MBF21: blocks players. |
| 14, 15 | - | Always dropped. |

Masks (named `LineFlag` values):

| Complevel | Mask kept |
| --- | --- |
| below MBF21 | `LineFlag::Boom` = `0x03ff` (bits 0 to 9) |
| MBF21, bit 11 set and comp option `ReservedLineFlag` on | `LineFlag::Vanilla` = `0x01ff` (bits 0 to 8) |
| MBF21, otherwise | `LineFlag::MBF21` = `0x3fff` (bits 0 to 13) |

The `Boom` mask is used for every complevel below MBF21, vanilla ones included; `PassUse` is kept in the flags there too.

### Hexen-format flags

Bits 0 to 8 are the same as in the Doom format (`LineFlag::Vanilla`). The rest are `HexenLineFlag` (`doomdata.hpp`):

| Bit | `HexenLineFlag` | Becomes |
| --- | --- | --- |
| 9 | `RepeatSpecial` | `LineFlag::RepeatSpecial` |
| 10 to 12 | (a number, read with `HexenLineSpacIndex`) | the activation type, table below |
| 13 | `MonstersCanActivate` | Doom in Hexen only: `LineFlag::MonstersCanActivate` |
| 14 | `BlockPlayers` | Doom in Hexen only: `LineFlag::BlockPlayers` |
| 15 | `BlockEverything` | Doom in Hexen only: `LineFlag::Blocking` and `LineFlag::BlockEverything` |

The Hexen game (`P_TranslateHexenLineFlags`) ignores bits 13 to 15.

| Bits 10 to 12 | Hexen (`P_TranslateHexenLineFlags`) | Doom in Hexen (`P_TranslateZDoomLineFlags`) |
| --- | --- | --- |
| 0 | `Cross` | `Cross` |
| 1 | `Use` | `Use` |
| 2 | `MonsterCross` | `MonsterCross` |
| 3 | `Impact` | `Impact` |
| 4 | `Push` | `Push` |
| 5 | `ProjectileCross` | `ProjectileCross` |
| 6 | `None` | `Use`, and `LineFlag::PassUse` is set |
| 7 | `None` | `Impact` and `ProjectileCross` |

(Values are `LineActivation` enumerators.)

## Variants

| Game / format | Record | Specials |
| --- | --- | --- |
| Doom (Doom format) | `doom_maplinedef_t` | Doom, Boom, MBF21 specials; see [things_and_specials.md](../../../things_and_specials.md#line-specials) |
| Heretic (Doom format) | `doom_maplinedef_t` | Heretic specials |
| Hexen | `hexen_maplinedef_t` | Hexen specials |
| Doom with `BEHAVIOR` ("Doom in Hexen") | `hexen_maplinedef_t` | ZDoom specials; see [doom_in_hexen.md](../../../doom_in_hexen.md) |
| UDMF | none | see [textmap.md](textmap.md) |

## Limits and validation

`P_LoadLineDefs` and `P_CalculateLineDefProperties`:

- The record count is `lump length / record size`, rounded down. An empty lump is not rejected here.
- **Vertex indices are not checked.** An index past the end of `VERTEXES` points outside the vertex array.
- A sidedef index of `0xFFFF` means "none" (`NoSidedef`). Any other index at or past the number of sidedefs is also turned into "none" (debug log: `has out-of-range sidedef number`).
- No front sidedef: sidedef 0 is used instead.
- `TwoSided` set but no back sidedef: the flag is cleared (debug log), except in `demo_compatibility` with the missed-back-side overrun emulation on (`MissedBackSideOverrun`, `g_overflow.cpp`), which keeps the flag so that demos sync. Segs of such a line then get a fake back sector (`GetSectorAtNullAddress`).
- The front sidedef gets the line's special (`side_t::special`), which [SIDEDEFS](sidedefs.md) uses to read texture names differently for specials 242 and 260.

## Quirks

- Doom format, special 260 (translucent middle texture): `P_PostProcessCompatibleLineSpecial` applies the translucency table chosen by the front sidedef to this line (tag 0) or to every line with the same tag.
- Doom in Hexen, special 208 (`TranslucentLine`): `P_PostProcessZDoomLineSpecial` sets the alpha to `arg2 / 256` (clamped to 0..1) for this line (`arg1` = 0) or for the lines with ID `arg1`, then clears the special.
- Each line's length for texturing is rounded to the nearest map unit (`GetTexelDistance`), not down.

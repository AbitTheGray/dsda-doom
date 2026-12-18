# REJECT

A sector-to-sector table that lets the sight check give up early: if the bit for two sectors is set, a thing in one cannot see a thing in the other, and no line-of-sight trace is done.
A node builder or a reject builder makes it; a table of all zeros rejects nothing and is always correct.
The layout is the same in every map format.

Read by: `P_LoadReject` (`p_setup.cpp`), which calls `RejectOverrun` (`g_overflow.cpp`) to pad a short table. Used by `P_CheckSight` and `P_CheckSight_12` (`p_sight.cpp`).

## Name and lookup

- Doom and Hexen formats: found **by position**, marker +9. Neither the name nor the file is checked: whatever lump is at +9, even one from the next file, is the reject table (see [Quirks](#quirks)). It is missing only when there is no lump at +9 at all.
- UDMF: found **by name** among the lumps between `TEXTMAP` and `ENDMAP` (`strncasecmp(..., 8)`, case ignored); the last one wins; optional.
- Write the name `REJECT` in upper case, and keep the lump so that `BLOCKMAP` stays at +10. A lump of size 0 is handled like a missing one (below). See [README.md](README.md#writing-a-map-the-game-accepts).

## Layout

A bit array with no header: one bit for each ordered pair of sectors, `numsectors * numsectors` bits, packed 8 to a byte.

For a thing in sector `s1` looking at a thing in sector `s2` (sector indices, in `SECTORS` order):

| Value | Formula |
| --- | --- |
| Bit number | `pnum = s1 * numsectors + s2` |
| Byte | `pnum >> 3` |
| Bit in the byte | `pnum & 7`, least significant bit first (`1 << (pnum & 7)`) |

A set bit means "cannot see". The size the game needs is `(numsectors * numsectors + 7) / 8` bytes.

## Variants

The layout and the handling are the same in every format. Doom, Heretic and Hexen differ only in the overrun emulation, which is never done in Hexen.

## Limits and validation

`P_LoadReject` and `RejectOverrun`:

| Lump | Result |
| --- | --- |
| Exactly the needed size or larger | Used as it is; bytes past the needed size are ignored. |
| Shorter than needed, not empty | Copied into a buffer of the needed size, the rest filled with `0`, or with `0xFF` when the PrBoom comp option `RejectPadWithFf` is on (the code comment: PrBoom 2.2.5 and 2.2.6 did this). That option is set only during demo playback, by `-reject_pad_with_ff` or by `-emulate` with a version from 2.2.5 up to, not including, 2.4.0 (`prboom_comp`, `e6y.cpp`). Warning: `P_LoadReject: REJECT too short (N<M) - padded`. |
| Missing or empty (no lump at that position, a lump of size 0, or a UDMF map without `REJECT`) | Same padding, from length 0, with no warning: all zeros (or all `0xFF`, as above). |

REJECT overrun emulation (not in Hexen; only with `demo_compatibility`, and only when the overrun is processed, see the `overrun_reject_warn` and `overrun_reject_emulate` settings):

- A short table logs an overflow warning (`ShowOverflowWarning`). It is the "too big or not supported" form when more than 16 bytes are missing or the lump length is not a multiple of 4.
- With emulation on, the first padding bytes (at most 16) are not zeros but what `doom.exe` had in memory right after the lump: the header of the next zone block, as four little-endian 32-bit words:

| Word | Value |
| --- | --- |
| 0 | `((totallines * 4 + 3) & ~3) + 24`, where `totallines` is the number of lines plus the number of lines whose back sector differs from the front sector (from `P_GroupLines`) |
| 1 | 0 |
| 2 | 50 (`PU_LEVEL`) |
| 3 | `0x1d4a11` (the zone ID) |

Padding past those 16 bytes stays `0` (or `0xFF`).

## Quirks

- In the Doom and Hexen formats the lump is taken by position and its name is not checked. A map without a `REJECT` lump has whatever lump follows `SECTORS` read as its reject table, and the table counts as "missing" only when there is no lump at all at that position.
- With the Doom 1.2 complevel the check is done by `P_CheckSight_12`, with the same table layout.

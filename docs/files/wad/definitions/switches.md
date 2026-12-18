# `SWITCHES`

Boom's binary list of switch textures.
Each record pairs the texture of a switch in its off state with the texture of its on state; using the switch swaps one for the other.
Doom and Heretic read it; Hexen has a fixed list.
The engine WAD (`dsda-doom.wad`) carries a default `SWITCHES` with Doom's switches (source: `prboom2/data/lumps/switches.lmp`).

## Read by

| Function | File | What it does |
| --- | --- | --- |
| `P_InitSwitchList` | `p_switch.cpp` | Reads the records into `switchlist`, once at start-up (`P_Init`). |
| `W_GetAnimatedOrSwitchesLump` | `w_wad.cpp` | Chooses the lump, as for [`ANIMATED`](animated.md#which-lump): a PWAD's, then the IWAD's, then the engine WAD's. |
| `P_ChangeSwitchTexture` | `p_switch.cpp` | Swaps the texture when a switch line is used. |

In Heretic, when the chosen lump is the engine WAD's, the built-in table `heretic_alphSwitchList` is used instead.

## Name and lookup

- The lump is found by its name, `SWITCHES`, in the global namespace, with the same rules as [`ANIMATED`](animated.md#which-lump): the last one loaded (case ignored), but the IWAD's instead of the engine WAD's. The IWAD test compares case-sensitively, so an IWAD's lump must be named `SWITCHES` in upper case.
- Only one lump is read; the others are ignored.
- The texture names in the records are looked up in the texture list (`R_CheckTextureNumForName`): case ignored, at most 8 characters compared.

## What a switch does

When a line with a special is used, `P_ChangeSwitchTexture` looks at the line's front side (`sidenum[0]`).
It walks the list in order and, for each texture in it, checks the side's upper, middle and lower texture, in that order; the first match is the switch.
The matched texture is replaced by the other texture of its pair: `name1` becomes `name2` and `name2` becomes `name1`, so a pair works in both directions.
The switch sound is played.
For a special that can be used again, the button is reset after `ButtonTime` (35 tics, one second; `P_StartButton`).
If the front side has no listed texture, `P_ChangeSwitchTexture` returns without changing a texture or playing the sound.

## Layout

The lump is a list of 20-byte records with no header, ended by a record whose `episode` is 0.
The records are read in place through the packed structure `switchlist_t` (`p_spec.hpp`, `static_assert(sizeof(switchlist_t) == 20)`).

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 9 | char[9] | `name1`: texture of the switch when off, NUL-terminated. |
| 9 | 9 | char[9] | `name2`: texture of the switch when on, NUL-terminated. |
| 18 | 2 | int16 LE | `episode`: the smallest game the switch belongs to (below); 0 ends the list. |

## The `episode` field

`P_InitSwitchList` works out the game's level from `gamemode`:

| `gamemode` | Level |
| --- | --- |
| `Shareware` and any other | 1 |
| `Registered`, `Retail` | 2 |
| `Commercial` | 3 |

A record is used when its `episode` is at most that level, so 1 = every game, 2 = registered Doom and Doom II, 3 = Doom II only.
A record with a larger `episode` is skipped, not treated as the end.
The terminator is only seen when it is reached; a 0 is always at most the level, so it always ends the list.

In Hexen the same structure holds the built-in `hexen_alphSwitchList`, where `episode` is a sound number; Hexen never reads a `SWITCHES` lump.

## Writing a lump

- Write each record as 20 bytes: two 9-byte names, padded with zero bytes, then a little-endian 16-bit `episode`, with no padding.
- Only the first 8 characters of a name are used, and any case works.
- Put the "off" texture first by convention; the swap works both ways, so the order of the two names does not change what happens.
- Use `episode` 1 for a switch every game should have, 3 for Doom II only.
- End the list with a record whose `episode` is 0 (20 zero bytes, as the engine's lump does).

## Limits and validation

| Case | Result |
| --- | --- |
| More records | No limit: the list grows by doubling from 8. |
| A texture name that does not exist | Warning `P_InitSwitchList: unknown texture ...`; the pair is left out if either name is unknown. |
| No terminator | Not checked: the code reads on past the end of the lump. |

## Quirks

- A negative `episode` is at most any level, so the record is used in every game.

## Checked against

The engine WAD's `SWITCHES` (`dsda-doom.wad`, equal to `prboom2/data/lumps/switches.lmp`, 820 bytes) decodes with this layout: 40 records (19 with episode 1, 10 with episode 2, 11 with episode 3), then a terminator record of 20 zero bytes.

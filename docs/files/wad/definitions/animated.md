# `ANIMATED`

Boom's binary list of animated flats and wall textures.
Each record names the first and the last picture of a cycle and how many tics each picture is shown; the cycle is every flat or texture between the two, in WAD or texture-list order.
Doom and Heretic read it; Hexen uses [`ANIMDEFS`](animdefs.md) instead.
The engine WAD (`dsda-doom.wad`) carries a default `ANIMATED` with Doom's animations (source: `prboom2/data/lumps/animated.lmp`).

## Read by

| Function | File | What it does |
| --- | --- | --- |
| `P_InitPicAnims` | `p_spec.cpp` | Reads the records into the `anims` list, once at start-up (`P_Init`). Returns at once when the map format uses `ANIMDEFS` (Hexen). |
| `W_GetAnimatedOrSwitchesLump` | `w_wad.cpp` | Chooses the lump (below). |
| `P_UpdateSpecials` | `p_spec.cpp` | Advances the animations every tic. |

## Which lump

The lump is found by its name, `ANIMATED`, in the global namespace (not between markers).
Only one lump is read; every other `ANIMATED` lump is ignored.

`W_GetAnimatedOrSwitchesLump` takes the last `ANIMATED` lump loaded (`W_CheckNumForName`: case ignored, at most 8 characters compared).
If that one is the engine WAD's, it takes the IWAD's `ANIMATED` instead, if the IWAD has one (the first one in the directory).
So the order is: a PWAD's (or anything loaded after the engine WAD), then the IWAD's, then the engine WAD's.

The two extra tests compare case-sensitively, unlike the first lookup:

- "The engine WAD's" means a lump from a file whose name ends in `dsda-doom.wad`, in that case (`W_LumpNumInPortWad`, `strcmp`).
- The IWAD's lump is searched with `strncmp` over 8 characters, so it must be named `ANIMATED` in upper case. A lower-case `animated` in the IWAD is not found there, and the engine WAD's lump is used.

In Heretic, when the chosen lump is the engine WAD's (a Doom list), the built-in table `heretic_animdefs` in `p_spec.cpp` is used instead.

The names inside the records are looked up like this:

| Record | Lookup | Case |
| --- | --- | --- |
| Texture (`istexture` not 0) | `R_CheckTextureNumForName`, `R_TextureNumForName`: the texture list built from `TEXTURE1`/`TEXTURE2` | Ignored; at most 8 characters compared. |
| Flat (`istexture` 0) | `W_LumpNameExists2`, `R_FlatNumForName`: the flat namespace (`F_START`...`F_END`); the last flat of that name wins | Ignored; at most 8 characters compared. |

## Layout

The lump is a list of 23-byte records with no header, ended by a record whose first byte is `0xFF` (-1).
The records are read in place through the packed structure `animdef_t` (`p_spec.cpp`, `static_assert(sizeof(animdef_t) == 23)`).

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 1 | int8 | `istexture`: 0 = flat, any other value except -1 = wall texture, -1 = end of the list. |
| 1 | 9 | char[9] | `endname`: the **last** picture of the cycle, NUL-terminated. |
| 10 | 9 | char[9] | `startname`: the **first** picture of the cycle, NUL-terminated. |
| 19 | 4 | int32 LE | `speed`: tics per picture. |

Note the order: the last picture comes before the first.
The terminator only needs its first byte; the engine's own lump ends with the four bytes `FF FF FF FF` after its 22 records (510 bytes in all).

## Meaning of a record

- The cycle is `startname` to `endname`: for flats, every flat lump between them; for textures, every texture between them in the texture list.
  The count is `endnumber - startnumber + 1`.
- If `startname` does not exist the record is skipped (the comment says "different episode?"). A missing texture `endname` stops the game (`R_TextureNumForName`); a missing flat `endname` is replaced by the number of the engine's `-N0_TEX-` flat (`R_FlatNumForName`), which gives a wrong count.
- Every `speed` tics the pictures move on by one: picture *i* of the cycle shows picture `(leveltime / speed + i) % count`.
  Every picture in the cycle is animated, not only the first: a wall or floor that uses any of them takes part (`texturetranslation`, `flattranslation`, set in `P_UpdateSpecials`).
  The animation follows the level time, so all surfaces with the same cycle show the same picture.
- The order of the pictures is the order of the flat namespace (flats) or of the texture list (textures). For a flat cycle, the flats from `startname` to `endname` must be next to each other in the WADs; for a texture cycle, next to each other in `TEXTURE1`/`TEXTURE2`.

## Writing a lump

- Write each record as 23 bytes: one signed byte, two 9-byte names and a little-endian 32-bit `speed`, with no padding.
- Pad each name with zero bytes. Only the first 8 characters are used, and any case works.
- Put the last picture first (`endname`), then the first picture (`startname`).
- End the list with a byte `0xFF`; only that byte is read. The engine's lump ends with the four bytes `FF FF FF FF`.
- Use a `speed` of 1 or more, and put `endname` at or after `startname` (two or more pictures to animate; one is accepted but does not change); see [Limits and validation](#limits-and-validation).
- Name the lump `ANIMATED` in upper case, so that an IWAD's lump is also found by the case-sensitive IWAD test above.

## Variants

| Game | Source of the list |
| --- | --- |
| Doom | The chosen `ANIMATED` lump; there always is one, in the engine WAD. |
| Heretic | A PWAD's or the IWAD's `ANIMATED`; otherwise `heretic_animdefs`. |
| Hexen | Not read (`map_format.animdefs`). |

## Limits and validation

| Case | Result |
| --- | --- |
| More records | No limit: the list grows by doubling from 32 (`MaxAnimations`). |
| Fewer than 1 picture (`endname` before `startname`) and `speed` below 65536 | Game stops: `P_InitPicAnims: bad cycle from ... to ...`. |
| Exactly 1 picture (`endname` equal to `startname`) | Accepted: the check is skipped when the count is 1 (`numpics != 1`). The picture never changes. |
| `speed` 0 | Game stops: `... animation cannot have speed 0`. |
| No terminator | Not checked: the code reads on past the end of the lump. |

## Quirks

- A `speed` of 65536 or more skips the "bad cycle" check (a comment calls these SMMU swirling flats). The record is still added; such flats are not made to swirl here, they cycle very slowly or, with a count below 1, not at all.
- The terminator test compares `istexture` with `LUMP_NOT_FOUND`, which is also -1.
- A texture name that starts with `-` is not looked up: `R_CheckTextureNumForName` returns texture 0 (`NO_TEXTURE`) for it, so such a record is not skipped as missing.

## Checked against

The engine WAD's `ANIMATED` (`dsda-doom.wad`, equal to `prboom2/data/lumps/animated.lmp`) decodes with this layout: 22 records (9 flats, 13 textures, all with speed 8), then the terminator.

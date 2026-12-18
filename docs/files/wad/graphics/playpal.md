# PLAYPAL

`PLAYPAL` holds the game's 256-colour palettes, one after another.
Palette 0 is the normal one; the others tint the screen for damage, item pick-ups and power-ups.
Every picture, flat and table in the game is made of indices into these palettes.

## Read by / written by

Nothing writes the lump; the game only reads it.

| Function | File | Role |
| --- | --- | --- |
| `V_GetPlaypal`, `V_GetPlaypalCount` | `v_video.cpp` | Copy the lump of the current palette set into memory; count its palettes. |
| `I_UploadNewPalette` (through `V_SetPalette`, `I_SetPalette`) | `SDL/i_video.cpp` | Software renderer: passes every colour through [`GAMMATBL`](gammatbl.md) and sets the screen palette. |
| `gld_SetPalette`, `gld_AddColormapToTexture`, `gld_LookupIndexedColor` | `gl_main.cpp`, `gl_texture.cpp` | OpenGL: remembers the palette number and builds textures from palette + gamma. |
| `dsda_InitPlayPal` | `dsda/palette.cpp` | Finds the transparent colour and the darkest and lightest colours (see below). |
| `dsda_GenerateTranMap`, `dsda_CalculatePlaypalCksum` | `dsda/tranmap.cpp` | Translucency tables; see [tranmap.md](tranmap.md). |
| `dsda_GenerateCRTable` | `dsda/cr_table.cpp` | Text colour ranges; see [color-tables.md](color-tables.md). |

## Name and lookup

All palette lumps are global lumps found by name: the first 8 characters, case ignored, the last lump of the name wins (see [the WAD page](../README.md#lump-names-and-lookups)).

| Name | Found by | Missing |
| --- | --- | --- |
| `PLAYPAL` | `W_GetNumForName` (`V_GetPlaypal`, and the translucency and text colour code) | Fatal. |
| `PLAYPAL1`...`PLAYPAL9` | `W_CheckNumForName` while cycling (`dsda_CyclePlayPal`): a missing one is skipped. | Skipped. |
| `E2PAL`, the UMAPINFO `endpalette` name | `dsda_InitPlayPal` checks it with `W_CheckNumForName` (a missing one leaves the set without colour data); when the end picture selects the set, the software renderer's `I_UploadNewPalette` reads it with `W_GetNumForName`. | Fatal when read by the software renderer; the OpenGL path was not followed. |

The current set is read once and kept in memory (`V_GetPlaypal` copies it); a lump is chosen when its set is first used.

## Layout

The lump is a list of palettes with no header.
The number of palettes is the lump length divided by 768 (`PALETTE_SIZE`), rounded down.

One palette:

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 768 | uint8[256][3] | 256 colours, each as red, green, blue, 0...255. |

Palette n starts at offset n × 768.

## Palette numbers

The palette numbers are chosen by `ST_doPaletteStuff` (`st_stuff.cpp`) in Doom and `SB_PaletteFlash` (`heretic/sb_bar.cpp`) in Heretic and Hexen.
Each effect has a block of palettes (the constants in `heretic/sb_bar.hpp`, and `RadiationPalette` in `st_stuff.cpp`); the formulas do not reach every palette of a block.

| Effect | Game | Block | Palettes the code selects |
| --- | --- | --- | --- |
| None | All | 0 | 0 |
| Damage (Doom: also berserk) | All | 1...8 | 2...8, more for more damage; in Doom 1...4 while the menu is open. |
| Item pick-up | All | 9...12 | 10...12 |
| Radiation suit; damage in Chex Quest | Doom | 13 | 13 |
| Poison | Heretic and Hexen | 13...20 | 14...20 |
| Frozen player | Heretic and Hexen | 21 | 21 |
| The cleric's holy weapon firing (`A_CHolyAttack`, `A_CHolyPalette` in `p_pspr.cpp`) | Hexen | 22...24 | 22...24 |
| The mage's staff firing (`A_MStaffAttack`, `A_MStaffPalette` in `p_pspr.cpp`) | Hexen | 25...27 | 25...27 |

Poison and ice are tested by the code shared by Heretic and Hexen; whether Heretic ever sets them was not checked.
So a Doom palette lump needs at least 14 palettes and a Hexen one 28.
Only a build with `RANGECHECK` checks the number against the count (`I_UploadNewPalette: Palette number out of range`).

## Palette sets

Besides `PLAYPAL`, the code knows other lumps with the same layout (`playpal_data` in `dsda/palette.cpp`).
One set is current at a time.

| Lump | Used when |
| --- | --- |
| `PLAYPAL` | Always, unless one of the others is selected. |
| `PLAYPAL1`...`PLAYPAL9` | Chosen with the "cycle palette" input (`InputId::CyclePalette`, handled in `m_menu.cpp`): `dsda_CyclePlayPal` steps to the next of `PLAYPAL`, `PLAYPAL1`...`PLAYPAL9` that exists. |
| `E2PAL` | Heretic, the end picture of episode 2 (`heretic/f_finale.cpp`). |
| The UMAPINFO `endpalette` lump | The end picture of a UMAPINFO episode (`dsda/mapinfo/u.cpp`). |

Translucency tables and text colour ranges are always computed from palette 0 of `PLAYPAL`, whatever set is current.

## Transparent and extreme colours

`dsda_InitPlayPal` looks, for each set, for the first pair of colour indices i < j with the same RGB value and the same entry in all 32 rows of `COLORMAP`.
Index i becomes the "transparent" value of decoded patches, and real pixels of colour i are stored as j (see [patch.md](patch.md)).
If there is no such pair, 255 is the transparent value and no pixel is rewritten.

It also records the darkest and the lightest index, by the CIELAB lightness L* of each colour (`dsda_PaletteEntryLightness`).

## Variants

The layout is the same in all games.
In Hexen, the finale's palette fade code that read `playpal` (`InitializeFade` in `hexen/f_finale.cpp`) is commented out, so it reads nothing.

## Limits and validation

- A missing `PLAYPAL` is fatal (`W_GetNumForName` in `V_GetPlaypal`).
- The length is not checked: a lump shorter than 768 bytes, or shorter than the palette numbers above need, is read past its end.

## Checked against

Code only: no file in the repository contains a `PLAYPAL`.

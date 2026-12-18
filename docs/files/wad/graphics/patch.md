# Patch (picture) format

A patch is a picture stored column by column.
Each column is a list of *posts*: runs of opaque pixels with a start row; rows not covered by a post are transparent.
Patches are used for sprites, the patches that wall textures are built from, and all 2D graphics: menu graphics (`M_*`), the status bar (`ST*`, Heretic and Hexen bar graphics), the HUD fonts (`STCFN*`, `FONTA*`, `DIG*` in `dsda/font.cpp`), intermission and finale pictures.

## Name and lookup

Patches have no marker or namespace of their own: the code names every patch it draws.

- **2D graphics** are found by name in the global namespace, by `W_GetNumForName` (through `V_DrawNamePatch`, `V_NamePatchWidth`, `R_SetPatchNum`, `R_PatchByName`, ...). The general rules of [the WAD page](../README.md#lump-names-and-lookups) apply: the first 8 characters, case ignored, the last lump of the name wins, and a missing name stops the game. A few callers test the name first (`W_CheckNumForName`, `W_LumpNameExists`) and draw nothing when it is missing, such as the intermission level names below.
- A lump between `S_START`/`S_END` or `F_START`/`F_END` is not in the global namespace, so these lookups do not find it. Only the code noted below reads 2D graphics from the sprite namespace.
- **Wall patches** are found through `PNAMES`; see [textures.md](textures.md#patches).
- **Sprites** are found by their name pattern in the sprite namespace; see [sprites.md](sprites.md).
- Raven fonts and some Heretic and Hexen bar graphics are found **by position**: one lump is looked up by name, and the others are the lumps after it in the merged directory, whatever their names (see [Lumps found by position](#lumps-found-by-position)).

Fixed names (`STBAR`, `M_DOOM`, `TITLEPIC`, ...) are spread over the menu, status bar, intermission and finale code and are not listed here.
The names the code builds from a pattern are:

| Pattern | Range | Code | Use |
| --- | --- | --- | --- |
| `STCFNnnn` | nnn = character code 033...096, three digits | `dsda_InitFont` (`dsda/font.cpp`) | Doom HUD font, `!` to `` ` ``. |
| `DIGnnn` | 033...126 | `dsda_InitFont` | Extended HUD font. In Doom it also gives characters 097...126 of the HUD font, and in Heretic and Hexen 091...126. |
| `FONTAnn` | nn = character code − 32: 01...58 | `dsda_InitFont` | Heretic and Hexen HUD font, `!` to `Z`. |
| `STTNUM0`...`STTNUM9`, `STYSNUM0`...`STYSNUM9`, `STTPRCNT` | | `ST_loadGraphics` (`st_stuff.cpp`) | Doom status bar numbers. |
| `STKEYS0`...`STKEYS8` | | `ST_loadGraphics` | Keys: three cards, three skulls, then three for a card and skull of one colour together (`STKEYS6`...`STKEYS8` are in the engine WAD). |
| `STGNUM2`...`STGNUM7` | | `ST_loadGraphics` | Grey weapon numbers. |
| `STFSTpn`, `STFTRp0`, `STFTLp0`, `STFOUCHp`, `STFEVLp`, `STFKILLp`; `STFGOD0`, `STFDEAD0`, `STFB0` | p = pain level 0...4, n = 0...2 | `ST_loadGraphics` | Doom status bar face. |
| `WINUM0`...`WINUM9` | | `WI_loadData` (`wi_stuff.cpp`) | Intermission numbers. |
| `WIAeaaff` | e = episode − 1 (0...2), aa = animation, ff = frame, two digits each | `WI_loadData` | Doom 1 intermission animations. |
| `WILVem` | e = episode − 1, m = map − 1: `WILV00` is E1M1 | `WI_levelNameLump` | Level name on the intermission screen (not Doom II). Skipped when missing. A UMAPINFO `levelpic` replaces it. |
| `CWILVnn` | nn = map − 1, two digits: `CWILV00` is MAP01 | `WI_levelNameLump` | The same for Doom II (`GameMode::Commercial`). |
| `WIMAPe` | e = episode − 1 | `WI_slamBackground` (`wi_stuff.cpp`) | Intermission background, unless the map definition lumps give an enter or exit picture (`dsda_EnterPic`, `dsda_ExitPic`). `INTERPIC` is used instead for Doom II, for a negative episode, and for episode 4 and later of Ultimate Doom (`GameMode::Retail`). |
| `END0`...`END6` | stage 0...6, one after another | `F_BunnyScroll` (`f_finale.cpp`) | Drawn in the middle of the bunny scroll after Doom episode 3, only if all seven exist (`W_CheckNumForName`). |
| `AMMNUM0`...`AMMNUM9` (Doom), `SMALLIN0`...`SMALLIN9` (Heretic, Hexen) | one lump per digit | `AM_setMarkParams` (`am_map.cpp`) | Automap mark numbers, found by name. |
| `MAPEe` | e = episode | `heretic/in_lude.cpp` | Heretic intermission world map. |

Patches set with `R_SetPatchNum` (the fonts and the status bar, at start-up; the intermission numbers and animations, when the intermission starts) are decoded at that moment, so a missing or malformed one stops the game then.

### Lumps found by position

Heretic and Hexen find these with `W_GetNumForName` on the first name and add an offset.
The lumps used are whatever follows that lump in the merged directory; their own names are not looked at.
A PWAD that replaces one of them must replace the whole run in the same order, after (or in place of) the named lump.

| Named lump | Lump used | Code |
| --- | --- | --- |
| `FONTA_S` | Character c (upper-cased, 33 or more): `FONTA_S` + 1 + (c − 33). In the menus (`MN_SafeFontALump`) an offset above 58 uses the first; the finale and intermission code have no such clamp. | `MN_DrTextA`, `MN_TextAWidth` (`heretic/mn_menu.cpp`); finale text (`heretic/f_finale.cpp`, `hexen/f_finale.cpp`); `hexen/in_lude.cpp` |
| `FONTAY_S` (Hexen) | The same, yellow, with no clamp. | `MN_DrTextAYellow` (`heretic/mn_menu.cpp`) |
| `FONTB_S` | Character c: `FONTB_S` + 1 + (c − 33), with no clamp. | `MN_DrTextB` (`heretic/mn_menu.cpp`), `heretic/in_lude.cpp` |
| `FONTB16` | Digit d: `FONTB16` + d. | `heretic/in_lude.cpp`, `heretic/sb_bar.cpp` |
| `IN0`, `SMALLIN0`, `inred0` (Hexen) | Digit d: + d. | `heretic/sb_bar.cpp` |
| `LIFEGEM0` (Heretic) | + player number in a net game; `LIFEGEM2` by name in single player. | `SB_Init` |
| `lifegem` (Hexen) | + 8 × (class − 1) + player number; + 1 in single player. | `SB_SetClassData` |
| `wpslot0`, `wpfull0`, `wpiecef1`, `wpiecef2`, `wpiecef3`, `chain` (Hexen) | + class − 1 (fighter 0, cleric 1, mage 2). | `SB_SetClassData` |
| `keyslot1` (Hexen) | + key 0...10. | `DrawKeyBar` |
| `armslot1` (Hexen) | + armour piece 0...3. | `DrawKeyBar` |
| `useartia` | + 0...3: the artifact-use flash, 4 frames. | `DrawMainBar`, `Hexen_DrawMainBar` |
| `FACEA0`, `FACEB0` (Heretic) | + player number. | `heretic/in_lude.cpp` |
| `M_SKL00` (Heretic) | + frame 0...17: the spinning skulls of the main menu. | `MN_DrawMainMenu` |
| `FBULA0` (Hexen), in the **sprite** namespace | + frame 0...6. | `Hexen_MN_DrawMainMenu` |
| `chessc` (Hexen) | + class − 2: the lump before `chessc` for the fighter, `chessc` for the cleric, the lump after it for the mage. | `hexen/f_finale.cpp` |

The HUD font (`dsda/font.cpp`) finds `FONTAnn` by name, while the menus and finales find the same pictures by position after `FONTA_S`.
So a PWAD that replaces only `FONTA33` by name changes the HUD but not the menus.

## Read by / written by

Nothing writes patches; the game only reads them.

| Function | File | Role |
| --- | --- | --- |
| `R_IsPatchLump` | `r_patch.cpp` | Checks that a lump looks like a patch. |
| `createPatch` (through `R_PatchByNum`) | `r_patch.cpp` | Decodes a patch into the in-memory `rpatch_t`, on its first use. |
| `createTextureCompositePatch` (through `R_TextureCompositePatchByNum`) | `r_patch.cpp` | Decodes the patches of a wall texture; see [textures.md](textures.md). |
| `V_DrawMemPatch`, `V_DrawNumPatch`, `V_DrawNamePatch` | `v_video.cpp` | Draw a decoded patch on the screen. |
| `V_GetPatchColor` | `v_video.cpp` | Reads the raw lump to average its colour (status bar side fill, `R_FillBackColor` in `r_draw.cpp`). |
| `dsda_CalculateFontBounds` | `dsda/cr_table.cpp` | Reads the raw font reference lump; see [color-tables.md](color-tables.md). |

All renderers (software and OpenGL) use the decoded `rpatch_t`; only the last two functions walk the raw lump themselves.

## Layout

Header, at the start of the lump (`patch_t` in `r_patch.cpp`):

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 2 | int16 | `width`: number of columns. |
| 2 | 2 | int16 | `height`: number of rows. |
| 4 | 2 | int16 | `leftoffset`: how far the origin is from the left edge. |
| 6 | 2 | int16 | `topoffset`: how far the origin is from the top edge. |
| 8 | 4 × `width` | uint32[`width`] | `columnofs`: offset of each column, from the start of the lump. |

A column is a list of posts, ended by a byte `0xFF` where the next post would start.
One post:

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 1 | uint8 | `topdelta`: first row of the post (see tall patches below); `0xFF` ends the column. |
| 1 | 1 | uint8 | `length`: number of pixels. |
| 2 | 1 | uint8 | Unused; the code skips it. |
| 3 | `length` | uint8[`length`] | Pixels, as palette indices, from top to bottom. |
| 3 + `length` | 1 | uint8 | Unused; the code skips it. |

The next post starts at offset 4 + `length` from this one.

### What a writer may do

Every reader (`createPatch`, `getPatchIsNotTileable`, `V_GetPatchColor`, `dsda_CalculateFontBounds`) reaches a column only through `columnofs[x]` and then walks its posts by `4 + length`. So:

- **Pad bytes:** the byte after `length` and the byte after the pixels are never read; any value is accepted.
- **Column order:** the column bodies may be stored in any order; nothing assumes that column x + 1 follows column x.
- **Shared columns:** several entries of `columnofs` may hold the same offset; each column is decoded from the same bytes on its own. Identical columns can be stored once.
- **Unused bytes:** bytes that no column reaches (between bodies or after the last one) are never read, and the lump length is not checked against the data, only against `columnofs` (see [Limits and validation](#limits-and-validation)).
- **Empty column:** a single `0xFF` byte.
- **Post order:** posts must go from top to bottom. A post whose `topdelta` is not greater than the previous post's start row is read as relative to it (see the tall patches in [Unusual patches](#unusual-patches)), so for a patch up to 255 rows high each `topdelta` must be greater than the one before. A `length` of 0 is allowed; it adds an empty post.
- **Size:** a patch written this way is at least 4 × `width` + 9 bytes (header, column table and one `0xFF`), which always passes the size tests (13 bytes or more, and `width` < length / 4).

When a patch is drawn without `PatchTranslation::NoOffset`, its top-left corner goes to (x − `leftoffset`, y − `topoffset`).
A sprite drawn mirrored uses `width` − `leftoffset` instead of `leftoffset` (`R_ProjectSprite` in `r_things.cpp`).

## Variants

The format is the same in Doom, Heretic and Hexen; the code has no game-specific patch handling apart from the `M_THERMM` and sky cases mentioned on this page and in [textures.md](textures.md).

## Limits and validation

`R_IsPatchLump` accepts a lump when all of these hold:

- it is at least 13 bytes long (header, one column offset and one `0xFF`);
- `width` and `height` are both from 1 to 16384;
- `width` < length / 4 (integer division);
- every `columnofs` entry is at least 8 + 4 × `width` (after the column table) and less than the lump length.

`createPatch` stops the game with `createPatch: Unknown patch format NAME.` when a lump fails this check.
This happens when the lump is first decoded: on its first use, or when `R_SetPatchNum` runs for it (see [Name and lookup](#name-and-lookup)).

Not checked: that posts and their pixels stay inside the lump, and that every column has its `0xFF`.
A column that runs off the end of the lump is read past it.

## Unusual patches

| Case | What the code does |
| --- | --- |
| Tall patches (taller than 255 rows) | `createPatch` keeps the absolute row of the previous post. If a post's `topdelta` is not greater than that row, it is taken as relative and added to it; otherwise it is the absolute row. (Commented in the code as support for DeePsea's tall patches.) Texture composition uses the same rule. |
| Post running past the bottom | Cut to end at `height`. A post that starts at or below `height` gets no pixels, but still takes a slot (an empty post) in the decoded column. |
| Negative offsets | Allowed; the offsets are signed. |
| Column index out of range when drawing | `R_GetPatchColumn` wraps the index (modulo `width`) for a tileable patch and clamps it to the first or last column for a patch marked `IsNotTileable` (see below). |
| `M_THERMM` in OpenGL | A width above 8 is reduced by one, so the menu slider middle is 8 columns wide like in the software renderer. |
| Wide patches | With the `center` argument, a patch wider than 320 with `leftoffset` 0 is centred (`V_DrawMemPatch`). |
| Patch that does not fit on the screen | Unscaled drawing: if the patch would leave the screen vertically, it is not drawn and a warning `V_DrawMemPatch8: Patch ... exceeds LFB` is logged; horizontally it is clipped. Scaled drawing clips every post to the screen. |
| PNG lump used as a patch | Not decoded. In `PNAMES` it is replaced by the sprite `TNT1A0` (see [textures.md](textures.md)); anywhere else it fails `R_IsPatchLump` and is fatal. |
| Sprite lumps of 8 bytes or less | Dropped from the sprite namespace when the markers are merged (`W_CoalesceMarkedResource` in `w_wad.cpp`). |

## Quirks

- **Tileable or not.** `getPatchIsNotTileable` marks a patch not tileable when a column has more than one post, or a column's first post starts at another row than column 0's first post. A count of "corners" can override this: if it is exactly 4, the patch is tileable. The count goes up by at most one per post, for a post in the first or last column that starts at row 0 or reaches the bottom (checked in that order). So a single full-height post in the first and in the last column counts 2, not 4; only patches with several posts in those columns reach 4 (and more than 4 does not count).
- **Transparent colour.** The decoded picture is a full `width` × `height` block of pixels. Rows not covered by a post are filled with a "transparent" palette index chosen from `PLAYPAL` (see [playpal.md](playpal.md)). Real pixels of that index are rewritten to an identical duplicate colour, when the palette has one (`StorePixel`).
- **Filled edges.** `FillEmptySpace` then copies neighbouring colours into transparent pixels next to opaque ones (up to 8 passes) and copies the top row into a transparent bottom row and back; if any pixel was transparent, the patch is flagged `HasHoles`. This changes only pixels outside the posts. The code's comments say it removes artifacts around weapon sprites (the chainsaw) and a wrong row at the top of the firing chaingun.
- **Average colour of an empty patch.** `V_GetPatchColor` divides the summed colours by the number of pixels it read, with no check for 0; a patch with no pixels in the columns it reads (all columns, or for a patch wider than 32 only columns 0 to 16 and the last 16) divides by zero.
- **Edge slopes.** Each decoded post records whether its top and bottom edge should slope, from the columns beside it (`getColumnEdgeSlope`), for the smoothed masked edges. That check uses the raw `topdelta` without the tall-patch rule.

## Checked against

`dsda-doom.wad`: all 206 patch lumps (fonts, menu graphics, crosshairs, status bar keys, sprites) pass the `R_IsPatchLump` rules and decode with the post layout above; none uses tall posts or posts past the bottom.
`TNT1A0` is the smallest possible patch, 13 bytes: `01 00 01 00 00 00 00 00 0c 00 00 00 ff` (1×1, one empty column).

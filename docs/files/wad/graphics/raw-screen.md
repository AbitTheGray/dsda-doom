# Raw full-screen pictures

Heretic and Hexen store their title, help, credit and end pictures as raw 320×200 blocks of palette indices instead of patches.
`V_DrawRawScreen` draws them; it also accepts a patch in the same lump, which lets a PWAD supply a wide picture.

## Read by / written by

`V_DrawRawScreen` and `V_DrawRawScreenSection` in `v_video.cpp` (software), `gld_FillRaw` in `gl_main.cpp` (OpenGL).

| Lumps | Caller |
| --- | --- |
| The demo loop pages (`pagename`) | `D_PageDrawer` (`d_main.cpp`), Heretic and Hexen. |
| `HELP1`, `HELP2`, `CREDIT`, and `ORDER` (Heretic shareware) | `heretic/mn_menu.cpp` |
| `TITLE`, `FINAL1`, `FINAL2`, `E2END`, `ORDER`, `CREDIT`, the UMAPINFO end picture | `heretic/f_finale.cpp` |
| `FINALE1`, `FINALE2`, `FINALE3` | `hexen/f_finale.cpp` |
| `INTERPIC` | `hexen/in_lude.cpp` |
| `TITLEPIC` | `f_finale.cpp` and `dsda/mapinfo/u.cpp`: the title shown after an end picture that had its own palette. A `TITLEPIC` that passes the patch check is drawn as a patch (see below). |

## Name and lookup

The names are fixed in the callers above (or come from UMAPINFO for the end picture).
`V_DrawRawScreenSection` finds the lump with `W_CheckNumForName`: the global namespace, the first 8 characters, case ignored, the last lump of the name.
There are no markers; the picture is told apart from a patch only by its contents (see [Patches instead](#patches-instead)).

## Layout

The lump has no header:

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | width × 200 | uint8[200][width] | Palette indices, row by row. |

The picture is always 200 rows high; its width is the lump length divided by 200 (320 for a 64000-byte lump).
A wider picture is centred.

## Patches instead

If the lump passes `R_IsPatchLump` (see [patch.md](patch.md)), it is drawn as a patch, scaled to the screen, instead of as raw data (the code comment: "custom widescreen assets are a different format").
Note that `R_IsPatchLump` is only a plausibility check: a raw picture whose first bytes happen to look like a patch header and column table would be drawn as a patch.

## Variants

Heretic's end scroll draws parts of `FINAL1` and `FINAL2` together with `V_DrawRawScreenSection`, starting `FINAL2` at byte (200 − y) × width.

## Limits and validation

- The lump is found with `W_CheckNumForName`, and the result is not checked: for a missing lump `V_DrawRawScreenSection` passes −1 to `W_LumpLength`, which reads the entry before the first in `lumpinfo` (out of bounds; from the code).
- Only the length is used to get the width; a length that is not a multiple of 200 leaves the remainder unused.

## Checked against

Code only: no file in the repository contains these lumps.

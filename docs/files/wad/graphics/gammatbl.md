# GAMMATBL

`GAMMATBL` holds five brightness curves, one per gamma level (`usegamma`, 0...4).
Each curve maps a colour component of the palette (0...255) to the value sent to the screen.
The lump comes from the engine WAD; it is not an IWAD lump.

## Read by / written by

| Function | File | Role |
| --- | --- | --- |
| `I_UploadNewPalette` | `SDL/i_video.cpp` | Software renderer: puts every red, green and blue value of the palette through the curve. |
| `gld_AddColormapToTexture`, `gld_AddIndexedSkyToTexture` | `gl_texture.cpp` | OpenGL indexed light mode: applies the curve when building colormap and sky textures. |
| `gld_LookupIndexedColor` | `gl_main.cpp` | OpenGL indexed light mode: applies the curve to single colours (lines, ...). |

## Name and lookup

The lump is looked up only in the namespace between `B_START` and `B_END` (`W_CheckNumForName2(..., LumpNamespace::Prboom)`); a `GAMMATBL` outside these markers is not found.
The name is compared over 8 characters, case ignored; the `B_` blocks of all WADs are merged, and the lump later in the block (from the WAD loaded later) wins.
So a PWAD can replace the engine WAD's table only with its own `B_START` ... `GAMMATBL` ... `B_END`.

## Layout

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 5 × 256 | uint8[5][256] | Curve g at offset g × 256; entry v is the output for input value v. |

The curve used is number `usegamma` (configuration key `usegamma`, 0...4).

## Variants

Same in all games.

## Limits and validation

- The size is not checked.
- If the lump is missing, the readers do not check the result of the lookup and use lump number −1 (no message). The engine WAD always provides the lump.

## Checked against

`dsda-doom.wad` (and `prboom2/data/lumps/gammatbl.lmp`): 1280 bytes, five curves.
Every curve never decreases and ends at 255.
Curve 0 is not the identity: inputs 0...127 give the input + 1, and inputs 128...255 give the input itself.
The first values of curves 1 to 4 are 2, 4, 8 and 16.

# Graphics lumps

The pictures, palettes and lookup tables that the renderers and the menus draw with.
Most pictures are *patches* (a column format with transparency); floors and ceilings are *flats* (a raw 64×64 block).
The rest are tables: palettes, light tables, translucency tables, a gamma table, trigonometry tables and colour translations.

Each page below is written from the code in `prboom2/src`.
Where a page says "checked against", the layout was decoded with a script from a real file in the repository (mostly the engine WAD `dsda-doom.wad`, built from `prboom2/data`).
The repository holds no IWAD data, so `PLAYPAL`, `COLORMAP`, `TEXTURE1`/`TEXTURE2`, `PNAMES`, `TRANMAP` and `ENDOOM` are described from the code only.

## How the lumps are found

Most graphics are found by name in the global namespace, with the last lump of a name winning.
Five groups live between marker lumps instead, and are looked up only inside their namespace:

| Markers | Namespace | What is inside | Page |
| --- | --- | --- | --- |
| `S_START` ... `S_END` | Sprites | Sprite frames (patches). | [sprites.md](sprites.md) |
| `F_START` ... `F_END` | Flats | Flats. | [flat.md](flat.md) |
| `C_START` ... `C_END` | Colormaps | Extra Boom colormaps. | [colormap.md](colormap.md) |
| `B_START` ... `B_END` | Prboom | Engine tables: `GAMMATBL`, `SINETABL`, `TANGTABL`, `TANTOANG`, the automap icons, ... | [gammatbl.md](gammatbl.md), [trig-tables.md](trig-tables.md), [other-images.md](other-images.md) |
| `HI_START` ... `HI_END` | Hires | Moved into their own namespace, but nothing reads them. | [other-images.md](other-images.md) |

A doubled first letter is also accepted for the one-letter markers (`SS_START`, `FF_END`, ...); the engine WAD uses `SS_START`/`SS_END` and `FF_START`/`FF_END`.
How the markers are merged across WADs (`W_CoalesceMarkedResource` in `w_wad.cpp`) is described in [../README.md](../README.md#namespaces-and-marker-lumps).
When the markers are merged, sprite lumps of 8 bytes or less are dropped.

Exceptions to "found by name, case ignored, the last one wins", each described on its page:

- Sprite lumps are matched by their first four characters byte for byte, so case matters ([sprites.md](sprites.md#name-and-lookup)).
- Texture names in `TEXTURE1`/`TEXTURE2`: the first definition of a name wins ([textures.md](textures.md#name-and-lookup)).
- Heretic and Hexen fonts and some bar graphics are the lumps that follow a named lump, whatever their names ([patch.md](patch.md#lumps-found-by-position)); so are Hexen's `trantbl0` tables ([tranmap.md](tranmap.md#hexen-trantbl0)). Flats and Boom colormaps are numbered by their position in their block ([flat.md](flat.md#name-and-lookup), [colormap.md](colormap.md#name-and-lookup)).
- Doom uses `ENDBOOM` before `ENDOOM`, whatever WAD each comes from ([endoom.md](endoom.md#name-and-lookup)).
- `tranmap_NN.dat` is a file on disk, not a lump ([tranmap.md](tranmap.md#cache-files-tranmap_nndat)).

## Pages

| Lump or file | What it is | Page |
| --- | --- | --- |
| Patches (menu, status bar, font, intermission and wall-patch graphics, sprites) | A picture stored as columns of opaque runs. | [patch.md](patch.md) |
| Flats | A 64×64 floor or ceiling picture. | [flat.md](flat.md) |
| Sprite lumps | How sprite names give frames and rotations. | [sprites.md](sprites.md) |
| `PLAYPAL`, `PLAYPAL1`...`PLAYPAL9`, `E2PAL` | The 256-colour palettes. | [playpal.md](playpal.md) |
| `COLORMAP`, `C_START`/`C_END` colormaps, Hexen fade tables | Light tables: one palette remap per light level. | [colormap.md](colormap.md) |
| `TEXTURE1`, `TEXTURE2`, `PNAMES` | Wall textures built from patches. | [textures.md](textures.md) |
| `TRANMAP`, `tranmap_NN.dat`, Hexen `trantbl0`... | Translucency tables, their cache files, and Hexen's colour translations. | [tranmap.md](tranmap.md) |
| `ENDOOM`, `ENDBOOM`, `ENDTEXT` | The text screen shown on exit. | [endoom.md](endoom.md) |
| `GAMMATBL` | The five gamma correction tables. | [gammatbl.md](gammatbl.md) |
| `SINETABL`, `TANGTABL`, `TANTOANG` | The trigonometry tables. | [trig-tables.md](trig-tables.md) |
| `DSDACR`, `DSDATC`, `CRGRAY`... blood tables | Text colour ranges and their use. | [color-tables.md](color-tables.md) |
| Heretic and Hexen full-screen pictures (`TITLE`, `HELP1`, `CREDIT`, ...) | Raw 320×200 pictures (or patches). | [raw-screen.md](raw-screen.md) |
| Automap icons (`M_ARROW`, ...), PNG lumps, `HI_START` | Other image data: what is decoded with SDL_image, and what is not read. | [other-images.md](other-images.md) |

# COLORMAP and other light tables

A colormap is a stack of 256-byte rows; each row maps every palette index to another palette index.
`COLORMAP` holds the light levels (row 0 is full brightness, higher rows are darker) and the invulnerability effect.
Boom maps can add more colormaps between `C_START` and `C_END`; Hexen maps can replace `COLORMAP` per map with a fade table.

## Read by / written by

| Function | File | Role |
| --- | --- | --- |
| `R_InitColormaps` | `r_data.cpp` | Loads `COLORMAP` (required) as colormap 0, and the lumps between `C_START` and `C_END` as colormaps 1, 2, ... |
| `R_ColormapNumForName` | `r_data.cpp` | Turns a colormap name into its number. |
| `R_InitLightTables`, `R_ExecuteSetViewSize` | `r_main.cpp` | Pick the row for each light level and distance (`c_zlight`, `c_scalelight`). |
| `R_SetupFrame` | `r_main.cpp` | Selects the colormap of the sector the viewer is in. |
| `R_InitTranslationTables` | `r_draw.cpp` | Doom and Heretic: builds the player colour translations from row 0. |
| `dsda_InitPlayPal` | `dsda/palette.cpp` | Compares the 32 light rows when looking for duplicate colours (see [playpal.md](playpal.md)). |
| `gld_AddColormapToTexture` | `gl_texture.cpp` | OpenGL indexed light mode: turns rows 0...32 into a texture. |
| `dsda_HexenApplyFadeTable` | `dsda/mapinfo/hexen.cpp` | Hexen: replaces colormap 0 with the map's fade table. |

## Name and lookup

| Name | Found by | Missing |
| --- | --- | --- |
| `COLORMAP` | `W_GetNumForName` (`W_LumpByName` in `R_InitColormaps`): global namespace, case ignored, the last lump of the name. | Fatal. |
| Boom colormaps | By position: every lump between the merged `C_START` and `C_END` markers (or `CC_START`, `CC_END`) is one colormap, numbered from 1 in block order. `R_ColormapNumForName` finds a name with `W_CheckNumForName2(name, LumpNamespace::Colormaps)`: case ignored, the later lump of a name wins. | A name that is no colormap gives −1 (see below). |
| Hexen fade tables | `W_GetNumForName` on the MAPINFO `FADETABLE` name: global namespace. | Fatal. |

- A `COLORMAP` placed between `C_START` and `C_END` is in the colormap namespace, not the global one, so it does not replace the light table; it only becomes one more Boom colormap. `R_ColormapNumForName` gives 0 for the name `COLORMAP` (any case) without a lookup.
- A Boom colormap outside the markers is not found by name; a Hexen fade table inside them is not found by `W_GetNumForName`.

## Layout

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 32 × 256 | uint8[32][256] | Light rows 0...31 (`NUMCOLORMAPS` is 32). Row 0 is full light, row 31 the darkest. |
| 8192 | 256 | uint8[256] | Row 32 (`INVERSECOLORMAP`): the invulnerability colours. |

The value at row r, index c is the palette index to draw instead of c.
The code reads rows 0 to 32 only; any rows after them are ignored.

Rows used outside light levels:

| Row | Used for |
| --- | --- |
| 1 | Doom: the light amplification visor. Heretic and Hexen: the torch flickers between rows 1 and 7 (`P_PlayerThink` in `p_user.cpp`). |
| 15 | 2D graphics drawn darkened (`ColorRange::Darken` in `V_DrawMemPatch`). |
| any | The shaded background under menus uses the row given by its shade (`V_DrawShaded`). |
| 32 | Invulnerability (not in Hexen). |

With the "Doom lightmaps" option (`render_doom_lightmaps`) the renderer uses 16 light levels instead of 32, but the rows are the same.

## Boom colormaps (`C_START` ... `C_END`)

Every lump between `C_START` and `C_END` (after the markers of all WADs are merged) is one more colormap with the layout above.
Colormap 0 is always `COLORMAP`; colormap n is the n-th lump after `C_START`.
`R_ColormapNumForName` returns 0 for the name `COLORMAP`, the number of a lump in the colormap namespace, or −1.

Colormaps are selected by:

- linedef special 242: the lower, middle and upper texture names of the first sidedef may name colormaps for the three zones of the sector (`P_PostProcessCompatibleSidedefSpecial` in `p_setup.cpp`); a name that is not a colormap is taken as a texture;
- the UDMF sector `colormap` field (`P_LoadUDMFSectors`), and the first string argument of the `SectorSetColormap` and `MapSetColormap` specials on UDMF lines and things (`P_LoadUDMFLineDefs`, `P_LoadUDMFThings`), all in `p_setup.cpp`.

In Doom and Heretic `C_START` and `C_END` are required (fatal if missing); the engine WAD always provides them.
In Hexen they are not looked up and there is only colormap 0.

## Hexen fade tables

Each Hexen MAPINFO map may name a fade table with `FADETABLE <lump>`; the default is `COLORMAP` (`dsda/mapinfo/hexen.cpp`).
The name is looked up with `W_GetNumForName`, so a missing lump is fatal while MAPINFO is read.
At level start, `dsda_HexenApplyFadeTable` points colormap 0 at that lump.
When the lump is not `COLORMAP`, `LevelUseFullBright` is cleared (the code's comment: "probably fog ... don't use fullbright sprites"), and the shaded background under menus (`V_DrawShaded` in `v_video.cpp`) uses the real `COLORMAP` instead of the fade table.
A fade table has the same layout as `COLORMAP`.

## Limits and validation

No colormap lump has its size checked: `COLORMAP`, the Boom colormaps and the Hexen fade tables are all read as at least 33 rows.

## Quirks

- `R_SetupFrame` checks a Boom height-sector colormap number with `cm < 0 || cm > numcolormaps`, so the number `numcolormaps` (one past the last) passes the check.
- The light tables `c_zlight` and `c_scalelight` store pointers into the colormaps. `c_zlight` is built once, in `R_InitLightTables` from `R_Init`. `c_scalelight` is built by `R_ExecuteSetViewSize`, which runs only when `setsizeneeded` is set (by `R_SetViewSize`: at start-up and when a view setting changes). Neither runs because `dsda_HexenApplyFadeTable` replaced colormap 0 at level start. From reading the code, the software renderer's floors and ceilings therefore keep the rows of the colormap 0 seen at start-up, and walls and sprites those seen at the last view size change. This was not checked by running the game.
- `V_DrawShaded` (outside Hexen fog maps) takes `colormaps[scrn]`: the colormap is chosen by the screen buffer number.
- In Hexen, `R_InitColormaps` sets `firstcolormaplump` to −1 and makes only colormap 0, but `W_Init` still builds the colormap namespace. If a WAD has lumps between `C_START` and `C_END`, `R_ColormapNumForName` returns their lump number + 1, far past the single colormap (from the code; whether a Hexen game can reach a caller was not checked).

## Checked against

`dsda-doom.wad`: `WATERMAP`, between `C_START` and `C_END`, is 8704 bytes, 34 rows of 256.
`COLORMAP` and the Hexen fade tables: code only.

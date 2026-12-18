# TRANMAP and the translucency cache

A translucency table gives, for a pixel already on the screen and a pixel being drawn over it, the palette index of their blend.
The default table comes from the `TRANMAP` lump, or is computed from the palette when there is none.
Computed tables are cached on disk as `tranmap_NN.dat` files.
This page also covers Hexen's `trantbl0`... lumps, which are colour translations, not translucency.

## Read by / written by

| Function | File | Role |
| --- | --- | --- |
| `dsda_DefaultTranMap` | `dsda/tranmap.cpp` | The default table: the `TRANMAP` lump, or the computed table for 66 %. Called by `P_SetupLevel` (`p_setup.cpp`) for every level, in every game. |
| `dsda_TranMap` | `dsda/tranmap.cpp` | The table for an opacity of 0...99 %: from memory, from its cache file, or computed and written. |
| `dsda_GenerateTranMap` | `dsda/tranmap.cpp` | Computes a table from `PLAYPAL`. |
| `P_PostProcessCompatibleSidedefSpecial`, `P_PostProcessCompatibleLineSpecial` | `p_setup.cpp` | Linedef special 260: per-line tables. |
| `R_InitTranslationTables` | `r_draw.cpp` | Hexen: reads `trantbl0`... |

## Name and lookup

| Name | Found by | Missing |
| --- | --- | --- |
| `TRANMAP` | `W_CheckNumForName` in `dsda_DefaultTranMap`: global namespace, case ignored, the last lump of the name. | The table for 66 % is computed (or read from its cache file). |
| A special 260 table | The middle texture name of the line's first sidedef, looked up with `W_CheckNumForName`: any global lump of exactly 65536 bytes. | The name is taken as a texture (see below). |
| `tranmap_NN.dat` | A file path built from the data directory and the palette checksum (see [Cache files](#cache-files-tranmap_nndat)). Never searched for. | Computed and written. |
| `trantbl0` (Hexen) | `W_GetNumForName`, then the following lumps by position (see [Hexen `trantbl0`...](#hexen-trantbl0)). | Fatal. |

## Layout

The `TRANMAP` lump, a lump used by special 260, and a `tranmap_NN.dat` file all have the same layout:

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 65536 | uint8[256][256] | Entry `[background][foreground]`, at offset background × 256 + foreground: the palette index to draw. |

`background` is the pixel already on the screen and `foreground` the pixel being drawn (`GETDESTCOLOR` in `r_drawflush.inl` reads `tranmap[(dest << 8) + source]`).

## Where tables are used

| Use | Table |
| --- | --- |
| Things with the translucent flag | The default table. |
| Map things with an alpha below 1 (`P_SpawnMapThing` in `p_mobj.cpp`; the alpha comes from UDMF) | `dsda_TranMap(alpha as percent)`. |
| Linedef special 260 (Boom) | If the middle texture of its first sidedef is `TRANMAP` (any case), the default table. If it names a lump of exactly 65536 bytes, that lump. In both cases the sidedef has no middle texture. Otherwise the name is a texture (fatal if there is no such texture, `R_TextureNumForName`) and the default table is used. Tag 0 affects this line, another tag all lines with that tag. |
| UDMF line alpha below 1 (`P_LoadUDMFLineDefs`), ZDoom `TranslucentLine` special (`P_PostProcessZDoomLineSpecial`) | `dsda_TranMap(alpha as percent)`. |

An opacity of 100 % (any value above 99) gives no table: the thing or line is drawn opaque.
Heretic and Hexen use the same tables; the code reads no other translucency lump for them.

## Computed tables

`dsda_GenerateTranMap(alpha)` uses palette 0 of `PLAYPAL` (always `PLAYPAL`, not the current palette set):

1. w1 = alpha × 4096 / 100 (integer), w2 = 4096 − w1.
2. For every background b and foreground f, the target colour is (palette[f] × w1 + palette[b] × w2) / 4096, per channel.
3. The entry is the palette index nearest to the target by squared RGB distance. The search runs from index 255 down to 0 and keeps the first best, so ties go to the highest index.

`alpha` is the opacity of the foreground.

## Cache files `tranmap_NN.dat`

| Item | Value |
| --- | --- |
| Directory | `<data root>/tranmaps/<checksum>/` |
| Data root | `<parent>/dsda_doom_data`, where `<parent>` is the `-data` directory if given and existing, else the `DOOMDATADIR` environment variable, else the configuration directory (`dsda_InitDataDir`, `dsda_DetectDirectory` in `dsda/data_organizer.cpp`). |
| Checksum | MD5 of the whole `PLAYPAL` lump, as 32 lower-case hexadecimal digits. |
| File name | `tranmap_NN.dat`, NN = the opacity in percent with two digits (`tranmap_66.dat` for the default). |
| Content | The 65536-byte table above, nothing else. |

When a table is first needed, `dsda_TranMap` reads its file.
If the file exists and is exactly 65536 bytes, it is used as it is; nothing else is checked.
Otherwise the table is computed and the file written (the result of the write is not checked).
The directories are created when needed.
Tables are then kept in memory until the game ends.

Because the directory is named after the palette's checksum, a WAD with another `PLAYPAL` gets its own files.
The checksum covers the whole lump, although only its first palette is used.

## Limits and validation

- The `TRANMAP` lump itself has no size check; a shorter lump is read past its end. (Special 260 lumps must be exactly 65536 bytes.)
- `TRANMAP` is looked up in the global namespace; the last one loaded wins.

## Hexen `trantbl0`...

In Hexen, `R_InitTranslationTables` reads the player colour translations from lumps instead of building them:

- the lump `trantbl0` (case does not matter) is found with `W_GetNumForName` (fatal if missing);
- that lump and the 20 lumps after it in the directory, 3 × (8 − 1) = 21 in all, are read by position, not by name;
- each gives 256 bytes: entry c is the palette index to draw instead of c.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 256 | uint8[256] | Colour translation table. |

The sizes are not checked; a shorter lump is read past its end.

In the software sprite drawer (`R_DrawVisSprite` in `r_things.cpp`), a thing with translation number n uses table n − 1.
n is read by `MobjTranslation` (`info.hpp`), which keeps only Doom's two flag bits, so only n = 1...3 (the first three tables) can be selected there.
Hexen's own selection, which also added the player class ((class − 1) × 7 tables), is commented out in `R_DrawVisSprite`.
Other users of the tables (2D drawing with a translation in `V_DrawMemPatch`, OpenGL in `gl_texture.cpp`) were not checked.

Doom and Heretic build three translations themselves from row 0 of `COLORMAP`, remapping the green range 0x70...0x7F (see [colormap.md](colormap.md)).

## Checked against

Code only: no file in the repository contains `TRANMAP` or `trantbl0`, and no cache file is in the repository.

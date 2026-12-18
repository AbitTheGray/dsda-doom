# Other image data

Apart from patches, flats and raw screens, the game decodes one more kind of picture: the automap icons of the OpenGL renderer, which are PNG files stored as lumps.
There is no loader for high-resolution texture packs, and no other image format is read from WADs or from external files.

## Automap icons

| Function | File |
| --- | --- |
| `gld_InitMapPics` | `gl_map.cpp` |

The OpenGL renderer can draw things on the automap as icons.
`gld_InitMapPics` looks up each icon by name between `B_START` and `B_END` (`LumpNamespace::Prboom`) and hands the whole lump to SDL_image (`IMG_Load_RW`), which decodes it whatever its format.
The picture is converted to RGBA and made into an OpenGL texture.

| Lump | Icons (`am_icons` in `gl_map.cpp`, `AutomapIcon` in `gl_struct.hpp`) |
| --- | --- |
| `M_SHADOW` | `Shadow` |
| `M_ARROW` | `Corpse`, `Arrow`, `Monster`, `Player` |
| `M_NORMAL` | `Normal`, `Bullet` |
| `M_HEALTH`, `M_ARMOUR`, `M_AMMO`, `M_KEY`, `M_POWER`, `M_WEAP` | `Health`, `Armor`, `Ammo`, `Key`, `Power`, `Weap` |
| `M_MARK` | `Mark` |

A missing lump is skipped (no icon).
The name is compared over 8 characters, case ignored; the later lump of a name in the merged `B_` block wins, so a PWAD replaces an icon only with its own lump between `B_START` and `B_END`. An `M_ARROW` outside those markers is not found.
The decoding is compiled only when the build has SDL2_image (`HAVE_LIBSDL2_IMAGE`); without it no icon is loaded.
The result of `IMG_Load_RW` is passed to `SDL_ConvertSurface` without a check.

Checked against `dsda-doom.wad`: the ten `M_*` icon lumps between `B_START` and `B_END` all start with the PNG signature (`89 50 4E 47 0D 0A 1A 0A`).

## What is not read

| Data | What the code does |
| --- | --- |
| `HI_START` ... `HI_END` | The lumps are moved into their own namespace (`LumpNamespace::Hires`) when the WAD directory is built, but no code looks anything up in it. |
| PNG patches | Not decoded. A PNG named in `PNAMES` is replaced by `TNT1A0` with a warning; any other PNG used as a patch fails the patch check, which is fatal. See [patch.md](patch.md) and [textures.md](textures.md). |
| `GLSHADOW` | The engine WAD contains this lump (a Windows BMP, starting with `BM`), but no code reads it. |
| High-resolution texture packs, external image files | No loader exists in the code. |

Screenshots are written as PNG with SDL_image (`IMG_SavePNG` in `SDL/i_sshot.cpp`); see [../../screenshot.md](../../screenshot.md).

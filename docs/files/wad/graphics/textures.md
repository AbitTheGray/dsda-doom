# TEXTURE1, TEXTURE2 and PNAMES

Wall textures are not stored as pictures.
`TEXTURE1` and `TEXTURE2` describe each texture as a rectangle with [patches](patch.md) placed on it, and `PNAMES` lists the patch lump names that the texture definitions refer to by number.
The game builds the texture pictures from these when they are first drawn.

## Read by / written by

| Function | File | Role |
| --- | --- | --- |
| `R_InitTextures` (from `R_InitData`) | `r_data.cpp` | Reads `PNAMES`, `TEXTURE1` and `TEXTURE2` at start-up. |
| `R_FilterValidPatch` | `r_data.cpp` | Replaces PNG patches. |
| `R_CheckTextureNumForName`, `R_TextureNumForName`, `R_SafeTextureNumForName` | `r_data.cpp` | Turn a texture name into a texture number. |
| `createTextureCompositePatch` (through `R_TextureCompositePatchByNum`) | `r_patch.cpp` | Builds the picture of a texture from its patches. |
| `R_GetTextureColumn` | `r_data.cpp` | Picks a column of a built texture. |

## Name and lookup

| Name | Found by | Missing |
| --- | --- | --- |
| `PNAMES` | `W_GetNumForName`: global namespace, case ignored, the last lump of the name. | Fatal. |
| `TEXTURE1` | The same. | Fatal. |
| `TEXTURE2` | `W_LumpNameExists`, then `W_GetNumForName`. | Allowed: no second list. |
| A patch named in `PNAMES` | `W_CheckNumForName` in the global namespace (first 8 characters, case ignored, the last lump of the name); if not found there, `W_CheckNumForName2` in the sprite namespace. | Fatal once a texture uses it (see [Limits and validation](#limits-and-validation)). |
| A texture named by a map or a lump | The texture hash table: first 8 characters, case ignored, the **first** texture of the name. See [Texture numbers and lookup](#texture-numbers-and-lookup). | Depends on the caller. |

- Each of the three lumps is read from one WAD only. A PWAD's `TEXTURE1` replaces the IWAD's `TEXTURE1` whole, so it must list every texture the game will need, not only new ones. The same holds for `PNAMES` and `TEXTURE2`.
- The lumps that win need not come from the same WAD: a PWAD with a `TEXTURE1` but no `PNAMES` has its patch indices read against the IWAD's `PNAMES`.
- The code has no patch or texture markers: `P_START`, `PP_START` or `TX_START` lumps are ordinary global lumps, and the lumps between them stay in the global namespace, where they are found like any other. A wall patch is any global lump, or a sprite; a patch between `F_START` and `F_END` is not found.

## Layout

### PNAMES

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | int32 | Number of patch names, n. |
| 4 | 8 × n | char[n][8] | Patch lump names, padded with NULs (8 characters need no NUL). |

### TEXTURE1 and TEXTURE2

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | int32 | Number of textures in this lump, n. |
| 4 | 4 × n | int32[n] | Offset of each texture definition, from the start of the lump. |

Texture definition (`maptexture_t` in `r_data.cpp`, packed):

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 8 | char[8] | Texture name. |
| 8 | 4 | — | Unused. |
| 12 | 2 | int16 | Width. |
| 14 | 2 | int16 | Height. |
| 16 | 4 | — | Unused. |
| 20 | 2 | int16 | Number of patches, p. |
| 22 | 10 × p | `mappatch_t`[p] | The patches. |

Patch placement (`mappatch_t` in `r_data.cpp`, packed):

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 2 | int16 | `originx`: column of the texture where the patch's left edge goes. |
| 2 | 2 | int16 | `originy`: row of the texture where the patch's top edge goes. |
| 4 | 2 | int16 | Index into `PNAMES`. |
| 6 | 2 | int16 | `stepdir`: unused. |
| 8 | 2 | int16 | `colormap`: unused. |

The patch's own `leftoffset` and `topoffset` are not used here.
Sizes and offsets were checked by compiling the two structures with `static_assert`/`offsetof`.
Both are packed with `#pragma pack`; see [Compatibility.md](../../../../Compatibility.md#packed-structures-use-pragma-pack-on-every-compiler).

## Variants

The same layout is read for Doom, Heretic and Hexen.
No other layout is handled; the code has no Strife variant.

## Texture numbers and lookup

Textures are numbered in order: those of `TEXTURE1`, then those of `TEXTURE2`.
Names are looked up case-insensitively over 8 characters, through a hash table; when two textures have the same name, the one with the lower number (the first defined) is found.
The hash function differs from upstream's, with the same results; see [Compatibility.md](../../../../Compatibility.md#lump-and-texture-names-use-a-plain-hash).

Texture number 0 (`NO_TEXTURE`) means "no texture": a name that starts with `-` gives 0, and the renderers do not draw texture 0, so the first texture of `TEXTURE1` is never drawn on walls.

| Function | A name that is not found |
| --- | --- |
| `R_SafeTextureNumForName` (normal sidedef textures) | Gives 0 (no texture) and a debug log line `bad texture '...' in sidedef N`. |
| `R_TextureNumForName` (sidedefs of linedef specials 242 and 260, and other callers) | Fatal: `Texture not found: NAME! <wad> seems to be incompatible with <game>.` |

The `-N0_TEX-` replacement is for flats only (see [flat.md](flat.md)); there is no replacement wall texture.

## Patches

Each `PNAMES` name is looked up as a lump in the global namespace; if it is not there, in the sprite namespace (so sprites can be used as wall patches, but a global lump wins).
A lump that starts with the PNG signature is not used: the warning `Warning: patch NAME is in an unsupported format (PNG)` is logged and the sprite `TNT1A0` (an empty 1×1 patch) is used in its place.

## Limits and validation

| Check | Result |
| --- | --- |
| A directory offset greater than the lump length | Fatal: `R_InitTextures: Bad texture directory`. Only the start is checked: an offset equal to the length, or a definition that runs past the end, is read past the lump. |
| A patch index below 0 or not less than the `PNAMES` count | Warning `R_InitTextures: Texture NAME references patch index N outside PNAMES table (M entries)`; the patch is left out of the texture. |
| A patch name that matches no lump | Error `R_InitTextures: Missing patch N in texture NAME` for each; after all textures are read, fatal `Texture errors: N! ...`. A name nobody uses is not an error. |
| Counts, width, height, patch count | Not checked. |
| No textures at all (`TEXTURE1` count 0 and no `TEXTURE2`) | Not checked: every texture name lookup then takes its hash modulo 0, a division by zero (undefined behaviour; from the code). |
| The patch lumps themselves | Not checked with `R_IsPatchLump`: texture building walks the lump directly, unlike `createPatch`. |

## How a texture is built

`createTextureCompositePatch` draws the patches into a `width` × `height` picture in order, later patches over earlier ones, keeping the original renderer's behaviour (the code says it reproduces its bugs):

- A column covered by only one patch ignores `originy`: the patch column is placed at row 0.
- In a column covered by more than one patch, a post is placed at `originy` + its row. If that is above the top of the texture, the post is instead placed at its own row without `originy` and shortened by −`originy` pixels. The pixels of the texture's first patch are, in addition, drawn at their correct position (clipped to the texture).
- Posts are cut to the texture's height. Overlapping posts in a column are merged.
- The tall-patch rule of [patch.md](patch.md) applies to each patch column.

Textures repeat horizontally: `R_GetTextureColumn` uses a bit mask when the width is a power of two and the remainder otherwise.

In Heretic, a texture made of exactly one patch that is 200 rows high is drawn as a sky directly from that patch, so the sky can show rows below the texture's height (`R_HackedSkyPatch` in `r_plane.cpp`).

## Checked against

Code only: no file in the repository contains `TEXTURE1`, `TEXTURE2` or `PNAMES`.

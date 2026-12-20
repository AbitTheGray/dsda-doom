# `ANIMDEFS`

Hexen's text lump of animated flats and wall textures.
Each definition names a flat or texture and lists its frames, each with its own duration, fixed or random.
Only Hexen reads it; Doom and Heretic use [`ANIMATED`](animated.md).

## Read by

| Function | File | What it does |
| --- | --- | --- |
| `P_InitFTAnims` | `hexen/p_anim.cpp` | Parses the lump into `AnimDefs` and `FrameDefs`. Does nothing unless the map format uses `ANIMDEFS` (`map_format.animdefs`, set for Hexen). Called at start-up from `P_Init` and again at every level start from `Hexen_P_SpawnSpecials` (`p_spec.cpp`). |
| `P_AnimateHexenSurfaces` | `hexen/p_anim.cpp` | Advances the animations every tic. |
| `SC_OpenLump`, `SC_GetString`, `SC_GetNumber`, `SC_Compare` | `sc_man.cpp` | Hexen's script tokenizer (below). |

## Name and lookup

- The lump is found by its name, `ANIMDEFS` (`AnimationScriptName`), in the global namespace, with `W_GetNumForName`: case ignored, at most 8 characters compared.
- Only the last `ANIMDEFS` lump loaded is read; earlier ones are ignored, so a PWAD's lump replaces the IWAD's completely instead of adding to it.
- The game stops if there is none (`W_GetNumForName: ANIMDEFS not found`).
- The keywords `flat`, `texture`, `pic`, `tics` and `rand` are matched whole and ignoring case (`SC_Compare`, `strcasecmp`).
- A definition's `NAME` is a flat (the flat namespace, `W_LumpNameExists2`) or a texture (the texture list, `R_CheckTextureNumForName`); both lookups ignore case and compare at most 8 characters.

## Tokens (`sc_man.cpp`)

The lump is a list of tokens:

- Bytes up to 32 (space and control characters) separate tokens. Where `char` is signed (the x86 compilers), bytes from 0x80 up also count as separators.
- `;` starts a comment to the end of the line.
- An unquoted token ends at a separator or at `;`, which then starts a comment: `tics 8;c` gives `tics` and `8`, and `c` is in the comment. A `"` does not end it: `abc"def"` is one token, quotes included.
- `"..."` is one token; there are no escapes. A `"` starts a quoted token only at the start of a token. The token ends at the next `"` only, so it may hold blanks, `;` and line breaks; the next token may follow the closing `"` directly.
- A token is at most 255 characters (`MaxScriptStringSize` is 256, `SC_GetString`). An unquoted token that is longer is split: its first 255 characters are one token, and the rest is read as the next token. A quoted token that is longer keeps its first 255 characters; the character after them is skipped (the code expects the closing `"` there), and reading goes on after it with the ordinary rules: the rest of the string is read as unquoted tokens, and its closing `"` stays part of the last of them, unless it starts a token (after a blank), in which case it opens a new quoted token.
- Keywords are compared case-insensitively (`strcasecmp`).
- A number is read with `strtol(..., 0)`: decimal, `0x` hex, or octal with a leading `0` (`010` is 8). Anything else where a number is expected stops the game (`SC_GetNumber: Bad numeric constant`).

## Syntax

```
flat  NAME
    pic N tics T
    pic N rand MIN MAX
    ...
texture NAME
    pic N tics T
    ...
```

| Keyword | Arguments | Meaning |
| --- | --- | --- |
| `flat` (`SciFlat`) | name | Starts a definition for the flat `NAME`. |
| `texture` (`SciTexture`) | name | Starts a definition for the wall texture `NAME`. |
| `pic` (`SciPic`) | number, then `tics` or `rand` | A frame: the picture `N - 1` places after `NAME` (flat or texture number `NAME + N - 1`), so `pic 1` is `NAME` itself. |
| `tics` (`SciTics`) | number | The frame is shown for `T` tics. |
| `rand` (`SciRand`) | two numbers | The frame is shown for a random number of tics from `MIN` to `MAX`, drawn with `P_Random` each time it starts. |

A definition's frames are the `pic` lines after its header; the first other token ends it.
A token other than `flat` or `texture` where a definition must start, or other than `tics` or `rand` after `pic N`, stops the game (`Script error, "ANIMDEFS" line ...: Bad syntax.`).

The frames play in order and then start again; the first frame is shown from the first tic.

Only surfaces that use `NAME` itself are animated: `P_AnimateHexenSurfaces` sets the translation of `NAME` alone (`flattranslation[index]` or `texturetranslation[index]`) to the current frame's picture.
A wall or floor that uses one of the other frame pictures directly stays still.
This differs from [`ANIMATED`](animated.md), where every picture of the cycle is animated.

## Writing a lump

- Write plain text: one `flat` or `texture` line per definition, then at least two `pic` lines.
- Give each `pic` a number from 1 up, counting flats in the flat namespace or textures in the texture list from `NAME`; `pic 1` is `NAME` itself.
- Use `tics` from 1 to 255, or `rand MIN MAX` with `MIN` at least 1 and `MAX - MIN` below 255; other values are misread (see [Quirks](#quirks)).
- Keep within 20 definitions and 96 frames in total.
- Ship the whole list: the lump replaces Hexen's own, it does not extend it.

## Limits and validation

| Limit | Value | When exceeded |
| --- | --- | --- |
| Definitions (`MaxAnimDefs`, `hexen/p_anim.hpp`) | 20 | Game stops: `P_InitFTAnims: too many AnimDefs.` |
| Frames in all definitions together (`MaxFrameDefinitions`) | 96 | Game stops: `P_InitFTAnims: too many FrameDefs.` |
| Frames in one definition | at least 2 | Game stops: `P_InitFTAnims: AnimDef has framecount < 2.` |

- A definition whose `NAME` does not exist is parsed but ignored: its frames are not stored and it does not count towards the limits.
- The frame numbers are not checked against the number of flats or textures.

## Quirks

- The duration is stored in one `int`: `tics T` as `T`, `rand MIN MAX` as `(MIN << 16) + ((MAX - MIN + 1) << 8)`. When a frame starts, a stored value above 255 is decoded as random. So:
  - `tics` above 255 is read as a random duration (for example `tics 300` gives 0 tics);
  - `rand` with `MAX - MIN + 1` of 256 or more spills into `MIN`, and with `MAX - MIN + 1` of 0 (and `MIN` above 0) or a multiple of 256 the code takes a remainder by 0 when the frame starts.
- A duration of 0 (`tics 0`, or a random draw of 0) stops the animation: the counter goes below 0 and never reaches 0 again.

## Checked against

Code only: there is no `ANIMDEFS` lump in the repository.

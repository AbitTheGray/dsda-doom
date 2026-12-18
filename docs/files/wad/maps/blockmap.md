# BLOCKMAP

A grid of 128 x 128 map-unit blocks over the map, with a list of the [lines](linedefs.md) that touch each block.
Movement and collision code looks only at the lines in the blocks a thing touches.
The layout is the same in every map format. The game can also build the blockmap itself, and does so when the lump is missing, too small or too large.

Read by: `P_LoadBlockMap`, `P_VerifyBlockMap`, `P_CreateBlockMap` (all `p_setup.cpp`). Used through `blockmaplump`, `blockmap`, `bmaporgx`, `bmaporgy`, `bmapwidth`, `bmapheight` (for example `P_BlockLinesIterator`, `p_maputl.cpp`).

## Name and lookup

- Doom and Hexen formats: found **by position**, marker +10. Neither the name nor the file is checked: whatever lump is at +10 is read as the blockmap, and one shorter than 8 bytes (such as the next map's marker) makes the game build its own.
- UDMF: found **by name** among the lumps between `TEXTMAP` and `ENDMAP` (`strncasecmp(..., 8)`, case ignored); the last one wins; optional.
- Write the name `BLOCKMAP` in upper case. See [README.md](README.md#name-and-lookup).

## Layout

The lump is a sequence of 16-bit little-endian words. Offsets are counted in words from the start of the lump.

Header, 8 bytes:

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 2 | int16 | Origin x: left edge of the grid, map units. |
| 2 | 2 | int16 | Origin y: bottom edge of the grid, map units. |
| 4 | 2 | uint16 | Number of columns. |
| 6 | 2 | uint16 | Number of rows. |

Then one word per block, `columns * rows` words, in rows from the bottom (`block = row * columns + column`):

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 8 + 2 * block | 2 | uint16 | Word offset of the block's line list. |

Then the line lists. Each is a run of words:

| Word | Type | Meaning |
| --- | --- | --- |
| first | uint16 | 0, by convention (see [Quirks](#quirks)). |
| next ones | uint16 | Line numbers. |
| last | int16 | -1 (`0xFFFF`): end of the list. |

Lists may be shared between blocks.

How the words are read (`P_LoadBlockMap`): the origin is signed; every other word, except `0xFFFF` (-1), is read as **unsigned** and widened to 32 bits. So offsets and line numbers can go up to 65534, twice what a signed reading allows.
Block size: `MapBlockUnits` = 128 (`p_maputl.hpp`).

## Which lines a block lists

The game reads only the lists of the blocks it visits:

- Movement and collision (`P_CheckPosition`, `p_map.cpp`, and the other box checks) visit every block that the moving thing's bounding box overlaps, and test each listed line against the box.
- Traces (shots, use, line of fire: `P_PathTraverse`, `p_maputl.cpp`) visit every block the trace line crosses.

So a line must be listed in **every block it passes through or touches**; in a block where it is missing, nothing collides with it or hits it.
A line listed in more blocks than it touches only costs time, and a line listed twice is harmless: each search tests a line once (`validcount`).
Each list must still start with the 0 word and end with -1 (see [Quirks](#quirks)).

How the game's own builder, `P_CreateBlockMap`, decides (in whole map units: vertex coordinates rounded down):

- A line is in the blocks that hold its two endpoints.
- For each block column edge (x = origin x + 128 × j) inside the line's x range, the crossing point is computed with integer division (towards zero); the line is put in the block that holds that point and, if the line reaches left of the edge, in the block to its left. The same is done for each row edge inside its y range, with the block below.
- When a crossing falls exactly on a block corner, which neighbours are added depends on the sign of `dx ^ dy` (`spos`, `sneg`). A diagonal line through a corner gets the blocks it enters, and the block above and to the right of the corner too when it runs up-left or down-right.
- A line lying exactly on a block edge depends on its direction (checked with a port of the code): a vertical line, either way, and a horizontal line pointing west (`dx` < 0) are put only in the blocks above it or to its right; a horizontal line pointing east is put in the blocks above it and also in the blocks below it that lie left of a column edge it crosses. The column loop's `horiz` case is never reached, because a horizontal line always has `spos` or `sneg` set.
- Every list is written as 0, then the line numbers from the highest to the lowest, then -1. Lists are not shared.

A writer does not have to copy these rules; it only has to list every line in every block the line touches.

## What the header must give

Nothing checks the header: `P_VerifyBlockMap` checks only the offsets and the lists.
But the game finds nothing outside the grid: `P_BlockLinesIterator` returns no lines for a block outside columns 0 to `columns - 1` and rows 0 to `rows - 1`, and `P_SetThingPosition` links a thing into no block when its centre is outside the grid (then other things do not collide with it).
So a written lump must:

- cover every line: origin x and y at most the smallest vertex x and y, and origin + 128 × columns (rows) greater than the largest vertex x (y);
- keep the origin in the signed 16-bit range (any value there; it need not be a multiple of anything);
- keep the whole lump under 0x10000 words (131072 bytes), or it is not read at all (see below); list offsets go up to 65534.

A grid of 0 columns or 0 rows is read, but has no blocks: nothing collides with lines or things.
More than 255 columns or rows works only with the option in [Large blockmaps](#large-blockmaps).

## When the blockmap is built instead

`P_CreateBlockMap` builds the blockmap from the lines, and the lump is not read, when:

| Condition | Note |
| --- | --- |
| `-blockmap` on the command line | "rebuild the blockmap (ignore BLOCKMAP lump)" |
| The lump is shorter than 8 bytes | This includes "missing": no lump at that position, or a UDMF map without `BLOCKMAP`. |
| The lump has 0x10000 words or more (131072 bytes or more) | Too large for 16-bit offsets. |

A lump of odd length loses its last byte (the word count is rounded down).

The built blockmap (never written to a file): origin at the smallest vertex x and y (map units), `(largest - smallest + 1 + 127) / 128` columns and rows (integer division), lists as in [Which lines a block lists](#which-lines-a-block-lists).

## Variants

The same layout in every format. In UDMF maps the lump is optional and found by name.

## Limits and validation

`P_VerifyBlockMap` checks, block by block:

- the block's entry in the offset table is inside the lump;
- the list offset is at least 4 and inside the lump;
- the list ends with -1 before the end of the lump;
- every line number in the list is at least 0 and less than the number of lines.

On the first failure it logs an error (`block offset overflow`, `list offset overflow`, `open blocklist`, `index >= numlines`), then `P_LoadBlockMap: erroneous BLOCKMAP lump may cause crashes.` and `use "-blockmap" command line switch for rebuilding`.
**The lump is used anyway**; it is not rebuilt.

## Large blockmaps

If there are more than 255 columns or rows, `P_LoadBlockMap` warns: `This map uses a large blockmap which may cause no-clipping bugs. Toggle the "Fix clipping problems in large levels" option ...`.
With that option (comp error `CompError::BlockMap`), `P_GetSafeBlockX` and `P_GetSafeBlockY` (`p_maputl.cpp`) read block coordinates that came out negative, at or below `columns - 512` (or `rows - 512`), as `coordinate & 0x1FF`, so grids up to 512 blocks wide work.
The warning says the fix is not applied during demo playback or recording.

## Overflow emulation and kept header

- The intercepts overrun emulation (`InterceptsOverrun`, `g_overflow.cpp`, `demo_compatibility` only) can overwrite `bmapwidth`, `bmapheight`, `bmaporgx` and `bmaporgy`, as `doom.exe` did. It then calls `P_MustRebuildBlockmap`, so that the blockmap is loaded again the next time the same map is loaded (a reload of the same map normally keeps the blockmap).
- The header values are also kept aside (`RememberOriginalBlockMap`). The `allghosts` console command sets the width to 0 (so the block iterators find no blocks) and, used again, puts the kept values back (`P_RestoreOriginalBlockMap`, `dsda/console.cpp`).

## Quirks

- The leading 0 of each list. Vanilla Doom read it as line 0. `P_BlockLinesIterator` skips it when the complevel is above vanilla and below MBF21; in MBF21 it skips it only if every list in the lump starts with 0 (`skipblstart`, set by `P_VerifyBlockMap`; the code cites a fix for btsx e2 map 20); in `demo_compatibility` it reads it as a line.
- `skipblstart` is set only by `P_VerifyBlockMap`, so after a built blockmap it keeps the value from the last lump that was read.

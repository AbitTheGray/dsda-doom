# SINETABL, TANGTABL and TANTOANG

The trigonometry tables the game uses for all angle maths: sine (and cosine), tangent and arctangent.
They are read from three lumps of the engine WAD at start-up.
The code has no built-in copy of these tables: the arrays `finesine`, `finetangent` and `tantoangle` (`tables.cpp`) are filled only from the lumps, and the game cannot start without them.

## Read by / written by

`R_LoadTrigTables` in `tables.cpp`, called first in `R_Init` (`r_main.cpp`).

## Name and lookup

The lumps are looked up only in the namespace between `B_START` and `B_END` (`W_CheckNumForName2(..., LumpNamespace::Prboom)`): 8 characters, case ignored, the later lump of a name in the merged block wins.
A PWAD can replace them only by putting its own copies between those markers.

## Layout

| Lump | Size | Type | Array | Meaning |
| --- | --- | --- | --- | --- |
| `SINETABL` | 40960 | int32[10240] | `finesine` | Sine of 5/4 of a turn in 8192 steps per turn, as 16.16 fixed point. `finecosine` is `finesine` + 2048 (a quarter turn later). |
| `TANGTABL` | 16384 | int32[4096] | `finetangent` | Tangent over half a turn, from −90° to +90°, 16.16 fixed point. |
| `TANTOANG` | 8196 | uint32[2049] | `tantoangle` | Arctangent of slopes 0...1 in 2048 steps, as a binary angle (2³² per turn). |

## Byte order

After loading, the code tests `finesine[1]`: if, as read on this machine, it is between 10 and 100 (exclusive), the tables are used as they are.
Otherwise every value of all three tables is byte-swapped.
So the lumps may be stored in either byte order; the engine WAD's are little-endian.

## Limits and validation

| Case | Result |
| --- | --- |
| A lump is missing | Fatal: `Failed to locate trig tables`. |
| A lump has another size | Fatal: `R_LoadTrigTables: Invalid SINETABL` (or `TANGTABL`, `TANTOANG`). |
| Wrong values | Not checked, apart from the byte-order test. |

## Variants

Same in all games.

## Checked against

`dsda-doom.wad` (and `prboom2/data/lumps/*.lmp`), decoded as little-endian:

| Lump | Values found |
| --- | --- |
| `SINETABL` | `finesine[0...2]` = 25, 75, 125; maximum 65535, minimum −65535. Every entry i is sin((i + 0.5) × 2π / 8192) × 65536 within ±1.01. `finesine[1]` = 75 passes the byte-order test. |
| `TANGTABL` | `finetangent[0]` = −170910304, `[2048]` = 25, `[4095]` = 170910304. Every entry i is tan((i − 2048 + 0.5) × 2π / 8192) × 65536 within 0.6 %. |
| `TANTOANG` | `tantoangle[0]` = 0, `[2048]` = 0x20000000 (45°). Every entry i is atan(i / 2048) / 2π × 2³² within 17. |

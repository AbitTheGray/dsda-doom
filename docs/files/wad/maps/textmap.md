# TEXTMAP

The map in UDMF (Universal Doom Map Format): a text lump with `vertex`, `linedef`, `sidedef`, `sector` and `thing` blocks, replacing the binary `VERTEXES`, `LINEDEFS`, `SIDEDEFS`, `SECTORS` and `THINGS` lumps.
The keys each block understands, their types and defaults, are documented in [udmf.md](../../../udmf.md) (the `dsda` namespace and what is supported of the others).
This page adds only how the lump is found and parsed.

Read by: `P_CheckForUDMF` (`p_setup.cpp`), which calls `dsda_ParseUDMF` (`dsda/udmf.cpp`) on the `Scanner` (`scanner.cpp`); then `P_LoadUDMFVertexes`, `P_LoadUDMFSectors`, `P_LoadUDMFLineDefs`, `P_LoadUDMFSideDefs`, `P_LoadUDMFThings` (`p_setup.cpp`) and `PO_LoadUDMFThings` (`hexen/po_man.cpp`) copy the parsed blocks into the level.

## Position and the other lumps

`TEXTMAP` must be the lump right after the map marker, in the same WAD file, and be named `TEXTMAP` (any case). That is what makes a map UDMF.
The lumps after it, up to `ENDMAP`, are found by name: `ZNODES` (required, see [nodes.md](nodes.md)), `BLOCKMAP` and `REJECT` (optional). Everything else is ignored, including `BEHAVIOR`. See [README.md](README.md#udmf-by-name-up-to-endmap).

All five names are compared with `strncasecmp(..., 8)`, so case is ignored. Only `TEXTMAP` is checked to be in the marker's file; the scan for the others does not stop at the end of the file, only at `ENDMAP` or at the end of the lump directory, and when a name appears twice the later lump wins.
A second `TEXTMAP` before `ENDMAP` is ignored.

The BSP must be GL nodes in `ZNODES` (`XGLN`, `ZGLN`, `XGL2`, `ZGL2`, `XGL3`, `ZGL3`); the game does not build nodes. `ZNODES`' vertex counts refer to the `vertex` blocks.

## Syntax as the scanner reads it

| Item | Rule |
| --- | --- |
| Comments | `//` to the end of the line, `/* ... */` across lines. |
| Top level | `namespace = "...";` and blocks `name { ... }`. |
| Block names | `linedef`, `sidedef`, `vertex`, `sector`, `thing`. Any other top-level `name = ...;` or `name { ... }` is skipped (nested braces included). |
| Inside a block | `key = value;`. Unknown keys are skipped up to the next `;` (or over a `{ ... }` group). |
| Identifiers | A letter, `_` or `$`, then letters, digits, `_`, `/` and `\`. The scanner lowercases every identifier as it reads it (`Scanner::GetNextToken`, `scanner.cpp`), and `Scanner::StringMatch` compares ignoring case as well: keys and block names are not case-sensitive. |
| `true`, `false` | Any case: the identifier is lowercased before it is compared with `true` and `false`, so `TRUE` and `False` are booleans. Only these two words are; `1` and `0` are not accepted for a boolean key. |
| Strings | In double quotes; backslash escapes are decoded (`Scanner::Unescape`). |
| Flags (boolean keys) | `true` sets the flag; `false` leaves it as it is (unset, unless an earlier `true` in the block set it). |
| Texture and flat names | Cut to 8 characters. |
| Decimal coordinates | Vertex, thing position and some other decimal values are kept as text, sign included, and converted to fixed point later (`dsda_StringToFixed`). |

### Numbers

| Literal | Rule |
| --- | --- |
| Sign | `-` or `+` before the number is a token of its own (`Scanner::ScanInteger`, `ScanFloat`); spaces between are allowed. |
| Integer | Decimal; a leading `0` makes it **octal** (`010` is 8) and `0x` hexadecimal. Converted with `strtol`. `08` and `09` scan as `0` followed by another number: a parse error. |
| Float | Digits with a `.` (`1.5`, `.5`, `3.`), converted with `atof`. An exponent `e` is taken after a `.` or after two or more digits (`1.0e3`, `12e3`); `1e3` scans as the number 1 followed by the word `e3`, a parse error. |
| Integer key | Takes an integer literal only; `1.0` is a parse error. |
| Float key | Takes an integer literal too, with the integer's value: `alpha = 1;` is accepted, and `alpha = 010;` is 8. |

A few decimal keys keep the text of the number instead of its value, and convert it later with `dsda_StringToFixed` (`dsda/utility.cpp`): `x` and `y` of `vertex`; `x`, `y`, `height`, `gravity` and `health` of `thing`; `xthrust`, `ythrust`, `gravity`, `frictionfactor` and `movefactor` of `sector`.
That conversion reads `sscanf("%d.%8s")`: an optional sign, decimal digits, and at most 8 decimal places. So for these keys `010` is 10, `0x10` is 0, `.5` and `-.5` are 0 (no digit before the `.`), and `1.5e3` is 1.005 (the text after the `.` is cut at the `e`, but still divided by 10 to the power of its full length). Write plain decimals with a digit before the `.`, such as `-12.5` or `0.5`.

### Repeated keys

When a block gives the same key twice, integer, decimal and string keys take the **last** value.
Flag keys only ever add: `true` sets the flag and a later `false` does not clear it, so a flag set once in the block stays set.

A known key with a value of the wrong kind (for example a string where an integer is expected) is a parse error.
Every parse error is fatal, with the line and column (`Log::Fatal`, passed as the error callback by `P_CheckForUDMF`).

Blocks are numbered in the order they appear, per kind: the first `vertex` block is vertex 0, and so on. Lines refer to vertexes and sidedefs, and sidedefs to sectors, by these numbers.

## Variants: namespaces

`namespace = "...";` is compared without regard to case. It is accepted only in the matching game:

| Namespace | Accepted when | `map_format` |
| --- | --- | --- |
| `doom` | not Heretic or Hexen | `doom_map_format` |
| `heretic` | Heretic | `heretic_map_format` |
| `hexen` | Hexen | `hexen_map_format` |
| `dsda`, `zdoom` | not Heretic or Hexen | `zdoom_map_format` |

Anything else is fatal: `Unsupported UDMF namespace "..."`.
In every UDMF map the high-precision point-on-side functions are used (`dsda_ApplyUDMF`).

The namespace also sets one default while parsing: a `linedef`'s `id` defaults to -1 in the `dsda` (and `zdoom`) and `hexen` namespaces, 0 otherwise. This uses the namespace seen **so far**, so it should come before the first `linedef` block.

## Limits and validation

- At least one `linedef`, `sidedef`, `vertex`, `sector` and `thing` block are required; otherwise fatal, `Insufficient UDMF data`.
- A sidedef whose `sector` is at or past the number of sectors: fatal, `Invalid level data: sidedef N's sector index is out of range`. The field is a signed `int` and only this upper bound is tested: a negative sector is not caught.
- Linedef `v1` and `v2` are **not** checked against the number of vertexes.
- Linedef `sidefront` (default 0) and `sideback` (default -1, "none") get the same fixes as binary maps (`P_CalculateLineDefProperties`, see [linedefs.md](linedefs.md#limits-and-validation)).

## Quirks

- The namespace is kept in a global (`udmf_namespace`) that is never reset. A `TEXTMAP` without a `namespace` line takes the namespace of the last UDMF map loaded, and a later Doom- or Hexen-format map is still given the last UDMF namespace's `map_format` (`P_UpdateMapFormat` tests `udmf_namespace` first). With no UDMF map loaded before, a `TEXTMAP` without a namespace gets a binary map format, chosen with `has_behavior` - a value the UDMF path never updates, so it comes from the last binary map loaded.
- `TEXTMAP` is parsed again on every load of the map, even when the same map is reloaded.

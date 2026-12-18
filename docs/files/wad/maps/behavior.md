# BEHAVIOR

The compiled ACS (Action Code Script) object of a Hexen-format map: the scripts' bytecode, a directory of the scripts and a table of strings.
In Doom and Heretic its presence is what marks a binary map as Hexen format (see [README.md](README.md#map-format-detection)); only the Hexen game runs it.
This page describes the file layout as far as the loader reads it. **The bytecode instructions are out of scope**: their numbers, operands and meaning are not described here (the interpreter is `T_InterpretACS` and the table `PCodeCmds`, `hexen/p_acs.cpp`). A writer that does not compile ACS can still write the [minimal object](#minimal-object) below.

Read by: `P_LoadACScripts` (`hexen/p_acs.cpp`), called from `P_SetupLevel` when `map_format.acs` is set. Presence check: `P_CheckForBehavior` (`p_setup.cpp`). The bytecode is run by `T_InterpretACS`.

## Name and lookup

- Found **by position**, marker +11. It counts as present (`P_CheckForBehavior`) only if it is in the marker's WAD file and named `BEHAVIOR`, compared with `strncasecmp(..., 8)` (case ignored). Only presence switches Doom or Heretic to the Hexen format.
- The Hexen game loads the lump at +11 without either check (see [Variants](#variants-who-loads-it)).
- UDMF maps never look for it, even when a `BEHAVIOR` lump sits between `TEXTMAP` and `ENDMAP`.
- See [README.md](README.md#name-and-lookup).

## Variants: who loads it

| Game / format | `map_format.acs` | What happens |
| --- | --- | --- |
| Hexen, binary map | yes | The lump at +11 is loaded, **without** checking that it is `BEHAVIOR` or that it exists. |
| Doom with `BEHAVIOR` ("Doom in Hexen") | no | Not loaded: it only selects the format. ACS is not supported there (see [doom_in_hexen.md](../../../doom_in_hexen.md)). |
| Heretic with `BEHAVIOR` | - | Fatal: `Hexen format maps are not supported in Heretic yet`. |
| UDMF, `hexen` namespace | yes | `P_LoadACScripts` is called with no lump (`LUMP_NOT_FOUND`): UDMF maps never look for `BEHAVIOR`. See [Quirks](#quirks). |
| UDMF, other namespaces | no | Not loaded. |

## Layout

All numbers are little-endian 32-bit integers. Offsets are byte offsets from the start of the lump.

Header, `acsHeader_t` (`hexen/p_acs.cpp`), 12 bytes:

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | int32 | `marker`: **never read**; any value is accepted. |
| 4 | 4 | int32 | `infoOffset`: offset of the script directory. |
| 8 | 4 | int32 | `code`: **never read**. |

Script directory, at `infoOffset`:

| Size | Type | Meaning |
| --- | --- | --- |
| 4 | int32 | Script count. |
| 12 per script | see below | One entry per script. |
| 4 | int32 | String count. |
| 4 per string | int32 | Offset of each string. |

Script entry:

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | int32 | Script number. 1000 or more: an "open" script, number minus 1000, started when the map loads. |
| 4 | 4 | int32 | Offset of the script's first instruction. |
| 8 | 4 | int32 | Number of arguments. |

Strings are NUL-terminated byte strings anywhere in the lump; the string table only points to them.
The bytecode is a run of 32-bit words: an instruction number followed by its operands, also 32-bit words.

## Minimal object

With no scripts, 16 bytes are enough:

| Offset | Size | Value | Why |
| --- | --- | --- | --- |
| 0 | 4 | any | `marker`, never read. The code names no value for it, so this page does not give one; another tool may expect one. |
| 4 | 4 | 12 | `infoOffset`: the script directory follows the header. |
| 8 | 4 | 0 | `code`, never read. |
| 12 | 4 | 0 | Script count 0: the loader stops here (`P_LoadACScripts`). |

`ReadCodeInt` needs the 4 bytes of the script count inside the lump (offset + 3 < lump size), so 16 bytes is the smallest object with the directory after the header. The loader only needs the word at `infoOffset` to be 0, and `infoOffset` may point into the header itself: 8 zero bytes (`infoOffset` 0, which reads the `marker` word as the script count) are also accepted, but that is not a proper object.
A string count of 0 after the script count is allowed but not read.
With a script count of 0 nothing else is set up, so the map variables and strings of the previous map stay (see [Quirks](#quirks)).

For a Doom ("Doom in Hexen") map the content does not matter at all: the lump is never loaded, and only its name and position select the Hexen format. An empty lump named `BEHAVIOR` is enough.

## Limits and validation

Every word read goes through `ReadCodeInt`, which checks that the 4 bytes are inside the lump. A failed check is fatal: `ACS assertion failure: in <context>: <message>`, where the context is `header parsing of lump #N` during loading and `script N @0x<offset>, cmd=<n>` while running.

| Item | Check |
| --- | --- |
| Script count 0 | The loader stops at once: the string table is not read. |
| Script count negative | **Not checked.** |
| Script offset | Must be at least 0 and less than the lump size (`ReadOffset`). |
| Argument count | More than 3 (`MaxScriptArguments`): clamped to 3, with a warning on standard error asking to report the WAD. |
| String count | Must not be negative. |
| String offset | Must be at least 0 and less than the lump size, and a NUL byte must follow before the end of the lump. |
| Instruction number | Must be 0 to 101 (the 102 entries of `PCodeCmds`); otherwise fatal, `invalid ACS instruction N (maybe this WAD is designed for an advanced source port and is not vanilla compatible)`. |
| String index used by an instruction | Must be 0 to string count - 1. |
| Script, map and world variable numbers | Must be in range (`ReadScriptVar`, `ReadMapVar`, `ReadWorldVar`). |

Open scripts start with a delay of one second (`TicRate` tics). Map variables are cleared at the end of loading, so not when the script count is 0.

## Not supported

- Any ACS object format other than the one above: the marker is not read, so the lump is always read with this layout.
- ACS in "Doom in Hexen" maps, and `BEHAVIOR` in UDMF maps.
- Instructions past number 101.

## Quirks

- The header itself is not length-checked: a lump shorter than 8 bytes is read past its end when `infoOffset` is fetched.
- Hexen binary maps load the lump at +11 even when `P_CheckForBehavior` found no `BEHAVIOR` there.
- In the UDMF `hexen` namespace the loader gets `LUMP_NOT_FOUND` (-1) as the lump number; `W_LumpByNum` range-checks only in `RANGECHECK` builds. What happens at run time was not checked.
- With a script count of 0 the string table and the map variables of the previous map are left in place (they are not reset).

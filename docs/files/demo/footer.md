# Demo footer

After the end marker, the game appends a small PWAD to every demo it writes.
It holds three text lumps: `FEATURES` (which non-standard features were used, with a signature over the demo), `PORTNAME` (the program that wrote it) and `CMDLINE` (the IWAD, PWADs, DEH files and options needed to play it back).
When a demo file is played, the game looks for this PWAD after the end marker and takes the files and options it needs from `CMDLINE`, so a plain `-playdemo` can find its own IWAD and PWADs.
The footer is written for every recording, with or without `-dsdademo`; that switch only controls the [DSDA prefix](dsda.md).

The footer is not part of the vanilla demo formats (Doom, Heretic, Hexen) nor of Boom's or MBF's.
It is PrBoom-Plus's "DemoEx" format, which dsda-doom has changed since ([Origin and versions](#origin-and-versions)).
Everything before the end marker is the same with or without it.

## Name and lookup

The footer is not a file of its own: it is the tail of a demo file, after the end marker.
It is only looked for in a demo read from a file (`-playdemo`, `-timedemo`, `-fastdemo`, the first file of `-recordfromto`), never in a demo lump; see [How the footer is found](#how-the-footer-is-found) and [README.md](README.md#name-and-lookup) for how the file is found.

| Name | Rule |
| --- | --- |
| Lump names | `FEATURES`, `PORTNAME`, `CMDLINE`, in upper case, in the 8-byte name field padded with NUL: `AddPWADTableLump` copies 8 bytes of the name string, so `FEATURES` and `PORTNAME` fill the field and `CMDLINE` is followed by one NUL. `DemoEx_LumpForName` compares them with `strncmp(..., 8)`: case-sensitive and exact, so `cmdline` is not found. The first directory entry of a name wins. Ordinary WAD lookups do the opposite on both counts: they ignore case and take the last ([../wad/README.md](../wad/README.md#lump-names-and-lookups)). |
| Options inside `CMDLINE` | Compared without case (`M_CheckParmEx`, `strcasecmp`); when an option appears twice, the last one counts. Exception: `-set <overflow>` is found with `strstr` in the raw text, so it must be written exactly as `-set <name>` (lower case, one space), and the first match counts. |
| File names inside `CMDLINE` | Looked up like the demo itself, in the same directories ([README.md](README.md#reading-a-demo-file)): `-iwad` and `-file` names with `I_FindWad` (the name as given, then with `.wad` appended), `-deh` names with `I_FindDeh` (the same search with `.bex`, then again with `.deh`). A name with a directory works; this game writes the bare file name (`PathFindFileName`) in the case it had: as given with `-iwad` or `-file`, or as the IWAD search spelled it (`doom2.wad`). No case is changed on writing or reading, so on a case-sensitive file system the name must match the file on disk. |

## Read by / written by

| Direction | Function | File |
| --- | --- | --- |
| Find the footer | `PartitionDemo`, `dsda_DemoMarkerPosition` | `dsda/exdemo.cpp`, `dsda/demo.cpp` |
| Check the directory | `ReadPWADTable` | `wadtbl.cpp` |
| Read the lumps | `dsda_LoadExDemo`, `DemoEx_GetFeatures`, `DemoEx_GetParams`, `DemoEx_LumpForName`, `DemoEx_LumpAsString` | `dsda/exdemo.cpp` |
| Build and write | `dsda_WriteExDemoFooter`, `DemoEx_AddFeatures`, `DemoEx_AddPort`, `DemoEx_AddParams`, `DemoEx_NewLine`, `DemoEx_WritePWADTable` | `dsda/exdemo.cpp` |
| The PWAD table | `wadtbl_t`, `InitPWADTable`, `AddPWADTableLump`, `FreePWADTable` | `wadtbl.hpp`, `wadtbl.cpp` |
| The checksum | `dsda_GetDemoRecordingCheckSum`, `dsda_GetDemoCheckSum`, `dsda_TranslateCheckSum` | `dsda/demo.cpp`, `dsda/utility.cpp` |
| The feature bits | `FeatureFlag`, `dsda_DescribeFeatures`, `dsda_UsedFeatures` | `dsda/features.hpp`, `dsda/features.cpp` |

## Layout

Offsets are from the first byte of the footer, which is the byte right after the end marker in every file this game writes.
The PWAD is the same structure as a WAD file ([../wad/README.md](../wad/README.md)): `wadinfo_t` and `filelump_t` from `w_wad.hpp`.
The writer copies these structures as they are in memory, so their numbers have the byte order of the machine (little-endian on every platform we build for).

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | chars | `PWAD` |
| 4 | 4 | int32 | Number of lumps: 3, or 2 when `CMDLINE` is left out (below) |
| 8 | 4 | int32 | Offset of the directory, from the start of the footer |
| 12 | n | bytes | Lump data, below |
| 12 + n | 16 × lumps | | Directory |

Each directory entry:

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | int32 | Offset of the lump data, from the start of the footer |
| 4 | 4 | int32 | Size of the lump |
| 8 | 8 | chars | Name, padded with NUL |

### The data area

`DemoEx_NewLine` adds a newline to the data without a directory entry, so the data area reads as text:

| Part | Lump |
| --- | --- |
| `\n\n` | (none) |
| The `FEATURES` text | `FEATURES` |
| `\n` | (none) |
| The `PORTNAME` text | `PORTNAME` |
| `\n` | (none) |
| The `CMDLINE` text | `CMDLINE` |
| `\n` | (none) |

The directory lists `FEATURES`, `PORTNAME` and `CMDLINE`, in that order.

`FEATURES` and `PORTNAME` are always written.
`CMDLINE` is left out when its text would be empty (`DemoEx_AddParams` adds no lump then): no `*.wad` IWAD or PWAD, no DEH file and none of the options in [`CMDLINE`](#cmdline).
The footer then has 2 lumps, `FEATURES` and `PORTNAME`, and its data area ends with two newlines, as the separators are still written: `\n\n` `FEATURES` `\n` `PORTNAME` `\n` `\n`.

### Older data areas

Footers from before `7223aa001` ([Origin and versions](#origin-and-versions)) have a `VERSION` lump in place of `FEATURES`, and may have `MLOOK`.
The writer at `3a3f1d355` (`G_WriteDemoFooter` in `r_demo.c`) puts the parts in this order, each lump with a directory entry, in the same order:

| Part | Lump |
| --- | --- |
| `\n\n` | (none) |
| `2` | `VERSION` |
| `\n` | (none) |
| The mouse-look data, only when one value is non-zero | `MLOOK` |
| `\n` | (none) |
| The port name | `PORTNAME` |
| `\n` | (none) |
| The command line | `CMDLINE` |
| `\n` | (none) |

Without `MLOOK` this reads `\n\n` `VERSION` `\n\n` `PORTNAME` `\n` `CMDLINE` `\n`, which is what all 171 such footers in the repository have.

The first writer, at `4c7d648a7`, used other separators and order: `\n\n======== Extended Data ========\n`, `VERSION` (`1.0`), `\n`, `PORTNAME`, `\n`, `PARAMS`, `\n`, `MLOOK` if any, then `\n======== PWAD Table ===========\n`.
The old lumps are described in [The old lumps](#the-old-lumps).

### `FEATURES`

```
<description>\n0x<feature bits in hex>-<signature>
```

followed by 4 NUL bytes, which are part of the lump.

| Part | Meaning |
| --- | --- |
| Description | The names of the features used, separated by `, ` (`dsda_DescribeFeatures`); `Tachyeres pteneres` if none |
| Feature bits | `FEATURE_SLOTS` (16) bytes as 32 hex digits, highest byte first: read as one 128-bit number, bit n is `FeatureFlag` n |
| Signature | 32 lowercase hex digits: the MD5 of the demo from its first byte up to and including the end marker, followed by the 16 feature bytes in slot order, slot 0 (bits 0...7) first. That is the lowest byte first, the reverse of the order of the digit pairs in the text. |

The demo bytes in the hash include the [DSDA prefix](dsda.md) with its end marker offset and command count already filled in.

The bits (`FeatureFlag` in `dsda/features.hpp`; the names are `feature_names` in `dsda/features.cpp`, in bit order):

| Bit | `FeatureFlag` | Name in the description |
| --- | --- | --- |
| 0 | `Menu` | `Menu` |
| 1 | `Exhud` | `Extended HUD` |
| 2 | `Advhud` | `Advanced HUD` |
| 3 | `Crosshair` | `Crosshair` |
| 4 | `Quickstartcache` | `Quickstart Cache` |
| 5 | `Track100k` | `100K Tracker` |
| 6 | `Console` | `Console` |
| 30 | `Unknown` | not in the description |
| 31 | `Invalid` | not in the description |
| 32 | `Iddt` | `IDDT` |
| 33 | `Automap` | `IDBEHOLD Map` |
| 34 | `Liteamp` | `IDBEHOLD Light` |
| 35 | `Build` | `Build Mode` |
| 36 | `Buildzero` | `Build First Frame` |
| 37 | `Bruteforce` | `Brute Force` |
| 38 | `Tracker` | `TAS Tracker` |
| 39 | `Keyframe` | `Key Frame` |
| 40 | `Skip` | `Skip Forward` |
| 41 | `Wipescreen` | `Skip Wipe Screen` |
| 42 | `Speedup` | `Speed Up` |
| 43 | `Slowdown` | `Slow Down` |
| 44 | `Coordinates` | `Show Coordinates` |
| 45 | `Mouselook` | `Mouse Look` |
| 46 | `Weaponalignment` | `Weapon Alignment` |
| 47 | `Commanddisplay` | `Command Display` |
| 48 | `Crosshaircolor` | `Dynamic Crosshair Color` |
| 49 | `Crosshairlock` | `Crosshair Lock` |
| 50 | `Shadows` | `Shadows` |
| 51 | `Painpalette` | `Disable Pain Palette` |
| 52 | `Bonuspalette` | `Disable Bonus Palette` |
| 53 | `Powerpalette` | `Disable Power Palette` |
| 54 | `Healthbar` | `Show Health Bars` |
| 55 | `Alwayssr50` | `Always SR50` |
| 56 | `Maxplayercorpse` | `Edit Corpse Limit` |
| 57 | `Hideweapon` | `Hide Weapon` |
| 58 | `Showalive` | `Show Alive` |
| 59 | `Join` | `Join` |
| 60 | `MouseAndController` | `Mouse and Controller` |
| 61 | `Ghost` | `Ghost` |
| 62 | `AdvancedMap` | `Advanced Map` |
| 65 | `Vanillatrans` | `Vanilla Translucency` |
| 66 | `Ghosttrans` | `Ghost Translucency` |
| 67 | `Levelbrightness` | `Extra Lighting` |

Bits 7...29 and 68...127 are unused; 63 and 64 are only named in a comment (`uf_blink_keys`, `uf_fuzz`) and are never set.
Bit 30 marks a demo that was taken over from an unsigned demo, bit 31 one taken over from a demo with an invalid signature (`dsda_MergeExDemoFeatures`).

`DemoEx_GetFeatures` reads the lump with `sscanf("%*[^\n]\n0x%n%[^-]%n-%32s")`: it skips the description line and takes every hex digit pair up to the `-` into an array, last pair first (pair i of k goes to `features[k - 1 - i]`).
It hashes the demo followed by that array, so the bytes go into the hash lowest first, the last digit pair of the text first, whatever their number; this is the order the writer uses.
It then copies the first 16 digit pairs of the text (the most significant bytes) into feature slots 15, 14, ... downwards. With exactly 16 bytes this is the identity; with fewer, the bytes land in the high slots (see the quirks).
The text between `0x` and `-` goes into a 33-byte buffer (`ftext`) with no width limit, so more than 32 characters there overrun it.

| Result (`Signature`) | When |
| --- | --- |
| `Unsigned` (0) | No `FEATURES` lump, or it is empty |
| `Signed` (1) | The signature matches |
| `Invalid` (-1) | The text does not match the format, or the signature does not match |

The result is written to `analysis.txt` as `signature` ([../analysis.md](../analysis.md)); see "`analysis.txt` writes `signature -1`" in [Compatibility.md](../../../Compatibility.md#analysistxt-writes-signature--1).
When the player takes over the demo, its features are merged into the new recording's (`dsda_MergeExDemoFeatures`): an unsigned demo adds `FeatureFlag::Unknown`, an invalid one adds `FeatureFlag::Invalid`.

### `PORTNAME`

`PROJECT_STRING` without a terminating NUL, for example `dsda-doom 0.25.6`.
Nothing reads it.

### `CMDLINE`

Command-line arguments, each followed by a space, in this order (`DemoEx_AddParams`):

| Argument | When |
| --- | --- |
| `-iwad "<file name>"` | The first IWAD whose name ends in `.wad`; the file name without its directory |
| `-file "<file name>" ...` | Every PWAD whose name ends in `.wad` |
| `-deh "<file name>" ...` | Every `-deh` file that `I_FindDeh` finds |
| `-complevel <n>` | When the level is below 7 (`demo_compatibility`), as those headers do not store it |
| `-solo-net`, `-coop_spawns`, `-chain_episodes` | When given |
| `-emulate <version>` | When given (no space after it) |
| `-respawn`, `-fast`, `-nomonsters` | At complevel 0 only, when given: the 7-byte header has no room for them (although this game writes a 13-byte header for complevel 0, see [vanilla.md](vanilla.md)) |
| `-spechit <n>` | When the spechit base address is set and not the default |
| `-set <overflow>=<value>` | For each overflow emulation that happened during the recording. `<overflow>` is one of `overrun_spechit_emulate`, `overrun_reject_emulate`, `overrun_intercept_emulate`, `overrun_playeringame_emulate`, `overrun_donut_emulate`, `overrun_missedbackside_emulate` (`overflow_cfgname` in `g_overflow.cpp`) |

Only files whose name ends in `.wad` are listed as IWAD or PWAD (so no `*.lmp` lumps), and only `-deh` files as DEH files.

When the demo is played, `DemoEx_GetParams` uses `CMDLINE` like this:

| Argument | Used when |
| --- | --- |
| `-iwad`, `-file`, `-deh` | Neither `-iwad` nor `-file` is on the command line. Each name up to the next `-` is looked up (`I_FindWad`, `I_FindDeh`); the IWAD is added with `AddIWAD`, the others are appended to `-file` and `-deh`. Names not found are skipped. |
| `-complevel`, `-emulate` | Not on the command line |
| `-solo-net`, `-coop_spawns`, `-chain_episodes`, `-respawn`, `-fast`, `-nomonsters` | Not on the command line |
| `-spechit` | Always; sets the spechit base address |
| `-set <overflow>=<value>` | Always; marks that overflow as set by the footer (`overflows[].footer`). `-set <overflow>` is found with `strstr`, so exactly one space after `-set`; the value is then read with `sscanf` and the format ` = %d`, where each space matches any amount of white space, so `name=1` and `name = 1` both work. |

`DemoEx_GetParams` runs at start-up, after the game (Doom, Heretic or Hexen) has been chosen.
An `-iwad "HERETIC.WAD"` or `-iwad "HEXEN.WAD"` here therefore does not switch the game, and the end marker was already searched for with Doom's command size; such a demo needs `-heretic`, `-hexen` or a matching `-iwad` on the command line ([README.md](README.md#which-game-reads-it)).

## Origin and versions

The footer started in PrBoom-Plus, written by its author (entryway), as the "DemoEx" format.
dsda-doom inherited it from PrBoom-Plus and changed its lumps.
The footer has no version number of its own today: which lumps are there tells the versions apart.

| When | Commit (in this repository's history) | Change |
| --- | --- | --- |
| 2009-01 | `4c7d648a7` "Working on DemoEx format" (entryway) | First version. Lumps `VERSION` (the text `1.0`), `PORTNAME`, `PARAMS` (the command line) and `MLOOK` (mouse-look data); a `COMMENT` lump name is also defined. |
| 2009-04 | `3a3f1d355` "DEMOEX_VERSION now is integer" (entryway) | `VERSION` becomes the text `2`, and a reader of that time ignores `MLOOK` when `VERSION` is below 2. By this commit the command-line lump is named `CMDLINE` (when it was renamed from `PARAMS` was not checked). The writer writes `VERSION`, `MLOOK` (when at least one value is non-zero), `PORTNAME` and `CMDLINE` ([Older data areas](#older-data-areas)); `COMMENT` has code to draw it but is not written. |
| 2022-09-29 | `7223aa001` "Remove unused demo footer components" (kraflab) | dsda-doom stops writing `VERSION` and drops the names `VERSION`, `MLOOK` and `COMMENT`, with the unused code that read `VERSION` and showed `COMMENT`. |
| 2022-09 to 2022-10 | `dab27c78c` "Prepare R_DemoEx_AddFeatures", `92d83a07d` "Implement R_DemoEx_GetFeatures" (kraflab) | `FEATURES` is added: the features used and a signature. Its bitmap is 64 bits, written as `0x` and 16 hex digits (`%016llx`); the signature hashes the 8 bitmap bytes lowest byte first (`dsda_CopyFeatures2`, as it stood just before `0d35e8964`). |
| 2025-03 | `0d35e8964` "Expand features bit array size to 128 (#613)" | The bitmap becomes 128 bits: `0x` and 32 hex digits, 16 bytes hashed lowest byte first. This is the format written today. |

### The old lumps

What the two PrBoom-Plus commits write and read, from `r_demo.c` at each commit (read-only `git show`).
The current code ignores all of these lumps.

| Lump | At | Contents |
| --- | --- | --- |
| `VERSION` | `4c7d648a7`, `3a3f1d355` | The text `1.0`, later `2`, without a NUL. The reader of `3a3f1d355` takes it with `sscanf("%d")`. |
| `PARAMS` | `4c7d648a7` | The same syntax as `CMDLINE` today, with fewer options: `-iwad "<file>" `, `-file "<file>" "<file>" ... `, `-deh "<path>" ... `, `-spechit <n> `, each part followed by a space. The IWAD and PWAD names are bare file names, as today; the DEH names are the full path that `I_FindFile` returned (directory included, with `.bex` or `.deh` appended when the name was found that way). The reader (`R_DemoEx_GetParams`) splits it with `M_ParseCmdLine`, takes the names after `-iwad`, `-file` and `-deh` up to the next argument starting with `-`, and the number after `-spechit`. |
| `CMDLINE` | `3a3f1d355` | The `PARAMS` text under a new name, with `-complevel <n> ` added (before `-spechit`) only for `doom2_19_compatibility`, `ultdoom_compatibility` and `finaldoom_compatibility`; the `.wad` extension is now compared without case. |
| `MLOOK` | `4c7d648a7` | One 16-bit signed number per game tic, from the first tic recorded: the `mlooky` value of that tic (the mouse's vertical movement), sampled once per tic in `G_Ticker` (`R_DemoEx_ProcessGameTic`), not per player. The array is stored from memory, so it has the machine's byte order (little-endian in practice). On playback each value is put back into `mlooky` when the console player is the displayed player and the walk camera is off. The writer adds the lump only if it finds a non-zero value, but its check counts bytes while indexing 16-bit values, so it reads past the data. |
| `MLOOK` | `3a3f1d355` | One 16-bit signed number per level tic for the console player only (not one per command): `P_SetPitch`, called from `P_PlayerThink`, writes it, in OpenGL mode only: the absolute view pitch, `mo->pitch >> 16`, so one unit is 1/65536 of a full turn. Machine byte order, as above. Playback puts `value << 16` back as the pitch. Not written outside OpenGL mode. |
| `COMMENT` | `4c7d648a7`, `3a3f1d355` | Text, looked up with `W_CheckNumForName`. `R_DemoEx_ShowComment` draws it at (10, 10) in the HUD font, upper-cased, a newline starting a new line 11 pixels lower, a character without a glyph as a 4-pixel gap, stopping at a NUL or the right edge. Neither commit writes it, and nothing in `4c7d648a7` calls `R_DemoEx_ShowComment`; whether a later version called it was not checked. |

### How this code reads each version

The reader (`dsda_LoadExDemo`) looks up only `FEATURES` and `CMDLINE`; it has no version check.

| Version | Lumps | What this code does |
| --- | --- | --- |
| Since `0d35e8964` (current) | `FEATURES` (32 digits), `PORTNAME`, `CMDLINE` | Reads `CMDLINE`; checks the signature and loads the feature bits. |
| dsda-doom from `92d83a07d` to before `0d35e8964` | `FEATURES` (16 digits), `PORTNAME`, `CMDLINE` | The same. The signature verifies, because the check hashes as many bytes as the text has (8), lowest byte first, which is how that writer hashed them. The feature bits land 64 bits too high (bit n is read as bit n + 64; see the quirks), which only matters when the player takes over the demo. |
| PrBoom-Plus from `3a3f1d355`, dsda-doom before `7223aa001` | `VERSION` (`2`), `PORTNAME`, `CMDLINE`, maybe `MLOOK` | Reads `CMDLINE`. `VERSION` and `MLOOK` are ignored; with no `FEATURES` the demo counts as unsigned (`Signature::Unsigned`). |
| PrBoom-Plus at `4c7d648a7` | `VERSION` (`1.0`), `PORTNAME`, `PARAMS`, maybe `MLOOK` | Nothing: neither `FEATURES` nor `CMDLINE` is there, so the files and options are not taken from it. The demo counts as unsigned. |
| Any footer with a `COMMENT` lump | | `COMMENT` is ignored. |
| Not a PWAD, for example `DemoEXT:` and one byte (9 Heretic demos in the repository) | | Ignored: the search finds no `PWAD`. |
| None | | The demo plays with the command line alone. |

In the repository's demos, the `VERSION` footers were written by PrBoom-Plus 2.5.1.3 to 2.5.1.5 and dsda-doom 0.12.1 to 0.24.3, and the 16-digit `FEATURES` footers by dsda-doom 0.25.4 and 0.25.6 (`PORTNAME`).

## Writing a footer

A footer is optional. A writer that adds one for this game:

1. Writes it right after the end marker. (The reader would skip other bytes before the 4 bytes `PWAD`, but this game never writes any.)
2. Writes a PWAD as in [Layout](#layout): the 12-byte header, the lump data, then the directory. The directory must come after all lump data, because `ReadPWADTable` rejects a lump that ends after the directory's offset. Offsets count from the first byte of the footer. Numbers are little-endian.
3. Writes `CMDLINE` with what the demo needs to play: `-iwad`, `-file`, `-deh` with their file names, and `-complevel` for a Doom 1.4 to 1.9 header (the 7-byte 1.2 header is always level 0). Arguments are separated by spaces (this game puts one after every argument except the value of `-emulate`; see the quirks); a name with spaces goes in double quotes, as this game writes every file name (`M_ParseCmdLine`: a backslash before a quote makes it a literal quote).
4. Writes `FEATURES`, if wanted, as `<description>\n0x<32 hex digits>-<32 hex digits>`:
   - The description must be at least one character and contain no newline; this game writes `Tachyeres pteneres` when no feature was used.
   - The bitmap is 32 hex digits, highest byte first. More than 32 overruns the reader's buffer; fewer are read into the wrong slots (see the quirks).
   - The signature is the MD5 of the demo from its first byte through the end marker, then the 16 bitmap bytes lowest byte first, in lower-case hex: `strcmp` compares it with lower-case text, so upper case counts as invalid.
   - The 4 NUL bytes this game adds at the end are not needed: `DemoEx_LumpAsString` ends the text at the lump's size.
5. May write `PORTNAME` with any text; nothing reads it.
6. Should not rely on other lumps: `VERSION`, `MLOOK`, `COMMENT`, `PARAMS` and any other name are ignored.

To produce the older 16-digit kind (only to imitate dsda-doom before `0d35e8964`), write the bitmap as 16 hex digits and hash its 8 bytes, lowest byte first; this code verifies it.

## How the footer is found

Only demo files go through this: `-playdemo`, `-timedemo`, `-fastdemo` and the first file of `-recordfromto`, when a file of that name exists (`HandlePlayback` in `d_main.cpp`, before the WADs are loaded).
A demo played from a lump (`DEMO1`, `-playlump`, a `*.lmp` added with `-file`) is never split; its playback stops at the end marker and the bytes after it are ignored.

1. `PartitionDemo` reads the whole file (`M_ReadFile`).
2. `dsda_DemoMarkerPosition` reads the header (without starting a game) and finds the end marker: from the DSDA prefix's offset, or by stepping through the commands ([tics.md](tics.md)).
3. If there is no marker, the whole file is the demo and there is no footer.
4. Otherwise the demo is everything up to and including the marker. From the next byte on, the code looks for the 4 bytes `PWAD`, one byte at a time, as long as more than 12 bytes remain. The footer runs from the first match to the end of the file.
5. `ReadPWADTable` checks the footer. If the check fails, the game logs "LoadExDemo: demo footer is corrupted" and plays the demo without it.

`LoadDemo` in `g_game.cpp` then plays the demo part only.

## Limits and validation

`ReadPWADTable` accepts the footer when:

- it is longer than 12 bytes;
- it starts with `IWAD` or `PWAD`;
- the directory fits in the footer;
- every lump has an offset of 0 or more, and starts and ends at or before the directory.

A footer that fails is not fatal; the demo plays without it.
Lump names are compared with `strncmp` over 8 characters, so case matters ([Name and lookup](#name-and-lookup)).

## Quirks

- The `FEATURES` lump ends with 4 NUL bytes: `DemoEx_AddFeatures` sizes its buffer for 8 bytes of separators where the text uses 4, and stores the whole buffer.
- `-emulate <version>` is written without a trailing space, so the next argument, if any, is glued to it.
- `PORTNAME` is written but never read.
- `ReadPWADTable` converts the footer header with `LittleLong`, but not the directory entries; the writer stores both in the machine's byte order. They only agree on a little-endian machine.
- `PartitionDemo` stores the result of `M_ReadFile` in a `size_t`. `M_ReadFile` returns -1 when it fails, which becomes a huge size, and the code goes on as if the read had worked.
- `dsda_DemoMarkerPosition` reads the header with neither `Safe` nor a size check on the result: if the header is too short it gets `nullptr` and steps from there. When the commands run to the end of the file without a marker, it reads the byte at (or past) the end of the buffer before giving up. For a DSDA demo, it reads the byte at the stored offset without checking the offset against the file size.
- Once a demo file has been read this way, `LoadDemo` returns it whatever name it is asked for. Whether a later call can ask for another name (for example from the title loop) was not checked.
- `DemoEx_GetFeatures` copies the text's feature bytes into slots 15 downwards, starting from the most significant byte. A bitmap shorter than 16 bytes, such as the 8-byte ones in the repository's demos, ends up shifted: its slot 0 becomes slot 8. The signature check is not affected (it hashes every byte the text has, lowest byte first, without padding them to 16), but the features merged on a take-over are.
- `DemoEx_GetFeatures` reads the bitmap text with `%[^-]` into `ftext`, a buffer of `2 * FEATURE_SLOTS + 1` (33) bytes, without a width: a bitmap of more than 32 hex digits overruns the buffer.

## Checked against real files

225 of the 1101 demos in `spec/support/lmps` have a PWAD footer, always starting right after the end marker, with no bytes after the directory.
All 225 pass the checks of `ReadPWADTable` as decoded by the script.

| Footer | Written by (`PORTNAME`) | Demos |
| --- | --- | --- |
| `FEATURES`, `PORTNAME`, `CMDLINE`, data exactly as described above | dsda-doom 0.25.4, 0.25.6 | 54 |
| `VERSION` (the text `2`), `PORTNAME`, `CMDLINE`; data `\n\n` `VERSION` `\n\n` `PORTNAME` `\n` `CMDLINE` `\n` | PrBoom-Plus 2.5.1.3 to 2.5.1.5, dsda-doom 0.12.1 to 0.24.3 | 171 |

All 54 `FEATURES` lumps end with 4 NUL bytes, and all 54 signatures match when recomputed as described above: the demo, then the bitmap bytes lowest byte first (the last digit pair first).
Hashed in the order of the text instead, only 2 match, whose bitmaps read the same both ways.
Their feature bits have 16 hex digits (8 bytes), not the 32 this code writes.
The signature check copes with that, because it hashes as many bytes as the text has; the copy into the feature slots does not (see the quirks).
This code neither writes nor reads `VERSION`; such a footer counts as unsigned, and its `CMDLINE` is used as usual.

Nine Heretic demos have other bytes after the marker (`DemoEXT:` and one byte); the search finds no `PWAD` there ([heretic-hexen.md](heretic-hexen.md)).
The other 867 demos end at the marker.

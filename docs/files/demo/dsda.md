# DSDA prefix (version 255)

The DSDA format puts a prefix in front of an ordinary header.
The prefix starts with the byte 255, a signature and a format version, followed by the offset of the end marker, the number of commands, flags and a UDMF version.
After the prefix comes a complete header of one of the other kinds, then (optionally) a key frame, then commands that each end with an extra "actions" byte.
The game writes this format for maps in advanced formats (UDMF and the other ZDoom-style formats), with `-dsdademo`, and from the `demo.start` console command.
[`docs/dsda_demo_format.md`](../../dsda_demo_format.md) introduces the format; this page adds what it does not cover.

A second, older prefix also starts with 255: the defunct `PR+UM` (UMAPINFO) header.
The game can still read it but never writes it.

Points that are easy to miss (the first six are also in [`docs/dsda_demo_format.md`](../../dsda_demo_format.md) since it was corrected, see [Compatibility.md](../../../Compatibility.md)):

- The end marker offset and the command count are big-endian.
- The end marker offset counts from byte 0 of the file, the 255 itself.
- The count after the end marker offset is the number of commands: one per player per tic, so it is the tics only in a one-player demo.
- The flags byte (version 2) and the UDMF version byte (version 3) follow them, so the inner header starts at byte 16 only in version 1; it starts at 18 in the version written today.
- The `FromKeyFrame` flag adds a key frame block before the commands.
- The actions byte has a sixth bit, `Look` (bit 5), with two more bytes, and since v0.30.2 a seventh, `FreeLook` (bit 6), without data.
- The defunct `PR+UM` prefix shares the first byte, 255.

## Name and lookup

The prefix is part of a demo file (`*.lmp`) or a demo lump (`DEMO1`...); it has no name of its own.
How the game finds the file or lump, and how it names the files it writes, is in [README.md](README.md#name-and-lookup).

## Read by / written by

| Direction | Function | File |
| --- | --- | --- |
| Read | `dsda_StripDemoVersion255`, `dsda_ReadDSDADemoHeader`, `dsda_ReadUMAPINFODemoHeader` | `dsda/demo.cpp` |
| Read the key frame | `dsda_EvaluateDemoStartPoint` | `dsda/demo.cpp` |
| Decide to write | `dsda_ApplyDSDADemoFormat`, `dsda_StartDemoSegment` | `dsda/demo.cpp` |
| Write | `dsda_WriteDSDADemoHeader`, then `dsda_WriteExtraDemoHeaderData` and `dsda_SetExtraDemoHeaderFlag` | `dsda/demo.cpp` |
| The actions byte | `dsda_ReadExCmd`, `dsda_WriteExCmd` | `dsda/excmd.cpp` |

## Layout

What a writer must produce for a demo to play back is summed up in [README.md](README.md#writing-a-demo-that-plays-back).

### DSDA prefix

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 1 | uint8 | 255 |
| 1 | 6 | bytes | Signature `1d 'D' 'S' 'D' 'A' e6` (all 6 bytes are checked) |
| 7 | 1 | uint8 | DSDA demo version, 0...3 (`DsdaDemoVersion`, 3, when written) |
| 8 | 4 | int32, **big-endian** | Offset of the end marker from byte 0 of the file (this 255), so the prefix is counted (version 1 and later) |
| 12 | 4 | int32, **big-endian** | Number of commands written: one per player per tic (version 1 and later) |
| 16 | 1 | uint8 | Flags, below (version 2 and later) |
| 17 | 1 | uint8 | UDMF version (version 3 and later); written as `DsdaUdmfVersion`, 1 |
| 8 + d | | | The inner header: offset 16, 17 or 18 for versions 1, 2 and 3 (16 for version 0 too, see Variants) |

d is `dsda_demo_header_data_size[version]`: 0, 8, 9 or 10.
The two 4-byte numbers are written by `dsda_WriteIntToHeader`, most significant byte first, unlike every other number in a demo.

| Bit | Mask | `DsdaDemoFlag` | Meaning |
| --- | --- | --- | --- |
| 0 | `0x01` | `FromKeyFrame` | A key frame follows the inner header; the demo starts from that saved state, not from the start of the map |
| 1 | `0x02` | `CasualFeatures` | Turns on the casual extended commands (jumping, free look, and so on: `dsda_EnableCasualExCmdFeatures`) |

### The inner header

The inner header is one of the others: [vanilla.md](vanilla.md), [heretic-hexen.md](heretic-hexen.md) or [boom-mbf.md](boom-mbf.md).
`G_ReadDemoHeaderEx` moves its start pointer to the end of the prefix and reduces the size to match, so the inner header is read exactly as if it were a whole file.
Advanced map formats require complevel 21, so their demos have an MBF21 inner header.
With `-dsdademo`, the inner header is whatever the compatibility level writes.

### The key frame block (`FromKeyFrame` only)

| Offset (from the end of the inner header) | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | int32, native byte order | Key frame length, L (`dsda_key_frame_t::buffer_length`) |
| 4 | L | bytes | The key frame, as `dsda_StoreKeyFrame` produced it ([../key-frame.md](../key-frame.md)) |
| 4 + L | | | Commands |

This is what `dsda_StartDemoSegment` writes.
The length is copied with `memcpy` from an `int`, so it has the byte order of the machine that recorded it.

`dsda_EvaluateDemoStartPoint` reads it back after `G_InitNew`: it reads L, skips 4 + L bytes and starts the commands there, which matches the writer.
But the key frame it hands to `dsda_RestoreKeyFrame` starts at offset 0, at the length field, not at offset 4: the pointer is taken before the 4 bytes are skipped (see the quirks).

### Commands

Every command gets the actions byte and its data after the normal bytes; see [tics.md](tics.md).
That includes the `Look` action (bit 5): two bytes, a change of view pitch, low byte first, after the save and load slots.

### The defunct `PR+UM` prefix

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 1 | uint8 | 255 |
| 1 | 6 | bytes | Signature; the first 5 bytes must be `PR+UM`, the sixth is not checked |
| 7 | 1 | uint8 | Version, must be 1 |
| 8 | 2 | bytes | Extension count, must be `01 00` |
| 10 | 1 | uint8 | Length of the extension name, must be 8 |
| 11 | 8 | chars | `UMAPINFO` |
| 19 | 8 | bytes | The map lump name; skipped |
| 27 | | | The inner header |

Any other value is fatal: "G_ReadDemoHeader: Unknown demo format".
`PR+UM` demos have no actions byte.

## Variants

| DSDA version | Prefix size | Fields |
| --- | --- | --- |
| 0 | 8 by the size check, 16 in practice | None by the table, but `dsda_ReadDSDADemoHeader` reads the offset and the count anyway, so the inner header is read from offset 16. The code turns on the actions byte, but ignores the stored offset and count (it tests `dsda_demo_version`, which is 0): `dsda_DemoMarkerPosition` and `dsda_DemoTicsCount` step through the commands from the end of the inner header (offset 16 plus the inner header), not from byte 0, by the shortest command size including the actions byte, so a command with save, load or look data puts the steps out of line. Never written. |
| 1 | 16 | End marker offset, command count |
| 2 | 17 | Also flags |
| 3 | 18 | Also UDMF version |

## When the game writes it

| Trigger | What it does |
| --- | --- |
| The map is in an advanced format (`map_format.zdoom`) | Writes the prefix and turns on the actions byte. Fatal "You must use complevel 21 when recording in advanced formats." below complevel 21. |
| `-dsdademo` | Writes the prefix, turns on the actions byte and the casual features, and sets the `CasualFeatures` flag. Also lifts the strict-mode limits (`dsda_SetTas`). |
| `demo.start <name>` console command (`dsda_StartDemoSegment`) | Turns on `-dsdademo`, starts recording from the current state, sets `FromKeyFrame` and writes the key frame block. Refused while already recording. |

`dsda_WriteDSDADemoHeader` writes the prefix with the two numbers at 0.
`dsda_ExportDemoToFile` fills them in when the file is written (`dsda_WriteExtraDemoHeaderData`): the offset is where the end marker went in the write buffer, which starts with the prefix, so it counts from byte 0 of the file; the count is `demo_tics`, which `dsda_WriteTicToDemo` raises once per command, so once per player per tic.
`dsda_DemoMarkerPosition` reads it back the same way, as an offset from the start of the whole file.
The count is the number of commands, which differs from the number of tics in a multiplayer demo (see the quirks).

## Limits and validation

| Check | Result |
| --- | --- |
| Fewer than 7 bytes after the 255, or fewer than d bytes after the version | Not a DSDA prefix; the code tries `PR+UM`. With fewer than 9 bytes there it gives up (fatal during playback); otherwise a signature other than `PR+UM` is fatal |
| Signature is not `1d 'D' 'S' 'D' 'A' e6` | Tried as `PR+UM`; anything else is fatal "Unknown demo format" |
| DSDA version above 3 | Tried as `PR+UM`, so fatal "Unknown demo format" |
| Neither prefix could be read and the read is for playback | Fatal "wrong demo header" |

## Quirks

- The command count is `demo_tics`, which `dsda_WriteTicToDemo` raises once per command, so in a multiplayer demo it counts each player's command. `dsda_DemoTicsCount` returns it as it is, while for other demos it divides the commands by the number of players. The count (`demo_tics_count`) is shown on the HUD, and is multiplied by the number of players again for the playback key frames (`dsda/key_frame.cpp`), for skipping to the end (`dsda/skip.cpp`) and in `e6y.cpp`; for a multiplayer DSDA demo those come out too large.
- `dsda_DemoMarkerPosition` trusts the stored end marker offset without checking it against the file size before reading the byte there.
- `dsda_EvaluateDemoStartPoint` passes `dsda_RestoreKeyFrame` a key frame that starts 4 bytes early (at the length field) and has length L, so the restore sees the length field followed by all but the last 4 bytes of the key frame. Not compared with upstream; no demo in the repository has a key frame.
- The UDMF version is read into `dsda_demo_header_data.udmf_version` and never used.
- The commands have different lengths, but `dsda_CopyPendingCmd` and `dsda_CopyPriorCmd` step through the write buffer by `bytes_per_tic`, the shortest length. `dsda_RestoreCommandHistory` skips DSDA demos for this reason; the other two do not.

## Checked against real files

No demo in `spec/support/lmps` starts with 255.
This page is checked against the code only.

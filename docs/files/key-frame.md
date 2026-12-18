# Key frame (`*.kf`)

A key frame is a snapshot of the game taken during play, used to go back in time: rewind, restore a quick key frame, or skip around in demo playback.
Most key frames live only in memory.
A key frame is written to its own file only when a quick key frame is stored while a demo is being recorded; that file can start a new recording session from the same point with `-from_key_frame`.
A key frame can also be embedded in a demo: a demo started with the console command `demo.start` begins with one.
The content is the body of a savegame (the same sections, written by the same code) plus the state of the demo being recorded or played back, without the savegame's header and checks.
Like a savegame, it is mostly in-memory structures copied byte for byte, so a key frame file only works with the build that wrote it.

## Read by / written by

| Function | File | Role |
| --- | --- | --- |
| `dsda_StoreKeyFrame` | `dsda/key_frame.cpp` | Builds a key frame in memory ("stripped down version of `G_DoSaveGame`"). |
| `dsda_ExportKeyFrame` | `dsda/key_frame.cpp` | Writes a key frame to a `.kf` file. |
| `dsda_RestoreKeyFrame` | `dsda/key_frame.cpp` | Restores a key frame ("stripped down version of `G_DoLoadGame`"). |
| `dsda_ContinueKeyFrame`, `dsda_RestoreKeyFrameFile` | `dsda/key_frame.cpp` | Read the file given with `-from_key_frame`. |
| `dsda_StorePlaybackPosition`, `dsda_RestorePlaybackPosition` | `dsda/playback.cpp` | Demo playback position. |
| `dsda_StoreDemoData`, `dsda_RestoreDemoData` | `dsda/demo.cpp` | Demo recording buffer. |
| `dsda_ArchiveAll`, `dsda_UnArchiveAll` | `dsda/save.cpp` | The game state, as in a [savegame](savegame.md). |
| `dsda_StartDemoSegment`, `dsda_EvaluateDemoStartPoint` | `dsda/demo.cpp` | Write and read a key frame embedded in a demo. |

## When key frames are made

| Key frame | Made by | Complete | Written to a file |
| --- | --- | --- | --- |
| Quick key frame | `input_store_quick_key_frame` (`dsda_StoreQuickKeyFrame`), in a level, not in strict mode | Yes | Yes, if a demo is being recorded |
| Temporary key frame | Build mode (`dsda_StoreTempKeyFrame`, `dsda/build.cpp`), only when no demo is recorded | Yes | No (see Quirks) |
| Auto key frames | `dsda_UpdateAutoKeyFrames`, every `dsda_auto_key_frame_interval` seconds of game time, kept in a ring of `dsda_auto_key_frame_depth` entries | No | No |
| First key frame | A copy of the first auto key frame | No | No |
| Demo segment | `demo.start` (`dsda_StartDemoSegment`): stored right after the new demo's header | No | Embedded in the demo |
| Brute force | `dsda/brute_force.cpp`, one per brute-force frame | Yes | No |
| Playback key frames | `dsda_UpdatePlaybackKeyFrames`, during demo playback: spread evenly over the demo, at most 60 and (as the code comment says) one minute apart; none for a demo shorter than a minute | No | No |

Auto key frames stop ("Slow key framing: rewind disabled") when storing one takes longer than `dsda_auto_key_frame_timeout` milliseconds more than once in a row.
In strict mode these settings are fixed (depth 0, so no auto key frames). When the game starts in build mode (`dsda_StartInBuildMode`), the interval is 1 second, the depth at least 60, and there is no timeout.

"Complete" is the first byte of the key frame: a complete key frame also holds the whole demo recording buffer.

## File name and location

`dsda_ExportKeyFrame` names the file `backup-%010d.kf`, where the number is `totalleveltimes + leveltime`: the game time in tics, ten digits with leading zeros.
If that file exists, the name gets the current time (seconds since 1970, `time(nullptr)`) as well: `backup-%010d-%lld.kf`.
The name has no directory, so the file goes to the current working directory.
If the file cannot be written, the game stops with a fatal error ("Failed to write key frame").

Example: `backup-0000012345.kf`.

Reading (`-from_key_frame <file>`) uses another rule: `I_RequireFile(name, ".kf")` tries each directory listed on the [WAD page](wad/README.md#the-iwad), in that order (the executable's directory first, the current directory third), with the name as given and then with `.kf` appended.
So a relative name written to the current directory may be shadowed by a file of the same name in the executable's or the configuration directory.
Whether the name's case must match depends on the file system.

## What a tool can read and write

Only the build that wrote a key frame can load it: the same source version, compiler, platform and build options, and the same WADs and map.
The file has no header, version or check of any kind, so another build reads it wrongly without noticing.
A tool can rely on the first fields only, and only when it knows the pointer size of the writing build:

| Part | Read | Write |
| --- | --- | --- |
| Complete byte (offset 0) | 1 for a key frame that holds the demo buffer. An exported `.kf` file always has 1: the export is inside the `if(complete)` of `dsda_StoreKeyFrame`. | Not safely: it decides whether a buffer follows. |
| Game tic count (offset 1, int32) | `true_logictic` at the time of storing. | For a file it only fills a temporary key frame (`dsda_RestoreKeyFrameFile`), so the value is not used afterwards; for key frames in memory it orders them (`dsda_ClosestKeyFrame`) and places them on the demo progress bar. |
| `demo_tics`, the pointer, the buffer length, `demo_tics` again | As described below. | Not safely. |
| Demo buffer (complete key frames) | The bytes of the demo recorded so far, its header included (`G_BeginRecording` writes the header into the same buffer with `dsda_WriteToDemo`); see [demo/](demo/README.md). | Not safely. |

Everything after the demo part is the game state, with the same build dependence as a [savegame](savegame.md#what-a-tool-can-read-and-write).

## Layout

All numbers are in host byte order (copied with `memcpy`); *ptr* is the size of a pointer (8 bytes on 64-bit builds).

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 1 | uint8 | Complete: 1 or 0, as in the "Complete" column above. |
| 1 | 4 | int32 | Game tic count, `true_logictic` when the key frame was stored. |
| 5 | 4 | int32 | `demo_tics` (`dsda_StorePlaybackPosition`). |
| 9 | *ptr* | pointer | `playback_p`: the address of the read position in the demo being played back, as a raw pointer. |
| 9 + *ptr* | 4 | int32 | Length of the demo recording buffer so far (`dsda_DemoBufferOffset`). |
| 13 + *ptr* | 4 | int32 | `demo_tics`, again (`dsda_StoreDemoData`). |
| 17 + *ptr* | *n* | bytes | Complete key frames only, if the length is not 0: the demo recording buffer, *n* = the length above. |

Then the game state, written by `dsda_ArchiveAll`: sections 1 to 14 of the [savegame](savegame.md#sections), in the same order and format.
Nothing follows the last section.

## Loading

`-from_key_frame <file>` names a key frame file.
It is read when demo recording starts (`G_BeginRecording` calls `dsda_ContinueKeyFrame`, after writing the demo header), so it only has an effect when a demo is recorded, as with `-record`.
The file is found with `I_RequireFile(name, ".kf")`; if it is not found, the game stops with a fatal error.

`dsda_RestoreKeyFrame` then:

1. Marks the `Keyframe` feature as used (`dsda_TrackFeature`).
2. Reads the complete byte and the tic count.
3. Restores `demo_tics` and `playback_p`.
4. For a complete key frame, replaces the demo recording buffer with the one in the file; otherwise sets the buffer length back to the stored length.
5. Restores the game state (`dsda_UnArchiveAll`), then refills the command history (`dsda_RestoreCommandHistory`, see below).
6. Calls `G_AfterLoad` and queues a join (`dsda_QueueJoin`), and shows "Restored key frame".

So the new recording continues from the stored point and contains the demo recorded up to it.

The command history is not part of the key frame, in memory or in a file.
It is the list of recent commands shown by the command display HUD (`dsda_command_display`), and nothing else uses it.
`dsda_RestoreCommandHistory` (`dsda/demo.cpp`) rebuilds it from the demo recording buffer that step 4 has just set: it decodes the last `dsda_command_history_size` commands before the end of the buffer (no more than `true_logictic`, which the game state has just restored) and adds them to the display.
It does so only while a demo is recorded, `true_logictic` is not 0, the history size is not 0, and the demo is not in the DSDA format (whose commands have a variable size).
Otherwise the display keeps what it showed before the restore.

## Key frames in demos

`dsda_StartDemoSegment` (console command `demo.start <name>`, only when no demo is being recorded) starts recording a new demo in the dsda format from the current game state.
It sets the `FromKeyFrame` flag in the extra demo header (`DsdaDemoFlag::FromKeyFrame`), stores an incomplete key frame and writes it into the demo after the header:

| Size | Type | Meaning |
| --- | --- | --- |
| 4 | int32 | Length of the key frame, `buffer_length`. |
| length | bytes | The key frame, in the layout above (complete byte 0, so without a demo buffer). |

On playback, `dsda_EvaluateDemoStartPoint` (called from `G_ReadDemoHeaderEx` in `g_game.cpp`) restores this key frame when the demo is in the dsda format and has the flag, then continues with the tics after it.
See [demo/](demo/README.md) for the demo format.

## Relation to savegames

| | Savegame | Key frame |
| --- | --- | --- |
| Game state | `dsda_ArchiveAll` | `dsda_ArchiveAll`, the same |
| Description, version, WAD signature, file list | Yes | No |
| Demo data | No | Playback position, recording length and (complete) recording buffer |
| End marker `0xE6` | Yes | No |
| Loaded from | Menu, `-loadgame`, demo load commands | Rewind and restore inputs, demo playback skipping, brute force (memory); `-from_key_frame` (file); the start of a `FromKeyFrame` demo |

## Variants

There is one format for all games. The game-state part depends on the game and the map format in the same way as a savegame's sections (see the savegame's [Variants](savegame.md#variants)), because both are written by `dsda_ArchiveAll`.

## Limits and validation

None: the file has no version, signature, length or end marker, and none of the values are checked beyond what `dsda_UnArchiveAll` checks for a savegame (unknown thinker class, thing number out of range).
A key frame file from another build, other WADs or another map is read wrongly.

## Quirks

- `playback_p` is a pointer into the memory of the process that stored the key frame. Written to a file and read by another run, it is meaningless; restoring it sets the playback read position to that stale address.
- A key frame embedded in a demo holds that raw pointer too. On playback it is overwritten right away: `G_StartDemoPlayback` calls `dsda_AttachPlaybackStream` after reading the header, which also sets `demo_tics` to 0.
- `demo_tics` is stored twice, once by the playback part and once by the recording part; the second value is the one that stays.
- `dsda_StoreTempKeyFrame` asks for the key frame to be exported, but its callers only call it when no demo is recorded, and export needs a demo being recorded, so temporary key frames are never written to a file.
- The number in the file name is game time in tics, not a wall-clock time.
- `dsda_RestoreKeyFrameFile` ignores the return value of `M_ReadFile`.

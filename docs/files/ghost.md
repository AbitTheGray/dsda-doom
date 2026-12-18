# Ghost files (`*.gst`)

A ghost file records where the players were on every tic of a game, so that a later game can show them as translucent "ghosts" running alongside.
It is written on every tic the game runs (except paused tics and tics without a player thing), so it can be made while playing back a demo (`-playdemo run.lmp -export_ghost run`) and shown in another game (`-import_ghost run`).
The file is a 4-byte version, a 4-byte player count, then one 36-byte frame per player per tic, written straight from memory.
Ghosts are not spawned in strict mode.

## Name and location

| Use | Name |
| --- | --- |
| Write | `-export_ghost <name>`: one file. |
| Read | `-import_ghost <name> [<name> ...]`: one or more files. |

- For both `-export_ghost` and `-import_ghost` (`dsda_InitGhostExport`, `dsda_OpenGhostFile`), the name is the argument with `.gst` added when its file part (after the last `/` or `\`) has no `.` at all (`AddDefaultExtension` in `w_wad.cpp`); any other extension is kept, so `-export_ghost run.lmp` writes `run.lmp` and `-import_ghost run` reads `run.gst`.
- The name is opened as given (`M_OpenFile`), relative to the current working directory. There is no search path, and the case is the file system's.
- Writing opens the file with `"wb"`: an existing file is overwritten as soon as `-export_ghost` is handled.

## Read by / written by

| Direction | Function | File |
| --- | --- | --- |
| Open for writing, write the version | `dsda_InitGhostExport` (from `-export_ghost`, in `dsda.cpp`) | `dsda/ghost.cpp` |
| Write the count and the frames | `dsda_ExportGhostFrame` (from `dsda_WatchCommand`, called by `G_Ticker` once per tic) | `dsda/ghost.cpp` |
| Open for reading | `dsda_InitGhostImport`, `dsda_OpenGhostFile`, `dsda_GhostCount` (from `-import_ghost`) | `dsda/ghost.cpp` |
| Create the ghosts on each map | `dsda_SpawnGhost` (from `dsda_WatchAfterLevelSetup`) | `dsda/ghost.cpp` |
| Read frames | `dsda_UpdateGhosts`, a thinker run every tic | `dsda/ghost.cpp` |
| The frame | `dsda_ghost_frame_t` | `dsda/ghost.cpp` |

## Layout

Every number is written with `fwrite` straight from memory, so it has the byte order of the machine that wrote it (little-endian on every platform we build for).

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | int32 | Version: 2 (`DSDA_GHOST_VERSION`) |
| 4 | 4 | int32 | Number of players, n (version 2 only) |
| 8 | 36 each | frames | n frames per tic, from the first tic after tic 0 |

### Frame (`dsda_ghost_frame_t`, 36 bytes)

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | int32 (`fixed_t`) | x, 16.16 fixed point |
| 4 | 4 | int32 (`fixed_t`) | y |
| 8 | 4 | int32 (`fixed_t`) | z |
| 12 | 4 | uint32 (`angle_t`) | Angle the player faces, below |
| 16 | 4 | int32 (`SpriteId`) | Sprite, below |
| 20 | 4 | int32 | Frame of the sprite (`mobj_t::frame`), below |
| 24 | 4 | int32 | Map (`gamemap`) |
| 28 | 4 | int32 | Episode (`gameepisode`) |
| 32 | 4 | int32 | Game tic (`gametic`), below |

All nine fields are 4 bytes, so the structure has no padding.

| Field | Values |
| --- | --- |
| Angle | A binary angle (`tables.hpp`): 2^32 units are a full turn, 0 faces east (+x), `Angle90` (0x40000000) north (+y), counting anticlockwise. |
| Sprite | The index in the sprite table of the game that wrote the file. Doom, Heretic and Hexen each number their sprites from 0 (`SpriteId` in `info.hpp`: `Troo`, `HereticImpx` and `HexenMan1` are all 0), so the same number is a different sprite in each game. The player's sprite is 28 (`Play`) in Doom; 85 (`HereticPlay`) or 88 (`HereticChkn`, the chicken) in Heretic; 223 (`HexenPlay`, Fighter), 227 (`HexenCler`), 228 (`HexenMage`) or 229 (`HexenPigy`, the pig) in Hexen. The reader uses the number as it is in the running game, so a ghost from another game, or from a DEHACKED file that changed the sprite table, shows the wrong sprite. |
| Frame | Bits 0...14 are the frame number, 0 for `A` (`FrameNumber`, `FrameNumberMask` 0x7fff); bit 15 (`FrameFullBright`, 0x8000) draws it at full brightness (`p_pspr.hpp`). The value is copied from the player's state, so a DEHACKED frame can hold other bits. |
| Game tic | `gametic`: 0 at program start, raised by 1 after every run of `G_Ticker` (`D_DoomLoop`, `TryRunTics`) and never reset, so it counts tics since start-up, title screen included, not the time in the level. Nothing reads it back. |

### What gets written when

| Tic | Written |
| --- | --- |
| Start | The version, as soon as `-export_ghost` is handled |
| `gametic` 0 | The number of players in game (only this, no frame) |
| Every later tic | For each player from player 1 up: one frame from the player's thing. The loop stops at the first player not in game, and skips a player without a thing. |

`dsda_WatchCommand` runs on every `G_Ticker` except while the game is paused outside a demo (playback pause, build mode or the menu pause); those tics write nothing, although `gametic` still rises.
It runs in every game state, but a player without a thing gets no frame.
In Doom and Heretic, `G_DoCompleted` clears each player's thing (`G_PlayerFinishLevel`), so no frames are written from the end of a level, through the intermission or the finale, until the next map is loaded.
In Hexen the thing is kept, so frames go on with its last position.
Every frame takes the thing's fields and `gamemap`, `gameepisode` and `gametic` at the moment it is written, so between maps it holds the kept thing's last position and the map number still in force until the next map is set up.
The reader does not run between maps either (the ghost thinker only runs in a level); on the next map it finds the ghost behind and reads ahead to the first frame of the new map ([below](#how-several-ghosts-are-loaded)).

`-export_ghost` is handled during start-up (`dsda_ReadCommandLine`, from `e6y_InitCommandLine` in `D_DoomMainSetup`), before the first tic, so the count is written on tic 0 unless that tic is paused (`dsda_PausedOutsideDemo`: build mode, a playback pause or the menu) or the game stops before it; the file then holds the version only, or the version followed directly by frames. Whether `-build` (which enters build mode when the first map loads) can pause tic 0 was not checked.

The frames go to the file through the C library's buffer; the file is never closed explicitly.

## Variants

| Version | Header | Ghosts in the file |
| --- | --- | --- |
| 1 (`DSDA_GHOST_MIN_VERSION`) | 4 bytes: the version only | 1 |
| 2 | 8 bytes: the version and the player count | The player count |

This game writes version 2 only.
The reader reads the frames of both versions as the same 36-byte `dsda_ghost_frame_t`.
Version 1 is the first ghost format, from commit `2441c723c` "Add ghosts" (2020-11-22) in this repository's history; version 2 replaced it in `f7b34fefe` "Sketch out ghost v2" (2020-11-30).
The version 1 writer (`dsda_ExportGhostFrame` before that commit) used the same `dsda_ghost_frame_t`, field for field: x, y, z, angle, sprite, frame, map, episode, tic, 36 bytes.
It wrote the version number and then, on every tic after tic 0, one frame for the first player only (`players[0]`), skipping a tic when that player had no thing.
So a version 1 file is 4 + 36k bytes, a version 2 file with one player differs only by the 4-byte count after the version, and the reader's "count 1" for version 1 matches what that writer did.

A version 2 file without its count cannot be told apart: the reader takes the next 4 bytes, the x of the first frame, as the count, and then reads every frame 4 bytes out of line.
Nothing checks that the file size is 8 + 36k.

## How several ghosts are loaded

`-import_ghost` takes one or more file names.

1. For each file, `dsda_GhostCount` opens it, reads the header and closes it; the counts are added up.
2. `dsda_InitGhostImport` opens each file again and gives each of its ghosts the same open file. The ghosts of a file therefore read its frames in turn: on each tic, the first ghost reads the first frame, the second ghost the second frame, and so on, which matches the order the frames were written in.
3. On every map, `dsda_SpawnGhost` creates a thing for each ghost that still has a file, at player 1's position. With the "cycle ghost colours" setting (`dsda_CycleGhostColors`), ghost 2, 3 and 4 of every 4 get a different colour translation. It also adds the thinker and marks the `Ghost` feature (which ends up in the demo's [footer](demo/footer.md)).
4. Each tic, `dsda_UpdateGhosts` reads the next frame for each ghost and moves the ghost there.
   - Only the map number is compared with the current map. If the ghost's last frame was on another map (it fell behind), the ghost reads ahead until a frame is on the current map.
   - If the new frame is on another map, the ghost steps back one frame (`fseek`) and is hidden until the next map.
   - At the end of the file the ghost's file is closed and the ghost stops. A partial last frame (fewer than 36 bytes) counts as the end: `fread` reads no whole frame, so the file is closed and the ghost stays where its last whole frame put it until the map ends; on later maps it is not spawned.

## Limits and validation

| Check | Result |
| --- | --- |
| The file cannot be opened (either direction) | Fatal "failed to open" |
| The version is not 1 or 2, or cannot be read | Fatal "unsupported ghost version" |
| Version 2 and the count cannot be read | Fatal "error reading ghost count" |
| Strict mode | No ghosts are spawned |

Nothing checks the frames.

## Quirks

- All ghosts of a file share one `FILE*`. The first of them to reach the end of the file closes it, and the next ghost of that file reads from the closed file in the same pass of the loop; that is undefined behaviour.
- In the same way, when one ghost of a shared file reads ahead to catch up with the map, it consumes the frames that belong to the other ghosts of that file.
- The player count is all players in game, but the frame loop stops at the first player not in game and skips players without a thing, so a tic can have fewer frames than the count says. Every later frame is then read by the wrong ghost.
- The episode and the tic are written but never read: a ghost on E2M1 shows on E1M1.
- The player count is written only on `gametic` 0. `-export_ghost` is handled at start-up, before that tic, but if tic 0 is paused the count is never written, and the reader then takes the first frame's x as the count (see [Variants](#variants)).
- A partial last frame is read into the ghost's stored frame before the read is found short; the C standard leaves such a partly read element indeterminate. The ghost stops at once, so the value is not used.

## Checked against real files

There is no `*.gst` file in the repository.
This page is checked against the code only.

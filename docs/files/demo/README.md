# Demos (`*.lmp`, `DEMO1`...`DEMO4`)

A demo is a recorded game.
It holds a header with the settings the game started with, then the commands of every player for every game tic, then an end marker.
Playing it back starts a new game with those settings and feeds the stored commands in place of the keyboard and mouse.
The game never stores positions or random numbers; a demo only plays back correctly if the game behaves exactly as it did when it was recorded.
After the end marker, the game writes a footer that names the files and options the demo needs.
The footer is a source-port extension (PrBoom-Plus's "DemoEx" format, changed since by dsda-doom), not part of the vanilla demo formats; a demo without it plays the same ([footer.md](footer.md)).

## Name and lookup

### Reading a demo file

`-playdemo`, `-timedemo`, `-fastdemo` and the first name of `-recordfromto` name a file.
`dsda_ParsePlaybackOptions` (`dsda/playback.cpp`) checks `-playdemo`, `-playlump`, `-fastdemo`, `-timedemo` and `-recordfromto` in this order and uses only the first one given.
A bare `*.lmp` before the first switch becomes `-playdemo` (`DoLooseFiles` in `d_main.cpp`, extension compared without case); with several, the last one wins.

The file is looked up with `I_FindFile(name, ".lmp")` (`SDL/i_system.cpp`), at start-up (`HandlePlayback`), before any WAD is loaded:

- In each directory below, the name is tried as given, then with `.lmp` appended. `.lmp` is appended whatever the name ends in: `run` finds `run.lmp`, `run.v2` finds `run.v2.lmp`.
- The appended extension is always `.lmp` in lower case, and the name is passed to the file system unchanged (`M_FileExists`, which opens it with `fopen`). On a case-sensitive file system (Linux) `-playdemo run` therefore does not find `RUN.LMP` or `run.LMP`, and `-playdemo RUN` tries `RUN` and `RUN.lmp` only. Give the name with the extension it has on disk (`-playdemo RUN.LMP`). On a case-insensitive file system (Windows, by default) any case matches.
- A name with directories (`demos/run`) is tried below every directory of the search. An absolute path is found by the current-directory entry; the other entries put a directory in front of it.
- The first match wins. The executable's directory comes before the current directory, so a file of the same name there is played instead.

| Order | Directory |
| --- | --- |
| 1 | The executable's directory (`I_ExeDir`) |
| 2 | The configuration directory (`I_ConfigDir`), not on Windows |
| 3 | The current directory (the name as given) |
| 4 | `$DOOMWADDIR` |
| 5 | The build-time `DOOMWADDIR`, then the build-time path of `dsda-doom.wad` |
| 6 | SDL's base path (`SDL_GetBasePath`), then `../share/games/doom` below it |
| 7 | `$HOME/doom`, then `$HOME` |
| 8 | Not on Windows: `games/doom` in the XDG data home, then `games/doom` and `doom` in each `$XDG_DATA_DIRS` entry |
| 9 | Each directory of `$DOOMWADPATH` |

If the file is found, `dsda_LoadExDemo` reads all of it and splits off the footer ([footer.md](footer.md)); every later `LoadDemo` returns this demo.
If it is not found, `-recordfromto` stops with "Unable to find required file"; the other three fall back to a lump.

### Reading a demo lump

`-playlump name`, the fallback of `-playdemo`, `-timedemo` and `-fastdemo`, and the title loop read a lump.

1. `dsda_ExecutePlaybackOptions` checks the name exactly as given with `W_CheckNumForName`. If there is no such lump, it is fatal: "Unable to find required internal demo lump". The title loop skips this check.
2. `LoadDemo` (`g_game.cpp`) turns the name into a lump name with `ExtractFileBase` (`w_wad.cpp`): the part after the last `/`, `\` or `:`, up to the first `.`, at most 8 characters, in upper case. It looks that up in the demos namespace, then the global namespace.

Both lookups ignore case and, when several WADs have the lump, take the one loaded last ([../wad/README.md](../wad/README.md#lump-names-and-lookups)).
Nothing is ever put in the demos namespace (`W_AddFile` would do it for `WadSource::Lmp`, which no code sets), so in practice the lookup is global.
Because step 1 uses the name as given, the name must be the bare lump name: `-playlump demo1` plays `DEMO1`, but `-playlump demo1.lmp` is fatal even when `DEMO1` exists.
A lump of size 0 counts as missing: playback returns to the title screen (`G_DoPlayDemo`).
A lump is not split: playback stops at the end marker, and a footer after it is ignored.

A `*.lmp` file given with `-file` (or inside a `*.zip` given with `-file`) is loaded as one lump named by `ExtractFileBase` (`W_AddFile`): `-file run.lmp` makes the lump `RUN`, which `-playdemo run` finds when no file `run` or `run.lmp` is on the search path.

The title loop asks for `demo1`, `demo2`, `demo3` and `demo4` in lower case (`doom_demostates` in `d_main.cpp`, and the Heretic and Hexen tables in `heretic/d_main.cpp` and `hexen/h2_main.cpp`); see [Where demos come from](#where-demos-come-from).
When a PWAD has maps but no `DEMO1`, or its `DEMO1` is empty, the Doom title loop plays no demo at all (`dsda_SimpleDemoLoop`).

### Which game reads it

Nothing in a demo says whether it is for Doom, Heretic or Hexen.
A demo whose first byte is 0...4 has no version at all: the same 7 bytes can be a Doom 1.2, a Heretic or (with 12 more) a Hexen header, and the commands after it carry no mark either.
The game decides, not the file.

`dsda_InitGlobal` (`dsda/global.cpp`) decides once, at start-up, before any demo is read: Heretic for `-heretic` or an IWAD whose name ends in `heretic.wad` or `heretic1.wad`, Hexen for `-hexen` or an IWAD whose name ends in `hexen.wad` (case ignored), else Doom.
The IWAD counts when it is given with `-iwad` or found by the IWAD search (`IdentifyVersion`, `FindIWADFile`, `AddIWAD`; the search also turns on Heretic or Hexen for a program name ending in `-heretic` or `-hexen`).
Start-up stops with "IWAD not found" before the demo is looked at if there is no IWAD.
The footer's `-iwad` is read later (`HandlePlayback`, `DemoEx_GetParams`), only when the command line has neither `-iwad` nor `-file`: `AddIWAD` then replaces the IWAD found at start-up (`D_AddFile` marks the earlier IWAD entry as skipped) and sets the game mode and mission from the new one, but the game itself stays as chosen: it sets the `-heretic` or `-hexen` switch, which `dsda_InitGlobal` has already read and nothing reads again.
A Heretic or Hexen demo therefore needs `-heretic`, `-hexen` or a matching `-iwad` on the command line, or a Heretic or Hexen IWAD that the IWAD search finds first.

When the wrong game plays a demo, the code reads the header with the running game's layout and the commands with the running game's size ([tics.md](tics.md#size-of-a-command)).
No message says the game is wrong; the only errors are the guards in [vanilla.md](vanilla.md#limits-and-validation):

| Demo | Played as | What happens |
| --- | --- | --- |
| Heretic | Doom | The 7 bytes read as a Doom 1.2 header (the flag byte counts as "player 1 in game"); the 6-byte commands are read 4 bytes at a time, so the player gets wrong input from the first tic, and the demo ends at the first `0x80` that falls on a 4-byte step. The guards stop it only when the demo ends on the end marker and its size is not 8 + 4n (for example an odd number of 6-byte commands); [vanilla.md](vanilla.md#limits-and-validation) counts how many get through. |
| Hexen | Doom | The same, and the guards also stop a map above 9 or a class byte of 2 (Mage) at byte 4 or 6, when the demo ends on the end marker. |
| Doom 1.2 | Heretic | The 7 bytes read as a Heretic header (byte 3, "player 1 in game", becomes the flag byte); the 4-byte commands are read 6 bytes at a time. The guards stop a map above 9 or a 2 at byte 4 or 6; there is no size guard. |
| Doom 1.2 or Heretic | Hexen | Read as a 19-byte Hexen header and 6-byte commands. No guard. |
| Hexen | Heretic | Read as a 7-byte Heretic header; bytes 7...18 (classes and players 5...8) become commands. The guards stop a map above 9 or a 2 at byte 4 or 6. |
| Doom 1.4 or later (first byte 104 or more) | Heretic or Hexen | The version byte selects the Doom, Boom or MBF header as usual, but the commands are read 6 (or 7) bytes at a time, and a 104...111 header gets level 0, because `dsda_CompatibilityLevel` always returns 0 in Heretic and Hexen. In Hexen the player block of a 104...111 header is read as 8 pairs (16 bytes) instead of 4 bytes. No guard. |

Where no guard fires, the playback goes wrong rather than stopping; checked against the code only.

### Footer lumps

The footer is a small PWAD after the end marker. Its lumps are `FEATURES`, `PORTNAME` and `CMDLINE`, in upper case; the game finds them by an exact, case-sensitive match ([footer.md](footer.md#name-and-lookup)).

### Writing a demo file

`dsda_SetDemoBaseName` stores the name given to `-record` (or the second name of `-recordfromto`) with its last extension cut off (`dsda_CutExtension`), whatever that extension is; a directory in the name is kept.
`dsda_GenerateDemoName` adds `.lmp` and tries `"%s.lmp"` first, then `"%s-%05d.lmp"` with a counter, up to 99999, until it finds a name that does not exist.
The file is written with `M_WriteFile` relative to the current directory; no search path is used.
So `-record run` and `-record run.lmp` both write `run.lmp`, or, when that exists, a numbered name such as `run-00002.lmp`.

| Case | Base name | Counter starts at |
| --- | --- | --- |
| Normal | The base name (`null` if none was set) | The number of attempts (`dsda_DemoAttempts`), at least 2 |
| The `OrganizeFailedDemos` setting is on and the level or movie was not completed | `<data dir>/failed_demos/<base file name>` (the directory is created; the data directory is described in [../wad-stats.md](../wad-stats.md#name-and-location)) | Same |
| The base name ends in `$` and the level or movie was completed | The base without `$`, followed by the time: `%d%02d` (seconds, hundredths) or `%d%02d%02d` (minutes, seconds, hundredths) for a level (`dsda_DecomposeILTime`); `%03d`, `%d%02d` or `%d%02d%02d` (hours, minutes, seconds) for a movie | 2 |
| `demo.export <name>` console command | `<name>` without extension | 2 |

Each case keeps its own counter (`ADD_FILE_COUNTER` is a `static` inside each function), and a counter never goes back during a session.
An existing file is never overwritten, with one exception: when every name up to `-99999` exists, `dsda_GenerateDemoName` returns the last name it tried, `-99999.lmp`, which then is overwritten (and so is `<base>.lmp` on any later attempt, as the counter stays past 99999).

If `M_WriteFile` fails, the demo is written to `fallback.lmp` (or `fallback-%05d.lmp`) in the current directory, and the game then stops with a fatal error that names that file.
If that write fails too, the error is "Failed to write demo file".

## Read by / written by

| Direction | Function | File |
| --- | --- | --- |
| Read the header | `G_ReadDemoHeaderEx` | `g_game.cpp` |
| Strip a 255 prefix | `dsda_StripDemoVersion255`, `dsda_ReadDSDADemoHeader`, `dsda_ReadUMAPINFODemoHeader` | `dsda/demo.cpp` |
| Read the options block | `G_ReadOptions`, `dsda_ReadOptions21` | `g_game.cpp`, `dsda/options.cpp` |
| Read one command | `G_ReadOneTick`, `dsda_ReadExCmd` | `g_game.cpp`, `dsda/excmd.cpp` |
| Feed commands during playback | `dsda_TryPlaybackOneTick`, `dsda_EndOfPlaybackStream` | `dsda/playback.cpp` |
| Find the end marker, split off the footer | `dsda_DemoMarkerPosition`, `PartitionDemo`, `dsda_LoadExDemo` | `dsda/demo.cpp`, `dsda/exdemo.cpp` |
| Load the demo bytes | `LoadDemo`, `G_DoPlayDemo`, `G_StartDemoPlayback` | `g_game.cpp` |
| Write the header | `G_BeginRecording`, `G_WriteOptions`, `dsda_WriteOptions21`, `dsda_ApplyDSDADemoFormat` | `g_game.cpp`, `dsda/options.cpp`, `dsda/demo.cpp` |
| Write one command | `G_WriteDemoTiccmd`, `dsda_WriteExCmd` | `g_game.cpp`, `dsda/excmd.cpp` |
| Write the file | `dsda_EndDemoRecording`, `dsda_ExportDemoToFile`, `dsda_WriteExDemoFooter` | `dsda/demo.cpp`, `dsda/exdemo.cpp` |

## Layout

A demo file is a sequence of parts.
Only the header and the commands are always there.

| Part | Size | Present when | Page |
| --- | --- | --- | --- |
| DSDA prefix (or the defunct `PR+UM` prefix) | 16, 17 or 18 bytes (DSDA versions 1, 2, 3; also 16 for version 0), 27 bytes (`PR+UM`) | The first byte is 255 | [dsda.md](dsda.md) |
| Header | 7 to 301 bytes | Always | [vanilla.md](vanilla.md), [heretic-hexen.md](heretic-hexen.md), [boom-mbf.md](boom-mbf.md) |
| Key frame | 4 + length bytes | The DSDA prefix has the `FromKeyFrame` flag | [dsda.md](dsda.md) |
| Commands | One command per player in game, per game tic | Always (may be empty) | [tics.md](tics.md) |
| End marker | 1 byte, `0x80` (`DemoMarker` in `g_game.hpp`) | Always written; a file without it still plays | [tics.md](tics.md) |
| Footer | A small PWAD | Written by this game; read if found | [footer.md](footer.md) |

All multi-byte numbers are little-endian, except where a page says otherwise.
Several are not: the random seed and `distfriend` in the options block, and the end marker offset and command count in the DSDA prefix, are big-endian.
The footer directory and the key frame length are written in the machine's own byte order (little-endian on every platform we build for).

## Recognising the variant

`G_ReadDemoHeaderEx` reads the first byte, `demover`.
If it is 255, it strips the prefix (`dsda_StripDemoVersion255`) and reads the next byte as `demover`, treating the rest as if it were the whole file.
It then accepts only the values below; any other value is fatal ("Unknown demo format"), even when the caller asked for a non-fatal read.

| `demover` | Variant | How the code tells | Page |
| --- | --- | --- | --- |
| 0...4 | Doom 1.2, Heretic or Hexen | The byte is the skill. Which of the three it is comes from the game that is running (`raven`, `hexen`), not from the file ([Which game reads it](#which-game-reads-it)). | [vanilla.md](vanilla.md), [heretic-hexen.md](heretic-hexen.md) |
| 104...111 | Doom 1.4 to 1.9, TASDoom, Doom with long tics | The byte is the version. | [vanilla.md](vanilla.md) |
| 200, 201, 202 | Boom | The byte is the version. The 6-byte signature after it is skipped, not checked. | [boom-mbf.md](boom-mbf.md) |
| 203 | MBF or LxDoom | Byte 2 of the header: `'M'` is MBF, `'B'` is LxDoom. | [boom-mbf.md](boom-mbf.md) |
| 204...209 | (none) | Accepted by the range check, but no `switch` case handles them. | [boom-mbf.md](boom-mbf.md) |
| 210...214 | PrBoom / PrBoom+ | The byte is the version. | [boom-mbf.md](boom-mbf.md) |
| 221 | MBF21 | The byte is the version. | [boom-mbf.md](boom-mbf.md) |
| 255 | DSDA prefix or `PR+UM` prefix, followed by one of the above | Signature after the 255. | [dsda.md](dsda.md) |

The compatibility level comes from the version byte for Boom and later.
For the older versions it comes from `-complevel` (or the footer), else from the version and the loaded IWAD.

## Where demos come from

| Source | What happens |
| --- | --- |
| `-playdemo name` | A file, found as in [Reading a demo file](#reading-a-demo-file); `dsda_LoadExDemo` reads it at start-up and splits off the footer. If there is none, the name must be a lump ([Reading a demo lump](#reading-a-demo-lump)), else it is fatal ("Unable to find required internal demo lump"). |
| `-timedemo name`, `-fastdemo name` | The same lookup as `-playdemo`. Both set `timingdemo`, so `G_CheckDemoStatus` prints the time taken at the end; `-timedemo` also sets `singletics`, `-fastdemo` sets `fastdemo`. |
| `-playlump name` | Lump only. The lump must exist, else it is fatal (`dsda_ExecutePlaybackOptions`). |
| `-recordfromto a b` | Plays file `a` (it must exist; no lump fallback) and records to base name `b`. At the end of `a` the player takes over (`G_ContinueDemo`, `PlaybackBehaviour::JoinOnEnd`). |
| `-record name` | Records a new demo ([Writing a demo file](#writing-a-demo-file)). |
| A bare `*.lmp` on the command line | Before the first switch, `DoLooseFiles` in `d_main.cpp` treats it as `-playdemo`. |
| A `*.lmp` given with `-file`, or a `*.lmp` inside a `*.zip` given with `-file` | Added as a one-lump file (`D_AddFile`, `LoadWADsAtPath`); the lump is named after the file (`ExtractFileBase` in `W_AddFile`). `-playdemo` finds it by that name when no file matches. |
| `DEMO1`...`DEMO4` lumps | The title loop in `d_main.cpp` (`doom_demostates`, `D_DoAdvanceDemo`) plays `demo1`, `demo2` and `demo3`, and `demo4` in commercial mode (Doom 2 and Final Doom; only if the lump exists) and retail mode (Ultimate Doom). Heretic and Hexen (`heretic/d_main.cpp`, `hexen/h2_main.cpp`) play `demo1`...`demo3`. A missing lump returns to the title screen (`G_DoPlayDemo`). |

`LoadDemo` in `g_game.cpp` first returns the demo that `dsda_LoadExDemo` read, if there is one; otherwise it looks up a lump ([Reading a demo lump](#reading-a-demo-lump)).

## How recording writes a demo

`dsda_InitDemoRecording` checks the command line and allocates the write buffer.
`G_BeginRecording` writes the header into the buffer, and `G_WriteDemoTiccmd` appends one command per player per tic.
Nothing goes to disk until recording ends: `G_CheckDemoStatus` calls `dsda_EndDemoRecording`, which picks a file name and calls `dsda_ExportDemoToFile`.
That function appends the end marker, fills in the DSDA prefix fields (if there is a prefix), appends the footer (`dsda_WriteExDemoFooter`) and writes the buffer with `M_WriteFile`.

The header version follows the compatibility level (`G_BeginRecording`):

| Compatibility level | Header written |
| --- | --- |
| 0 (Doom 1.2), 2, 3, 4, 5, 7 | Doom 1.9, version 109 |
| 1 (Doom 1.666) | version 106 |
| 6 (TASDoom) | version 110 |
| 0...7 with `-longtics` | version 111 |
| 8 (Boom 2.01) | Boom, version 201 |
| 9 (Boom 2.02) | Boom, version 202 |
| 10 (LxDoom), 12 (PrBoom 2.03beta), 18...20 (placeholders) | Fatal: "compatibility level unrecognised" |
| 11 (MBF) | MBF, version 203 |
| 13...17 (PrBoom 2.1 to current) | versions 210...214 |
| 21 (MBF21) | version 221 |
| Heretic, Hexen | The versionless Raven header |

A DSDA prefix goes in front when the map is in an advanced (ZDoom/UDMF) format, with `-dsdademo`, or from the `demo.start` console command (`dsda_ApplyDSDADemoFormat`, `dsda_StartDemoSegment`).

| Rule | Where |
| --- | --- |
| No compatibility level: in Doom, no `-complevel` and no `COMPLVL` lump (`dsda_CompatibilityLevel`, `G_ReloadDefaults`; Heretic and Hexen always use level 0). Fatal "You must specify a compatibility level when recording a demo!" Whether an advanced-format map (for which `dsda_CompatibilityLevel` returns 21) avoids this was not checked. | `dsda_InitDemoRecording` |
| No `-skill` (and not `-recordfromto`): fatal | `dsda_InitDemoRecording` |
| `-pistolstart`: fatal | `dsda_InitDemoRecording` |
| Advanced map format below complevel 21: fatal | `dsda_ApplyDSDADemoFormat` |

The file name is described in [Writing a demo file](#writing-a-demo-file).

### The write buffer

The buffer starts at `INITIAL_DEMO_BUFFER_SIZE` (0x20000 bytes) and doubles when it is full (`dsda_EnsureDemoBufferSpace`).
Key frames and rewinds move the write position back (`dsda_SetDemoBufferOffset`); moving it forward is fatal ("Impossible time traveling detected").
`demo.export` writes the buffer so far, then moves the write position back to where the end marker went, so recording continues.

## What the header changes in playback

Every header kind stores some of these fields; the sub-pages give the offsets.
`G_ReadDemoHeaderEx` sets them, then starts a new game with `G_InitNew(skill, episode, map)`.

| Field | What the game does with it |
| --- | --- |
| Compatibility level | Chosen from the version byte (Boom and later), else from `-complevel`, the footer's `-complevel`, or the version and IWAD ([vanilla.md](vanilla.md#variants)). It decides how the whole game behaves. |
| Skill | `gameskill`, counted from 0 (3 is Ultra-Violence, 4 Nightmare in Doom). A value above the highest skill (`num_skills - 1`, which MAPINFO can raise) is lowered to it (`dsda_UpdateGameSkill`). |
| Episode, map | The first map. `G_InitNew` raises an episode below 1 to 1. If the map lump (`dsda_MapLumpName`) does not exist, it clamps them: Heretic to episode 9 at most and map 1...9; maps with 99-map numbering to 1...99; Doom to map 1...9 outside Doom II, and to the episodes of the game mode. |
| Deathmatch | `deathmatch`: 0 none, 1 deathmatch, 2 altdeath (not in the 7-byte headers). |
| Respawn, fast, no monsters | `respawnparm`, `fastparm`, `nomonsters`, as the switches of the same names. Where the header has no room for them, they come from the command line or the footer. |
| Console player | `consoleplayer`: whose view is shown. `-consoleplayer N` overrides it when player N is in game. The header value is not range-checked. |
| Players in game | `playeringame`: which players exist and so have a command every tic. Player 2 in game makes the game a net game (`netgame`). |
| Options block (Boom and later) | The game options (`G_ReadOptions`, `dsda_ReadOptions21`), in place of the player's own settings, and the compatibility switches ([boom-mbf.md](boom-mbf.md)). |
| Random seed (Boom and later) | `rngseed`. |

## Writing a demo that plays back

What a writer must produce for this game to accept the file and play it as recorded:

1. **Pick the header for the game and level.** Use the kind and version this game writes for that compatibility level (the table in [How recording writes a demo](#how-recording-writes-a-demo)). The header must be complete; a short header is fatal during playback ("wrong demo header").
2. **Make the level known.** Boom and later headers carry it, and the 7-byte Doom 1.2 header always means level 0. For a Doom 1.4 to 1.9 header (13 bytes), put `-complevel <n>` in the footer's `CMDLINE`, or the reader must give it; without it the version and the IWAD choose ([vanilla.md](vanilla.md#variants)). The reader takes `-complevel` from the footer for any 13-byte header, so a writer can do this for level 7 too, although this game does not.
3. **Say which game.** A Heretic or Hexen demo plays only when the reader runs the game as Heretic or Hexen ([Which game reads it](#which-game-reads-it)).
4. **Write one command for every player in game, every tic, in player order**, with the size [tics.md](tics.md) gives for the header. No command may start with the byte `0x80`, as that reads as the end marker: a forward move of -128, or in TASDoom order (complevel 6) the buttons byte `0x80`.
5. **End with `0x80`.** Without it the demo plays until the data runs out, and no footer can follow: the footer is only looked for after the marker. In a DSDA demo the prefix must hold the marker's offset and the command count ([dsda.md](dsda.md)).
6. **Add a footer if wanted** ([footer.md](footer.md#writing-a-footer)). It is optional; it is only read from a demo file, not from a lump.

The fatal cases on reading, in one place:

| Case | Message | Page |
| --- | --- | --- |
| First byte (or the byte after a prefix) is not a known version | "Unknown demo format" | [Recognising the variant](#recognising-the-variant) |
| Header shorter than the code needs | "wrong demo header" | [vanilla.md](vanilla.md#limits-and-validation), [boom-mbf.md](boom-mbf.md#limits-and-validation) |
| 7-byte header that looks like the other game's | "Unrecognised demo format." | [vanilla.md](vanilla.md#limits-and-validation), [heretic-hexen.md](heretic-hexen.md#limits-and-validation) |
| MBF21 with more than 25 compatibility bytes | "Encountered unknown mbf21 compatibility options!" | [boom-mbf.md](boom-mbf.md#limits-and-validation) |
| 255 prefix that is neither DSDA nor a valid `PR+UM` | "Unknown demo format" | [dsda.md](dsda.md#limits-and-validation) |
| File or lump not found | "Unable to find required file", "Unable to find required internal demo lump" | [Name and lookup](#name-and-lookup) |

A damaged footer is never fatal: the demo plays without it.

## Pages

| Page | What it describes |
| --- | --- |
| [vanilla.md](vanilla.md) | The Doom headers: 1.2 (7 bytes) and 1.4 to 1.9 (13 bytes). |
| [heretic-hexen.md](heretic-hexen.md) | The Heretic and Hexen headers and their flag byte. |
| [boom-mbf.md](boom-mbf.md) | Boom, MBF, LxDoom, PrBoom and MBF21 headers, the options block and the compatibility vector. |
| [dsda.md](dsda.md) | The DSDA prefix, the key frame block and the defunct `PR+UM` prefix. |
| [tics.md](tics.md) | The command of each game and variant, and the end marker. |
| [footer.md](footer.md) | The PWAD footer after the end marker. |
| [../ghost.md](../ghost.md) | The `*.gst` ghost file, which is not a demo but is recorded beside one. |

## Checked against real files

A read-only script decoded every `*.lmp` under `spec/support/lmps` (1101 files) with the layouts on these pages.
All 1101 demos decode: the header size is right and the commands, walked one at a time, end exactly on an end marker.
In every demo the number of commands is a multiple of the number of players.

| Variant | Demos |
| --- | --- |
| Heretic (first byte 2, 3 or 4) | 1070, 4 of them with long tics |
| Hexen | 1 |
| Doom 1.9 (109) | 17 |
| Boom 2.02 (202) | 12 |
| MBF (203) | 1 |

There are no demos of versions 0...4 for Doom, 104...108, 110, 111, 200, 201, 210...214 or 221, and none with a 255 prefix.
Those layouts are checked against the code only.
`spec/support/archive` holds JSON metadata for 23030 Compet-N and SDA demos, but the demos themselves are not in the repository, so they were not decoded.

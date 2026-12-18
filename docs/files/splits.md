# `*_splits.txt` (split times)

A text file with the best and reference times of every level of a run, kept between sessions so a new attempt can be compared with earlier ones.
One file exists per demo name, skill, start map and option set.
It is read when an attempt starts and written when the program exits.

## Written by / read by

| | |
| --- | --- |
| When tracked | While recording a demo, or while playing one back with `-track_playback <name>` (`dsda_TrackSplits`, `dsda/settings.cpp`) |
| Read by | `dsda_LoadSplits` (`dsda/split_tracker.cpp`), once, from `dsda_ResetSplits` (start of recording or playback) or `dsda_RecordSplit` |
| Updated by | `dsda_RecordSplit`, from `dsda_WatchLevelCompletion` (`dsda.cpp`) at every level exit |
| Written by | `dsda_WriteSplits`, from `I_EssentialQuit` (`SDL/i_main.cpp`), only when at least one attempt was counted |
| Shown by | `dsda_CurrentSplit`, when the `dsda_show_split_data` setting is on |

## Name and location

Built once by `dsda_SplitTrackerPath` and then kept for the session:

```
<data directory>/<base>_<skill>_<episode>_<map>_<options>_splits.txt
```

| Part | Value |
| --- | --- |
| `<data directory>` | `dsda_DataDir`, the per-WAD data directory described in [wad-stats.md](wad-stats.md). |
| `<base>` | The `-track_playback` value if given, else the demo base name (`dsda_DemoNameBase`): the `-record` (or `-recordfromto`) name without directory and extension, and without a trailing `$`. Either way the directory is dropped (`PathFindFileName`); a `-track_playback` value keeps its extension (`-track_playback run.lmp` gives `run.lmp_...`). |
| `<skill>` | `gameskill + 1`. |
| `<episode>`, `<map>` | `gameepisode`, `gamemap` when the path is first built, which is the start of the attempt. |
| `<options>` | Three characters: `r` or `x` for `-respawn`, `f` or `x` for `-fast`, `o` or `x` for `-nomonsters`. |

Example: recording `run.lmp` on Ultra-Violence from MAP01 with no options gives `run_4_1_1_xxx_splits.txt`.

The file is read once when the attempt starts and overwritten at exit (`M_WriteFile`).

## Format

Plain text, lines ending in `\n`, written with `M_WriteFile`.

The first line is `"%d %d\n"`:

| Field | Meaning |
| --- | --- |
| attempts | How many attempts were started (`dsda_ResetSplits` adds one per recording or tracked playback). |
| version | `1` (`SPLIT_VERSION`). |

Then one line per level finished in any attempt, `"%i %i %i %i %i %i %i\n"`:

| # | Field | Meaning |
| --- | --- | --- |
| 1 | episode | `gameepisode` of the level. |
| 2 | map | `gamemap` of the level. |
| 3 | best level time | Best `leveltime` at the exit, in tics; `-1` if unset. |
| 4 | best total time | Best `totalleveltimes` at the exit, in tics; `-1` if unset. |
| 5 | exits | How often the level was finished. |
| 6 | reference level time | Level time of the reference run, in tics; `-1` if unset. |
| 7 | reference total time | Total time of the reference run, in tics; `-1` if unset. |

Times are in tics (35 per second).
Levels are in the order they were first finished.
When a run finishes the last level of the list with a total time below the reference total, or with no reference yet (`dsda_PersonalBest`), every reference time is replaced by that run's current times.

Example:

```
12 1
1 1 1043 1043 12 1050 1050
1 2 2210 3220 9 2230 3255
```

## Reading

The file is split into lines at `\n` with `strtok`, so empty lines are skipped; a `\r` before the `\n` stays on the line and is ignored by `sscanf`.

- The first line is read with `"%d %d"`: decimal only. With no number it counts as 0 attempts; with one number it is version 0. Only version 0 is treated differently: any other version (1, or a higher one) is read as version 1.
- Each level line is read with `"%i %i %i %i %i %i %i"`, so its numbers may also be hexadecimal (`0x1A`) or octal (a leading `0`: `010` is 8). The game writes them in decimal.
- Each level line needs at least five numbers. Reading stops at the first line with fewer than five; that line and the rest of the file are dropped, and are gone after the next write.
- The two reference times are optional. A missing one is set to 0, not `-1`.
- In version 0 a time of 0 meant "unset", so in a version 0 file every 0 among the four times becomes `-1`, including a missing reference time.
- In version 1 a 0 is kept as a real time of 0 tics. So a version 1 line with five numbers has reference times of 0, not "unset". This matters for the last line of the list: the references are replaced only when a run finishes that level, and `dsda_PersonalBest` then compares the run's total with that line's reference total. A reference total of 0 is never beaten, so the references are never replaced. (The one exception: a file with a single level, whose line has the level reference but not the total, is replaced when the level time beats that reference.) A writer should always write all seven numbers, with `-1` for an unset time.

## Limits

- Each level line is formatted into at most 72 bytes, the first line into at most 22.

## Quirks

- The file name uses the skill, episode and map of the moment the path was first built; a later change (a new game on another map) still writes to the same file.
- Without a demo base name there is no path and nothing is read. A recording normally has one: `-record`, `-recordfromto`, or the fallback names `null` and `fallback` set by `dsda/demo.cpp`.

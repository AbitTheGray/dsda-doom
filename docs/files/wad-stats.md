# `stats.txt` (WAD statistics)

A text file with the player's record for each map of the loaded WADs: best skill, best times, kills, items and secrets, and how often the map was finished.
It is read when the game starts and written back when the program exits.
The menus read the loaded numbers (`m_menu.cpp`); this page covers only the file.

## Written by / read by

| | |
| --- | --- |
| Read by | `dsda_InitWadStats` → `dsda_LoadWadStats` (`dsda/wad_stats.cpp`), from `D_DoomMainSetup` (`d_main.cpp`) |
| Created by | `dsda_CreateWadStats`, when no stats were loaded |
| Updated by | `dsda_WadStatsEnterMap`, `dsda_WadStatsExitMap`, `dsda_WadStatsKill` (called from `dsda.cpp`) |
| Written by | `dsda_SaveWadStats`, from `I_EssentialQuit` (`SDL/i_main.cpp`) |
| Console commands | `wad_stats.forget` (do not save this session), `wad_stats.remember` (save again) |

## Name and location

`<data directory>/stats.txt` (`dsda_WadStatsPath`).
The data directory comes from `dsda_DataDir` (`dsda/data_organizer.cpp`):

```
<parent>/dsda_doom_data/<iwad>/<pwad 1>/<pwad 2>/...
```

- `<parent>` is the `-data` argument if it is an existing directory, else the `DOOMDATADIR` environment variable, else the configuration directory (`I_ConfigDir`).
- Each level is the file name of a loaded WAD without its directory and its `.wad` extension, in lower case: the IWAD first, then the PWADs in load order.
- The PWADs are the files added as `WadSource::Pwad`: `-file`, a loose `*.wad` on the command line, or a `-file` taken from a demo's [footer](demo/footer.md). Autoloaded WADs and `dsda-doom.wad` add no level.
- Only files whose name ends in `.wad` count; other files add no level. At most 9 levels (`DataDirLimit`): the IWAD and 8 PWADs.
- The directories are created when needed.

The file name `stats.txt` is fixed. It is read at start-up and overwritten at exit.

So each combination of WADs has its own `stats.txt`. The same directory holds the split files ([splits.md](splits.md)), and the savegames when the organised-saves setting is on.

## Format

Plain text, lines ending in `\n` (written with `fprintf` to a file opened `"wb"`).

| Line | Content |
| --- | --- |
| 1 | Format version, `1` (`current_version`). |
| 2 | Total kills made in this WAD set, over all sessions (`wad_stats_t::total_kills`). |
| 3... | One line per map. |

A map line is written with `"%s %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n"` and read with `"%8s %d %d ..."`, fifteen fields (`map_stats_t`, `dsda/wad_stats.hpp`):

| # | Field | Meaning |
| --- | --- | --- |
| 1 | `lump` | Map lump name, up to 8 characters. |
| 2 | `episode` | Episode: from `ExMy`, `1` for `MAPxx`, `-1` for other names. |
| 3 | `map` | Map number, `-1` for other names. |
| 4 | `best_skill` | Highest skill (1-based) the map was finished on with monsters; `0` if never. The custom skill does not count. |
| 5 | `best_time` | Best time of a counted exit (see the update rules), in tics; `-1` if none. |
| 6 | `best_max_time` | Best time with no monster missed and every secret found; `-1` if none. |
| 7 | `best_nm_time` | Best time on the highest skill (Nightmare); `-1` if none. |
| 8 | `total_exits` | How often the map was finished. |
| 9 | `total_kills` | Kills made on this map, over all sessions. |
| 10 | `best_kills` | Most monsters killed (`totalkills` minus those left alive). |
| 11 | `best_items` | Most items picked up by the console player. |
| 12 | `best_secrets` | Most secrets found by the console player. |
| 13 | `max_kills` | The map's `totalkills` at the last counted exit; `-1` until then. |
| 14 | `max_items` | The map's `totalitems`, likewise. |
| 15 | `max_secrets` | The map's `totalsecret`, likewise. |

How the lines are used:

- The lump name is not matched against anything when the file is read: it is only shown in the level table of the menus (`m_menu.cpp`). Its case is kept as written.
- A map line is found by its numbers: `dsda_MapStats` takes the first line whose `episode` and `map` equal the level being played (`gameepisode`, `gamemap`). So a line whose numbers do not match its lump name is used for the map its numbers give, and a map with `-1` numbers is never updated (and not shown in the level table).
- Every line with fifteen fields is loaded, duplicates included. Of lines with the same episode and map, only the first is updated; the others are kept unchanged and written back.
- Lines are written back in the order they are held: the order of the file, or, for a list that was just created (see [Creating the list](#creating-the-list)), sorted by episode and map. Loaded lines are never sorted.
- The only case-insensitive name comparison (`strncasecmp`) is in `dsda_CreateWadStats`, which skips a map name already in the list it is building.

Times are in tics (35 per second). Example:

```
1
1234
MAP01 1 1 4 1043 1190 -1 3 25 20 6 2 20 8 2
```

## Update rules

`dsda_WadStatsExitMap` runs when a level is finished:

- Nothing is recorded during demo playback, or for a map not in the list.
- `total_exits` always goes up. Without monsters (`-nomonsters`) and on the custom skill nothing else changes.
- A higher skill than `best_skill` becomes the new `best_skill`; when the old one was below the second-highest skill, the times and best counts are cleared first.
- The other fields are only updated on a skill at least `best_skill`, or on the second-highest skill (Ultra-Violence).
- Times only count when the map was the first level finished since `levels_completed` was last reset (by `G_InitNew` or `G_PlayerReborn`), so they are single-level times.
- `best_kills` and `best_max_time` are not updated on a skill where monsters respawn.

## Creating the list

When `stats.txt` is missing or has no valid map lines, `dsda_CreateWadStats` builds the list from the lumps: every `THINGS` or `TEXTMAP` lump names the map before it.
It scans from the last lump backwards and, once it has found a PWAD map, stops at the first IWAD lump, so with a PWAD that has maps only the PWAD's maps are listed.
The list is sorted by episode, then map, with unnumbered maps last.

## Limits

- `lump` is read with `%8s`, so a name is at most 8 characters.
- The version must be at most `1`.

## Quirks

- If the first two lines are not numbers or the version is too new, a warning is logged and the file is deleted (`M_remove`).
- A map line that does not hold fifteen fields is skipped without a warning.
- Reading stops at the end of the lines; blank lines are skipped, because the file is split on `\n` and `\r` with `strtok`.
- `dsda_SplitString` sizes its array of lines by counting `\n` only, but splits on `\r` too. A file whose lines end in a bare `\r` (no `\n`) has more lines than slots, so the split writes past the end of the array (undefined behaviour). Write `\n` or `\r\n` line ends.
- If the file was loaded, maps added to the WADs later are not added to it.
- The file is not written when the list is empty, or after `wad_stats.forget`.

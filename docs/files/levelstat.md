# `levelstat.txt`

A text report with one line per finished level: the level's time, the running total time, and the kills, items and secrets.
The game keeps the lines in memory and rewrites the whole file every time a level is finished, so the file always holds every level finished since the game started.
Speedrunners and the spec suite (`spec/src/Levelstat.cpp`) read it to get the time of a demo.

## Written by / read by

| | |
| --- | --- |
| Command-line argument | `-levelstat` (sets `stats_level`) |
| Collected by | `e6y_G_DoCompleted` (`e6y.cpp`), called from `G_DoCompleted` (`g_game.cpp`) when a level ends |
| Written by | `e6y_WriteStats` (`e6y.cpp`) |
| Read by | nothing in the game |

## Name and location

`levelstat.txt`, opened with `M_OpenFile` by that relative name, so it is in the current working directory.
It is opened in binary mode (`"wb"`) and truncated on every write.

## Format

Plain text, one line per finished level, in the order the levels were finished.
Every line ends in `\r\n` on every platform (the format string has it, and binary mode keeps it).

`e6y_WriteStats` first builds a `printf` format, then prints each line with it.
With the widths filled in, the line format is:

```
%s - %<T>d:%05.2f (%<TT>d:%02d)  K: %<AK>d/%-<TK>d%<PK>s  I: %<AI>d/%-<TI>d%<PI>s  S: %<AS>d/%-<TS>d %<PS>s\r\n
```

| Field | Value |
| --- | --- |
| `%s` | Map lump name from `dsda_MapLumpName`, such as `MAP01` or `E1M1`. An `s` is appended when the level was left by the secret exit (`secretexit`). |
| `%<T>d:%05.2f` | Level time (`leveltime`): whole minutes, then seconds with two decimals (rounded by `printf`). |
| `(%<TT>d:%02d)` | Total time (`totalleveltimes`): whole minutes, then whole seconds. |
| `K: a/b` | Kills: the sum over players of `killcount - maxkilldiscount`, then `totalkills`. |
| `I: a/b` | Items: the sum of the players' `itemcount`, then `totalitems`. |
| `S: a/b` | Secrets: the sum of the players' `secretcount`, then `totalsecret`. |
| `%<P*>s` | With two or more players in the game: ` (p1+p2+...)`, each player's own count in player order. With one player: empty. |

Times are counted in tics, 35 per second (`TicRate`).
Minutes are `tics / 35 / 60`; level seconds are `(tics % 2100) / 35.0`; total seconds are `(tics % 2100) / 35`.

`totalleveltimes` is computed in `G_DoCompleted` before the line is collected:

- Doom and Heretic add each level's time rounded down to a whole second, so the total ignores the fractions.
- Hexen copies the console player's `worldTimer`.

Each width (`<T>`, `<TT>`, `<AK>`, ...) is the number of digits of the largest value of that column over all levels in the file (for the times, the largest number of minutes).
Columns are therefore aligned, and the same level can be printed with different padding as more levels are added.
The "found" counts are right-aligned, the totals left-aligned.

Example (single player, two levels):

```
MAP01 -  1:24.14 ( 1:24)  K:  10/10   I:  5/5   S: 1/2 
MAP02 - 11:54.29 (13:18)  K: 120/125  I: 20/22  S: 3/3 
```

Example (two players, one level):

```
E1M1 - 1:24.14 (1:24)  K: 25/30 (15+10)  I: 5/9 (3+2)  S: 1/2  (1+0)
```

## Limits

- The map name is kept in `timetable_t::map`, 16 bytes; the secret-exit `s` is only added when the name is shorter than 15 characters.
- Each per-player breakdown is built in a 200-byte buffer (`tmpdata_t`) and is cut off silently beyond it.

## Quirks

- There is a space before the secrets breakdown but not before the kills and items ones. In single player each line therefore ends with a space (before `\r\n`); with several players the secrets breakdown follows two spaces.
- Within one run the total time only grows, so the last line has the largest total and its total is not padded. The spec suite relies on that (`Levelstat::TotalTime`).
- The lines are never cleared while the program runs (`numlevels` only grows), so levels from an earlier game in the same session stay in the file.
- If the file cannot be opened, an error is logged and the report is skipped for that level; the next level tries again.

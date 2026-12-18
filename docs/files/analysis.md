# `analysis.txt`

A text report of facts about the run: the options it was played with, what the player did and did not do, and the speedrun category it qualifies for.
It is written once, when the program exits.
Demo archives and the spec suite (`spec/src/Analysis.cpp`) read it, mostly for the `category` line.

## Written by / read by

| | |
| --- | --- |
| Command-line argument | `-analysis` (sets `dsda_analysis`) |
| Written by | `dsda_WriteAnalysis` (`dsda/analysis.cpp`), from `I_EssentialQuit` (`SDL/i_main.cpp`), which also runs on an error exit |
| Collected by | the `dsda_Watch*` functions in `dsda.cpp`, into `dsda_run_stats` (`AnalysisRunStats`, `dsda/analysis.hpp`) |
| Read by | nothing in the game. `struct Analysis` (`dsda/analysis_report.hpp`) lists every key; the spec suite parses the file back into it. |

## Name and location

`analysis.txt` in the current working directory, opened with `std::ofstream` in text mode, so lines end in `\n` (`\r\n` on Windows).
The name is fixed; no argument changes it. An existing file is overwritten.
If it cannot be opened, `Unable to open analysis.txt for writing!` goes to standard error and nothing is written.

## Format

Twenty lines, always in this order, each `key value` separated by one space.
Flags are `0` or `1`.

`nomonsters`, `respawn`, `fast` and `coop_spawns` show the game variables, set by `dsda_ResetGameModifiers` (`dsda/skill_info.cpp`): from `-nomonsters`, `-respawn`, `-fast` and `-coop_spawns` while recording or playing a demo, else from the matching settings (`dsda_coop_spawns`, ...).

The run stats start over on every new game (`dsda_WatchDeferredInitNew`, `dsda.cpp`).
`100k`, `100s`, `missed_monsters`, `missed_secrets` and `weapon_collector` are only updated when a level is finished (`dsda_WatchLevelCompletion`), so an unfinished level does not count for them.
The other flags change during play.

| Key | Value | Meaning |
| --- | --- | --- |
| `skill` | integer | `gameskill + 1`: 1 for the easiest skill, 4 for Ultra-Violence, 5 for Nightmare. |
| `nomonsters` | flag | No monsters (`nomonsters`). |
| `respawn` | flag | Respawning monsters (`respawnparm`). |
| `fast` | flag | Fast monsters (`fastparm`). |
| `pacifist` | flag | No player damaged a monster. Damage done by a barrel (or Heretic pod) the player damaged counts as the player's; telefrags do not count. |
| `stroller` | flag | No player ever strafed or moved forward or back faster than the class's `stroller_threshold`. Forced to 0 when `pacifist` is 0. |
| `reality` | flag | No player took any damage. |
| `almost_reality` | flag | Players took damage only from sectors (no inflictor, such as nukage), and were not crushed while vulnerable. Forced to 0 when `reality` is 1. |
| `reborn` | flag | A player was reborn after dying. |
| `100k` | flag | In every finished level the players' kills summed to at least `totalkills`. |
| `100s` | flag | In every finished level the players found every secret. |
| `missed_monsters` | integer | Over the finished levels: monsters still alive at the exit that count for "max" (counted kill, not friendly, not spawned by the Icon of Sin). |
| `missed_secrets` | integer | Over the finished levels: `totalsecret` minus the secrets found. |
| `weapon_collector` | flag | At every level exit no weapon pickup was left on the map. Forced to 0 when no weapon pickup ever spawned. Only Doom's weapon sprites count (`dsda_IsWeapon`). |
| `tyson_weapons` | flag | No weapon other than fist, pistol and chainsaw was fired. |
| `turbo` | flag | Some tic had a side or forward move above the class's `turbo_threshold`. |
| `solo_net` | flag | `-solo-net`. |
| `coop_spawns` | flag | Coop thing spawns in single player (`coop_spawns`). |
| `category` | text | The category from `dsda_DetectCategory`, one of the names below. The only value with spaces: everything after the first space. |
| `signature` | integer | The `FEATURES` signature of the demo (`Signature`, `dsda/exdemo_signature.hpp`): `-1` invalid, `0` none, `1` signed. |

Example of the start of a file:

```
skill 4
nomonsters 0
respawn 0
fast 0
pacifist 0
```

## Categories

`category` is one of the names in `k_categoryNames` (`dsda/analysis_category.hpp`):
`Other`, `NoMo`, `NoMo 100S`, `UV Respawn`, `UV Fast`, `UV Max`, `UV Tyson`, `Stroller`, `Pacifist`, `UV Speed`, `NM 100S`, `NM Speed`.

`dsda_DetectCategory` picks it in this order:

1. `Other` for a demo with extended commands (defined below), `turbo`, `coop_spawns`, `solo_net` or `reborn`.
2. On skill 4 (Ultra-Violence):
   - only `nomonsters`: `NoMo 100S` if the run had secrets and found all of them, else `NoMo`;
   - only `respawn`: `UV Respawn` if 100% kills and secrets, with monsters and (secrets or counted monsters) present, else `Other`;
   - only `fast`: `UV Fast` if the "max" rule holds, else `Other`;
   - any other mix of those three: `Other`;
   - none of them: `UV Max` if the "max" rule holds; `UV Tyson` if no monster was missed, `tyson_weapons` is 1 and there were counted monsters; `Stroller` if there were monsters and `stroller` is 1; `Pacifist` if there were monsters and `pacifist` is 1; else `UV Speed`.
3. On skill 5 (Nightmare): `Other` with `nomonsters`; `NM 100S` if the run had secrets and found all of them; else `NM Speed`.
4. Any other skill: `Other`.

The "max" rule: `missed_monsters` is 0, `100s` is 1, and the run had secrets or counted monsters.

A "demo with extended commands" is a demo in the [DSDA format](demo/dsda.md), whose commands each carry the extra actions byte ([tics.md](demo/tics.md#the-actions-byte-dsda-demos)).
`dsda_DetectCategory` asks `dsda_ExCmdDemo` (`dsda/excmd.cpp`), which returns a flag that is:

- set when a demo is recorded in the DSDA format (`dsda_ApplyDSDADemoFormat`, `dsda/demo.cpp`): with `-dsdademo`, on a map in an advanced (ZDoom-style or UDMF) format, or after the console command `demo.start`;
- set when a played demo has the DSDA prefix (`dsda_ReadDSDADemoHeader`);
- cleared at the start of reading every demo header (`G_ReadDemoHeaderEx`, `g_game.cpp`), so a vanilla, Boom or MBF demo read later clears it.

It depends only on the format, not on what the commands contain: a DSDA-format demo is `Other` even if it never jumps, saves, loads or uses a cheat.
Without a demo (`-analysis` while just playing) the flag stays off.

## Limits

None of its own.

## Quirks

- `dsda_DetectCategory` runs before the lines are written and changes `stroller`, `almost_reality` and `weapon_collector` (see the table), so the file shows the adjusted values.
- The skill numbers 4 and 5 are fixed (`k_Skill_UltraViolence`, `k_Skill_Nightmare`), even when MAPINFO adds skills.

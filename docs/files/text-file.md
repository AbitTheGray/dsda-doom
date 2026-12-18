# Demo text file (`-export_text_file`)

A text file in the layout the Doom Speed Demo Archive expects next to a demo: WADs, map or movie, skill, category, executable, time, author, and an empty comments section to fill in by hand.
It is written once, when the program exits after playing back a demo.

## Written by / read by

| | |
| --- | --- |
| Command-line argument | `-export_text_file`, with a demo played back (`-playdemo`, `-playlump`, `-fastdemo`, `-timedemo` or `-recordfromto`) |
| Written by | `dsda_ExportTextFile` (`dsda/text_file.cpp`), from `I_EssentialQuit` (`SDL/i_main.cpp`) |
| Read by | nothing in the game |

## Name and location

`dsda_TextFileName` takes the playback name exactly as it was given on the command line (`dsda_PlaybackName`), not the path the file was found at:

- a name ending in `.lmp` (in any case) gets that ending replaced by `.txt`;
- any other name gets `.txt` appended.

So `-playdemo demos/run.lmp` writes `demos/run.txt` and `-playdemo run` writes `run.txt`, relative to the current working directory.
Without a demo being played back, no file is written.
An existing file is overwritten.

## Format

Plain text, binary mode, so lines end in `\n` on every platform.
The labels are padded so the values start in column 12.

```
Doom Speed Demo Archive
https://dsdarchive.com/

Iwad:      <iwad>
Pwad:      <pwad>
Map:       <map>                  (or)  Movie:     <movie>
Skill:     <skill>
Category:  <category>
Exe:       <program> <version> -complevel <n>

Time:      <time>

Author:    <name>

Comments:
```

| Line | Value |
| --- | --- |
| `Iwad:` | The `-iwad` argument as typed, without its directory (`PathFindFileName`), with or without an extension as typed. Left out when the IWAD was found without `-iwad`. |
| `Pwad:` | The first entry of the `-file` list, as typed, without its directory, with whatever extension it has as typed (`.wad`, `.zip`, `.lmp`, `.deh`, `.bex`, or none; other extensions stop the game in `dsda_Loadfiles`). Left out when the list is empty. |
| `Map:` | For a single level (start map equals the last finished map): `dsda_MapLumpName` of the start map. |
| `Movie:` | Otherwise: `Episode 1` to `Episode 4` or `D2All` for a whole episode or game (`dsda_Movie`), else `<first map> - <last finished map>`. |
| `Skill:` | `gameskill + 1`. |
| `Category:` | `dsda_DetectCategory`, the same names as in [analysis.md](analysis.md). |
| `Exe:` | `PROJECT_STRING` (the project name and version from CMake), then `-complevel` and the number of `compatibility_level`. |
| `Time:` | Single level: the last finished level's time as `m:ss.cc` (`{}:{:05.2f}`). Movie: `totalleveltimes` as `m:ss` (`{}:{:02}`). |
| `Author:` | The `dsda_player_name` setting (default `Anonymous`). |

What the `Iwad:` and `Pwad:` lines show (`dsda_ExportTextFile` prints the argument values; it does not look at the files loaded):

- The directory is removed up to the last `/`, `\` or `:`. The extension is never added or removed: `-iwad doom2` gives `Iwad:      doom2`, `-iwad iwads/DOOM2.WAD` gives `Iwad:      DOOM2.WAD`.
- The `-file` list holds, in this order, the `-file` arguments, then the loose file names before the first option on the command line (`DoLooseFiles`, `d_main.cpp`) that end in `.wad`, `.zip`, or in anything but `.lmp`, `.deh` and `.bex`. So a first `-file` that is a `.zip` or a `.deh` is shown with that name (`-file mod.zip` gives `Pwad:      mod.zip`); the files after it are not shown at all.
- A loose `.deh` or `.bex` goes to `-deh` and never shows. A loose `.wad` that is an IWAD goes to `-iwad` and shows as `Iwad:`.
- When the played demo has a [footer](demo/footer.md) and neither `-iwad` nor `-file` was given, the footer's PWADs are added to the `-file` list as the paths where they were found, so `Pwad:` shows the first of them, without its directory. The footer's IWAD is loaded without being added to `-iwad`, so there is no `Iwad:` line.

The episode names for `Movie:`:

| Game | Start map | Last map | Name |
| --- | --- | --- | --- |
| Doom II and Final Doom (`GameMode::Commercial`) | 1 | 10 | `Episode 1` |
| Doom II and Final Doom | 11 | 20 | `Episode 2` |
| Doom II and Final Doom | 21 | 30 | `Episode 3` |
| Doom II and Final Doom | 1 | 30 | `D2All` |
| other games | 1 | 8 | `Episode <gameepisode>`, for episodes 1 to 4 |

## Limits

None of its own.

## Quirks

- If the file cannot be opened, the game stops with the fatal error `Unable to export text file!`.
- The last finished map (`dsda_last_gamemap`) is 0 until a level is finished. What `Map:`/`Movie:` shows for a demo that finishes no level was not checked.
- `dsda_startmap` holds only a map number, and the movie name and both ends of the map range use `gameepisode` as it is at exit. What this gives for a run that crosses episodes was not checked.

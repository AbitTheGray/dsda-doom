# Files the game reads and writes

One page per file format, written from the code that reads or writes it (`prboom2/src`).
Where a format is structured (a WAD and its lumps, a demo), it has a directory with a `README.md` of its own.
Standard formats the game only hands to a library (PNG, ZIP, MIDI, Ogg Vorbis, FLAC, ...) are not described here; their pages say what the game does around them.

Code is referenced by file and function or structure name, not by line number.
All binary numbers are little-endian unless a page says otherwise.

## Names

Lumps are found by name in the merged directory of all loaded WADs: at most 8 characters, case ignored, and when several files have a lump of the same name the one loaded last wins (see [Names and lookup](wad/README.md#names-and-lookup)).
Some lumps are found by position instead (the lumps of a map after its marker, Heretic and Hexen fonts), and some code compares names itself, case-sensitively:

- sprite names (4 characters, upper case) and their frame letters;
- the first letter of a doubled marker (`SS_START` is a marker, `ss_start` is not);
- the IWAD checks in `CheckIWAD` and the IWAD fallback for `ANIMATED`/`SWITCHES`;
- the lumps inside a demo footer, where the first one of a name wins;
- Hexen `SNDINFO` sound tags; and the keys of `OPTIONS`, `DSDAHUD` and the configuration file.

Each page says how its own lump or file is named and found, usually in a "Name and lookup" section near the top.
Files on disk are opened by the name given, so on a case-sensitive file system their case matters.

## WAD files and their lumps

| File | What it is | Page |
| --- | --- | --- |
| `*.wad` (IWAD, PWAD), single `*.lmp` lumps, `*.zip` | The container for all game data: a header and a directory of named lumps. | [wad/](wad/README.md) |
| Map lumps (`THINGS`, `LINEDEFS`, `SIDEDEFS`, `VERTEXES`, `SEGS`, `SSECTORS`, `NODES`, `SECTORS`, `REJECT`, `BLOCKMAP`, `BEHAVIOR`, `TEXTMAP`, ...) | One level: its geometry, things, BSP tree and scripts, in the Doom, Hexen or UDMF format. | [wad/maps/](wad/maps/README.md) |
| Graphics lumps (patches, flats, `PLAYPAL`, `COLORMAP`, `TEXTURE1`/`TEXTURE2`, `PNAMES`, `TRANMAP`, `ENDOOM`, ...) | Pictures, palettes and the lookup tables the renderer draws with. | [wad/graphics/](wad/graphics/README.md) |
| Sound and music lumps (sound effects, music, `GENMIDI`, `SNDINFO`, `SNDSEQ`, `MUSINFO`, ...) | Sound effects, music and the scripts that name and sequence them. | [wad/sound/](wad/sound/README.md) |
| Definition lumps (`DEHACKED`, `UMAPINFO`, `MAPINFO`, `ANIMATED`, `SWITCHES`, `ANIMDEFS`, `GAMEINFO`, `OPTIONS`, `COMPLVL`, `DSDAPREF`, `DSDAHUD`, ...) | Text and binary lumps that change the game's data, levels and settings. | [wad/definitions/](wad/definitions/README.md) |
| `*.deh`, `*.bex` | DeHackEd and BEX patch files: the same text as a `DEHACKED` lump. | [wad/definitions/dehacked.md](wad/definitions/dehacked.md) |
| SoundFont file (`snd_soundfont`, `*.sf2`) | The instruments FluidSynth plays music with; the page says when the `SNDFONT` lump is used instead. | [wad/sound/sndfont.md](wad/sound/sndfont.md) |

## Demos and replays

| File | What it is | Page |
| --- | --- | --- |
| `*.lmp` demo, `DEMO1`...`DEMO4` lumps | A recorded game: a header with the settings and the player's commands for every tic. | [demo/](demo/README.md) |
| `*.gst` ghost | Where the players were on every tic of a game, shown as translucent "ghosts" in a later game. | [ghost.md](ghost.md) |

## Saved state

| File | What it is | Page |
| --- | --- | --- |
| `*.dsg` savegame | A saved game. | [savegame.md](savegame.md) |
| `*.kf` key frame | A snapshot of the game taken during play, used to rewind or to skip around in demo playback. | [key-frame.md](key-frame.md) |

## Configuration

| File | What it is | Page |
| --- | --- | --- |
| `dsda-doom.cfg` (or the file given with `-config`) | The settings: options and the key, mouse and game controller bindings. | [config.md](config.md) |
| `-hud` file | A HUD layout, the same text as the `DSDAHUD` lump. | [wad/definitions/dsdahud.md](wad/definitions/dsdahud.md) |
| Console script files | Console commands run from a file. | [console-script.md](console-script.md) |

## Output: reports, statistics and logs

| File | What it is | Page |
| --- | --- | --- |
| `levelstat.txt` | Time, kills, items and secrets of every finished level (`-levelstat`). | [levelstat.md](levelstat.md) |
| `analysis.txt` | Facts about a run: the options, what the player did, the speedrun category it qualifies for (`-analysis`). | [analysis.md](analysis.md) |
| `stats.txt` | The player's record for each map of the loaded WADs: best skill and times, kills, items, secrets. | [wad-stats.md](wad-stats.md) |
| `*_splits.txt` | Best and reference times of every level of a run, to compare a new attempt with earlier ones. | [splits.md](splits.md) |
| Demo text file (`-export_text_file`) | The text file the Doom Speed Demo Archive expects next to a demo. | [text-file.md](text-file.md) |
| DEH log (`-dehout`) | What the DEHACKED parser did. | [deh-log.md](deh-log.md) |
| `*_stdout.txt`, `*_stderr.txt` | The output of the encoders run while recording a video (`-viddump`). | [capture-logs.md](capture-logs.md) |
| Screenshots | Pictures of the screen. | [screenshot.md](screenshot.md) |
| `tranmap_NN.dat` | A cached translucency table. | [wad/graphics/tranmap.md](wad/graphics/tranmap.md) |

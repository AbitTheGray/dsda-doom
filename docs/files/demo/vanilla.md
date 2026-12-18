# Doom headers (1.2 and 1.4 to 1.9)

The original Doom executables wrote two kinds of header.
Doom 1.2 and earlier wrote 7 bytes and no version; its first byte is the skill.
Doom 1.4 and later wrote 13 bytes, starting with a version number between 104 and 111.
This game reads both and writes only the second kind.
Neither header stores the compatibility level, so the code works it out from the version and the loaded IWAD, unless `-complevel` (or the [footer](footer.md)) gives it.

## Name and lookup

These headers are part of a demo file (`*.lmp`) or a demo lump (`DEMO1`...); it has no name of its own.
How the game finds the file or lump, and how it names the files it writes, is in [README.md](README.md#name-and-lookup).

## Read by / written by

| Direction | Function | File |
| --- | --- | --- |
| Read | `G_ReadDemoHeaderEx` (the `demover < 200` branch), `G_GetOriginalDoomCompatLevel` | `g_game.cpp` |
| Write | `G_BeginRecording` (the `!raven` branch) | `g_game.cpp` |

## Layout

What each header field changes in playback is summed up in [README.md](README.md#what-the-header-changes-in-playback); what a writer must produce, in [README.md](README.md#writing-a-demo-that-plays-back).

### Doom 1.2 (first byte 0...4, not Heretic or Hexen)

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 1 | uint8 | Skill, 0...4. Also the byte the code reads as `demover`. |
| 1 | 1 | uint8 | Episode |
| 2 | 1 | uint8 | Map |
| 3 | 4 | uint8[4] | Player 1...4 in game (non-zero = in game) |
| 7 | | | Commands, 4 bytes each ([tics.md](tics.md)) |

Total: 7 bytes.
The header has no deathmatch, respawn, fast, no-monsters or console player.
The code sets deathmatch and console player to 0 and takes respawn, fast and no-monsters from the command line (`-respawn`, `-fast`, `-nomonsters`) or from the footer's `CMDLINE`.

### Doom 1.4 to 1.9 (first byte 104...111)

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 1 | uint8 | Version, 104...111 |
| 1 | 1 | uint8 | Skill, 0...4 |
| 2 | 1 | uint8 | Episode |
| 3 | 1 | uint8 | Map |
| 4 | 1 | uint8 | Deathmatch: 0 none, 1 `-deathmatch`, 2 `-altdeath` (as `d_main.cpp` sets it) |
| 5 | 1 | uint8 | Respawn (`-respawn`) |
| 6 | 1 | uint8 | Fast monsters (`-fast`) |
| 7 | 1 | uint8 | No monsters (`-nomonsters`) |
| 8 | 1 | uint8 | Console player: whose view is shown |
| 9 | 4 | uint8[4] | Player 1...4 in game |
| 13 | | | Commands, 4 bytes each, 5 with long tics ([tics.md](tics.md)) |

Total: 13 bytes.
The deathmatch values 0, 1 and 2 are not checked by the header code; it stores whatever byte it finds.

Both layouts hold exactly 4 player bytes: the code reads `g_maxplayers` bytes, which is 4 for Doom.
`-consoleplayer N` overrides the console player, if player N is in game.
If player 2 is in game, the game runs as a net game.

## Variants

| Version | Compatibility level (when `-complevel` is not given) | Command size | Written by this game for |
| --- | --- | --- | --- |
| 0...4 (no version) | Always 0 (Doom 1.2), even with `-complevel` | 4 | Never |
| 104...106 | 1 (Doom 1.666) | 4 | Complevel 1 writes 106 |
| 107, 108 | As 109 | 4 | Never |
| 109 | 2 (Doom/Doom 2 1.9), 3 (Ultimate Doom) when the IWAD is the retail Doom, 4 (Final Doom) for TNT or Plutonia | 4 | Complevels 0, 2, 3, 4, 5 and 7 |
| 110 | 6 (TASDoom) | 4 | Complevel 6 |
| 111 | As 109 | 5 (long tics) | Any of complevels 0...7 with `-longtics` |

`G_GetOriginalDoomCompatLevel` makes the choice.
A `-complevel` from the command line, or from the footer's `CMDLINE` when the command line has none, wins over all of the table, except for the 7-byte header.
The commands are in TASDoom byte order whenever the level ends up 6, whatever the version: a 109 header with `-complevel 6` is read in that order, a 110 header with `-complevel 2` is not ([tics.md](tics.md#tasdoom-complevel-6-4-bytes)).
The footer of a demo recorded at complevels 0...6 always carries `-complevel` ([footer.md](footer.md)), because the header cannot.

## Limits and validation

| Check | Result |
| --- | --- |
| The first byte is outside 0...4, 104...111, 200...214, 221 and 255 | Fatal "Unknown demo format" |
| The file is shorter than the header (`CheckForOverrun`) | During playback: fatal "wrong demo header". When only looking for the end marker: no header (see the quirks of [footer.md](footer.md)). |
| 7-byte header, the file's last byte is the end marker, and the game is not Heretic or Hexen: the file size is not 8 + 4n | Fatal "Unrecognised demo format." |
| 7-byte header, last byte is the end marker, not Hexen: map is above 9, or byte 4 or byte 6 is 2 | Fatal "Unrecognised demo format." (byte 4 or 6 being 2 is how a Hexen demo with a Mage looks) |

The last three checks are e6y's guards against feeding a Heretic or Hexen demo to Doom, and the reverse.
They only run when the last byte of the demo is the end marker.
A demo file is checked twice: whole, when the end marker is searched for at start-up, and again for playback after the footer is split off at the marker found with Doom's 4-byte steps.

The header itself cannot tell a Heretic demo from a Doom 1.2 one, and the guards let many Heretic demos through:

- A Heretic demo is 8 + 6n bytes (n commands), which is 8 + 4m whenever n is even; with long tics it is 8 + 7n, which is 8 + 4m when n is a multiple of 4.
- Heretic maps are 1...9, and its "player in game" bytes 4 and 6 are 0 or 1 as this game writes them, so not 2.
- A Heretic demo with bytes after the marker (a footer) is not checked as a whole, and the part split off for playback always ends on a 4-byte step, so it is 8 + 4m bytes.

Of the 1070 Heretic demos in `spec/support/lmps`, 650 get through when played as Doom: 434 of the 854 that end on the end marker pass all three checks, and all 216 with bytes after the marker get through. The other 420 fail the size check. (A script applied the three checks as the code does, as a lump and as a file; both give 650.)
Those 650 then play as Doom 1.2 demos with the wrong command size ([README.md](README.md#which-game-reads-it)).

## Quirks

- The console player byte is not range-checked: `G_ReadDemoHeaderEx` stores it in `consoleplayer` (and `displayplayer`) whatever its value, and does not check that the player is in game. Only `-consoleplayer N` is checked.
- A demo recorded at complevel 0 gets a version 109 header. On playback, the version alone would select complevel 2, 3 or 4; the footer's `-complevel 0` is what makes it play back correctly.
- Complevel 7 ("Boom compatibility") also gets a 109 header; see [boom-mbf.md](boom-mbf.md).
- With `-longtics`, every complevel from 0 to 7 writes version 111, including TASDoom (complevel 6). The TASDoom command writer ignores long tics, so such a demo has 4-byte commands under a header that announces 5 (see the quirks in [tics.md](tics.md)).

## Checked against real files

All 17 Doom demos in `spec/support/lmps` have version 109 and a 13-byte header; two of them (`cm20k222.LMP`, `cm20t222.LMP`) have two players.
Their commands end exactly on the end marker.
No demo of version 0...4 (Doom), 104...108, 110 or 111 is in the repository; those rows are checked against the code only.

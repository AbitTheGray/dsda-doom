# Heretic and Hexen headers

Heretic and Hexen demos have no version byte.
Like a Doom 1.2 demo, the header starts with the skill, then the episode and the map.
The fourth byte is both "player 1 is in game" and a set of flags for the options the header has no other room for.
Hexen adds a player class byte for each of its 8 players.
Nothing in the file says whether it is a Doom 1.2, Heretic or Hexen demo: the code reads it as whichever game is running.
That is chosen at start-up from `-heretic`, `-hexen` or the IWAD's file name, before the demo is read; an IWAD named only in the demo's [footer](footer.md) cannot switch it ([README.md](README.md#which-game-reads-it)).

## Name and lookup

These headers are part of a demo file (`*.lmp`) or a demo lump (`DEMO1`...); it has no name of its own.
How the game finds the file or lump, and how it names the files it writes, is in [README.md](README.md#name-and-lookup).

## Read by / written by

| Direction | Function | File |
| --- | --- | --- |
| Read | `G_ReadDemoHeaderEx` (the `demover < 100` branch, then the `hexen` player loop) | `g_game.cpp` |
| Write | `G_BeginRecording` (the last `else` branch, "versionless raven") | `g_game.cpp` |
| Flag bits | `RavenDemoFlag` | `g_game.cpp` |

## Layout

What each header field changes in playback is summed up in [README.md](README.md#what-the-header-changes-in-playback); what a writer must produce, in [README.md](README.md#writing-a-demo-that-plays-back).

### Heretic

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 1 | uint8 | Skill, 0...4 (read as `demover`) |
| 1 | 1 | uint8 | Episode |
| 2 | 1 | uint8 | Map |
| 3 | 1 | uint8 | Player 1 in game, and the flags below |
| 4 | 3 | uint8[3] | Player 2...4 in game |
| 7 | | | Commands, 6 bytes each, 7 with long tics ([tics.md](tics.md)) |

Total: 7 bytes (`g_maxplayers` is 4).

### Hexen

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 1 | uint8 | Skill, 0...4 (read as `demover`) |
| 1 | 1 | uint8 | Episode |
| 2 | 1 | uint8 | Map |
| 3 | 1 | uint8 | Player 1 in game, and the flags below |
| 4 | 1 | uint8 | Player 1 class |
| 5 | 14 | 7 × (uint8, uint8) | For players 2...8: in game, then class |
| 19 | | | Commands, 6 bytes each, 7 with long tics ([tics.md](tics.md)) |

Total: 19 bytes (`g_maxplayers` is 8).
The class byte is `PClass` minus 1: 0 Fighter, 1 Cleric, 2 Mage (`PClass` in `doomdef.hpp`).

### The flag byte (offset 3)

| Bit | Mask | `RavenDemoFlag` | Meaning when read | Written by this game (`G_BeginRecording`) |
| --- | --- | --- | --- | --- |
| 0 | `0x01` | `PlayerOne` | Player 1 is in game | Always |
| 1 | `0x02` | `NoMonsters` | Sets `-nomonsters` | When `nomonsters` is set (`-nomonsters`) |
| 4 | `0x10` | `LongTics` | Commands use long tics (also turned on by `-longtics` on the command line) | Never (see the quirks) |
| 5 | `0x20` | `Respawn` | Sets `-respawn` | When `respawnparm` is set (`-respawn`) |

The other bits are ignored when read and written as 0.
So this game writes `0x01`, `0x03`, `0x21` or `0x23`.
The flags only add to the command line: `-respawn`, `-fast` and `-nomonsters` given there still apply when the bit is clear.
There is no fast-monsters bit.

Player 1 counts as in game when the whole byte is non-zero, not when bit 0 is set.
Heretic stores the byte itself in `playeringame[0]`; Hexen stores `byte != 0`.

## Variants

| Game | Compatibility level | Command size |
| --- | --- | --- |
| Heretic | Always 0 (`dsda_CompatibilityLevel` returns Doom 1.2 for Heretic and Hexen, and the 7-byte header path sets it too) | 6, or 7 with long tics |
| Hexen | Always 0 | 6, or 7 with long tics |

## Limits and validation

The checks of the 7-byte Doom header ([vanilla.md](vanilla.md)) apply here too, with these differences:

| Check | Heretic | Hexen |
| --- | --- | --- |
| File size is 8 + 4n | Not checked | Not checked |
| Map above 9 is fatal | Checked | Not checked |
| Byte 4 or byte 6 equal to 2 is fatal | Checked (in Heretic these are the "in game" bytes of players 2 and 4) | Not checked |

Like the Doom checks, they only run when the demo's last byte is the end marker.
A header shorter than the code needs is fatal during playback ("wrong demo header").

## Quirks

- The Hexen class byte is not range-checked: `PlayerClass[i]` becomes the byte plus 1 whatever its value, so 3 gives `PClass::Pig` and larger values are outside `PClass`. What the game then does was not checked.
- `G_BeginRecording` sets `longtics` to 0 at its start and never changes it in the Raven branch, so this game never records the `LongTics` bit and always records Heretic and Hexen with short tics, even with `-longtics`.
- The Hexen player loop checks that `g_maxplayers` (8) bytes remain, but reads 16.
- A Heretic header with 2 in "player 2 in game" or "player 4 in game" is rejected as if it were a Hexen Mage.

## Checked against real files

`spec/support/lmps` has 1070 Heretic demos (the `heretic/` directory and five top-level files the spec suite runs with `-heretic`) and one Hexen demo (`me1c4537.lmp`, run with `-hexen`).
All 1071 decode with the layouts above: the commands, 6 or 7 bytes each, end exactly on the end marker.
The Hexen header is `03 01 01 01 01` followed by 14 zero bytes: skill 3, episode 1, map 1, player 1 in game, class Cleric.

The flag byte across the 1070 Heretic demos:

| Value | Demos | Meaning by the table above |
| --- | --- | --- |
| `0x01` | 761 | Player 1 |
| `0x03` | 90 | Player 1, no monsters |
| `0x21` | 70 | Player 1, respawn |
| `0x02` | 63 | No monsters (bit 0 clear, still in game) |
| `0x20` | 56 | Respawn (bit 0 clear) |
| `0x08` | 23 | Bit 3 only: ignored by the code |
| `0x11` | 3 | Player 1, long tics |
| `0x22`, `0x0b`, `0x09`, `0x10` | 1 each | |

The four demos with bit 4 set decode with 7-byte commands, ending on the last byte of the file.
Walked with 6-byte commands instead, each stops early, on a `0x80` byte inside a command.
As an independent check, the length of each of the 1050 demos in `heretic/list.txt` (commands / players / 35) is at least the time the list claims for it; with the other command size, 952 of them would be shorter than their claimed time.
Bit 3 appears in 25 demos and bit 0 is clear in 144; these files were recorded by other programs, and the code reads them as the table says.
The spec suite's `heretic/list.txt` adds `-nomonsters` to 28 demos and `-respawn` to 29: none of those 57 has the matching bit set, which fits the bits being the only place the header can carry these options.

Nine Heretic demos have 9 extra bytes after the end marker: `DemoEXT:` followed by `0x00` (8 demos) or `0x01` (1 demo).
No code in this repository reads or writes this trailer, now or in its history (the text `DemoEXT` occurs only in the demo files added with the Heretic spec, commit `3591a9201`); it was written by another program.
The samples suggest what the byte means: the one demo with `0x01`, `heretic/159/h2o4-057.lmp`, is the only "NoMo" run of the nine, and the spec suite plays it with `-nomonsters` (`spec/support/lmps/heretic/list.txt`); the eight with `0x00` are runs with monsters.
This is consistent with the byte recording the no-monsters option (one sample with `0x01`, so only weak evidence): that demo's header does not (its fourth byte is `0x01`, without the `NoMonsters` bit `0x02` this game writes), so the other program kept the option in its trailer instead. The 27 other `-nomonsters` Heretic demos in that list have neither the header bit nor a trailer: their option exists only on the command line. All of this is an inference from the files, not from code. This game ignores the trailer, so such a demo needs `-nomonsters` on the command line.
Played as a file, the footer search finds no `PWAD` in it (9 bytes are too few to be searched at all) and the demo plays without a footer; played as a lump, playback stops at the end marker and never reaches it.

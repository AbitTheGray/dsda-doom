# Boom, MBF, PrBoom and MBF21 headers

Boom introduced a header that stores the compatibility level and the game options, so that a demo plays back the same way whatever the player's settings.
It starts with a version byte of 200 or more and a 6-byte signature, then the skill, episode, map, deathmatch and console player, then a block of options, then 32 "player in game" bytes.
MBF and PrBoom kept that layout and filled more of the options block, including a vector of compatibility switches.
MBF21 shortened the options block and made its compatibility vector carry its own length.

## Name and lookup

These headers are part of a demo file (`*.lmp`) or a demo lump (`DEMO1`...); it has no name of its own.
How the game finds the file or lump, and how it names the files it writes, is in [README.md](README.md#name-and-lookup).

## Read by / written by

| Direction | Function | File |
| --- | --- | --- |
| Read the header | `G_ReadDemoHeaderEx` (the `demover >= 200` branch) | `g_game.cpp` |
| Read the options | `G_ReadOptions` (Boom, MBF, PrBoom), `dsda_ReadOptions21` (MBF21) | `g_game.cpp`, `dsda/options.cpp` |
| Apply the level's fixed switches | `G_Compatibility` | `g_game.cpp` |
| Write the header | `G_BeginRecording` (the `mbf_features` and Boom branches) | `g_game.cpp` |
| Write the options | `G_WriteOptions`, `dsda_WriteOptions21` | `g_game.cpp`, `dsda/options.cpp` |
| Options size | `dsda_GameOptionSize` (64, or 46 for MBF21) | `dsda/options.cpp` |

## Layout

What each header field changes in playback is summed up in [README.md](README.md#what-the-header-changes-in-playback); what a writer must produce, in [README.md](README.md#writing-a-demo-that-plays-back).

### Boom (versions 200, 201, 202)

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 1 | uint8 | Version |
| 1 | 6 | bytes | Signature, written as `1d 'B' 'o' 'o' 'm' e6`. Skipped, not checked. |
| 7 | 1 | uint8 | Compatibility flag: 0 = the version's own level, non-zero = level 7 ("Boom compatibility"). Always written 0 (see the quirks). |
| 8 | 1 | uint8 | Skill |
| 9 | 1 | uint8 | Episode |
| 10 | 1 | uint8 | Map |
| 11 | 1 | uint8 | Deathmatch |
| 12 | 1 | uint8 | Console player |
| 13 | 64 | bytes | Options block, below (256 bytes for version 200) |
| 77 | 32 | uint8[32] | Player 1...32 in game; only the first 4 are read (`g_maxplayers`), the rest are skipped. The writer stores players 1...4 and 0 in players 5...32 (`FutureMaxPlayers`, 32). |
| 109 | | | Commands ([tics.md](tics.md)) |

Total: 109 bytes; 301 bytes for version 200, whose options block is 256 bytes (only the first 64 are read; `killough 6/3/98` in the code).

This game writes only versions 201 and 202 here (complevels 8 and 9), never 200.
`G_WriteOptions` writes the whole 64-byte block, the same as for MBF: 0 in the unused bytes 4, 16, 17 and 58 and in the padding 59...63, and in bytes 14...57 the MBF options and switches as they stand, which a Boom level does not read.

### MBF (version 203) and PrBoom (versions 210...214)

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 1 | uint8 | Version |
| 1 | 6 | bytes | Signature, written as `1d 'M' 'B' 'F' e6 00`. For 203 the code reads byte 2 (`'M'`); for 210...214 it skips the signature unchecked. |
| 7 | 1 | uint8 | Boom compatibility flag: written 0, skipped on reading |
| 8 | 5 | uint8[5] | Skill, episode, map, deathmatch, console player |
| 13 | 64 | bytes | Options block, below |
| 77 | 32 | uint8[32] | Player 1...32 in game (first 4 read) |
| 109 | | | Commands |

Total: 109 bytes.

### LxDoom (version 203 with `'B'` at byte 2)

Read only; this game never writes it.
The code does not skip a compatibility byte, so the skill is at offset 7, the options block at 12 and the player bytes at 76.
Total: 108 bytes.
Checked against the code only; there is no LxDoom demo in the repository.

### MBF21 (version 221)

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 1 | uint8 | Version, 221 |
| 1 | 6 | bytes | Signature, written as `1d 'M' 'B' 'F' e6 00`; skipped unchecked |
| 7 | 5 | uint8[5] | Skill, episode, map, deathmatch, console player (no compatibility byte) |
| 12 | 21 + n | bytes | MBF21 options block, below; this game writes n = 25 |
| 33 + n | 32 | uint8[32] | Player 1...32 in game (first 4 read) |
| 65 + n | | | Commands, always with long tics |

Total: 90 bytes as written.

## The options block (Boom, MBF, PrBoom: 64 bytes)

Offsets are from the start of the block.
`G_WriteOptions` always writes all 64 bytes.
`G_ReadOptions` reads bytes 0...13 for every version, and bytes 14...58 only when the level has MBF features (`mbf_features`: level 11 or above).
For Boom levels, `G_Compatibility` sets the MBF options to fixed values instead.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 1 | uint8 | `monsters_remember`: a monster that sees no player goes back to its last enemy (`P_LookForPlayers`, `P_LookForMonsters`) |
| 1 | 1 | uint8 | `variable_friction`: friction sectors (ice and mud) slow or speed things (`P_GetFriction`, `P_XYMovement`) |
| 2 | 1 | uint8 | `weapon_recoil`: firing pushes the player back (`p_pspr.cpp`) |
| 3 | 1 | uint8 | `allow_pushers`: push and pull things (`MT_PUSH`) work (`T_Pusher`) |
| 4 | 1 | uint8 | Unused: written 0, skipped |
| 5 | 1 | uint8 | `player_bobbing`: the player's view bobs while moving (`P_CalcHeight`) |
| 6 | 1 | uint8 | Respawn: `respawnparm`, as `-respawn` |
| 7 | 1 | uint8 | Fast monsters: `fastparm`, as `-fast` |
| 8 | 1 | uint8 | No monsters: `nomonsters`, as `-nomonsters` |
| 9 | 1 | uint8 | `demo_insurance`: when 0, all random classes but `Misc` share one generator; when 1, each class has its own and the logic tic (`boom_logictic`) is mixed in (`P_Random`, `m_random.cpp`) |
| 10 | 4 | uint32, big-endian | `rngseed`, the seed of the random generators (`M_ClearRandom`) |
| 14 | 1 | uint8 | `monster_infighting` (MBF): monsters attack monsters (`P_DamageMobj`, `A_Chase`) |
| 15 | 1 | uint8 | `dogs` (MBF): number of helper dogs: outside net games, one is spawned at each start of players 2 to `dogs` + 1 (`P_SpawnMapThing`) |
| 16 | 2 | bytes | Unused: written 0, skipped |
| 18 | 2 | uint16, big-endian | `distfriend` (MBF): distance friends tend to keep from players, in map units (`P_NewChaseDir`) |
| 20 | 1 | uint8 | `monster_backing` (MBF): monsters may strafe or retreat (`P_NewChaseDir`) |
| 21 | 1 | uint8 | `monster_avoid_hazards` (MBF): monsters avoid hazards such as crushers (`P_SmartMove`) |
| 22 | 1 | uint8 | `monster_friction` (MBF): monsters are affected by friction (`P_Move`) |
| 23 | 1 | uint8 | `help_friends` (MBF): monsters help friends (`A_Chase`) |
| 24 | 1 | uint8 | `dog_jumping` (MBF): helper dogs may jump down ledges towards a target (`P_SmartMove`) |
| 25 | 1 | uint8 | `monkeys` (MBF): changes the 24-unit drop-off test for monsters (`P_TryMove`) |
| 26 | 32 | uint8[32] | The compatibility vector `comp[0...31]`, below (MBF) |
| 58 | 1 | uint8 | Unused (`forceOldBsp`): written 0, skipped |
| 59 | 5 | bytes | Padding: written 0 |

### The compatibility vector

Byte 26 + i of the block is `comp[i]`, where i is the value of `CompOption` (`doomstat.hpp`).
The writer stores `comp[i] != 0`; the reader stores the byte as it is.

| i | `CompOption` | i | `CompOption` | i | `CompOption` | i | `CompOption` |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 0 | `Telefrag` | 8 | `God` | 16 | `Stairs` | 24 | `MaskedAnim` |
| 1 | `DropOff` | 9 | `FallOff` | 17 | `InfCheat` | 25 | `OuchFace` |
| 2 | `Vile` | 10 | `Floors` | 18 | `ZeroTags` | 26 | `MaxHealth` |
| 3 | `Pain` | 11 | `SkyMap` | 19 | `MoveBlock` | 27 | `Translucency` |
| 4 | `Skull` | 12 | `Pursuit` | 20 | `Respawn` | 28 | `LedgeBlock` |
| 5 | `Blazing` | 13 | `DoorStuck` | 21 | `Sound` | 29 | `FriendlySpawn` |
| 6 | `DoorLight` | 14 | `StayLift` | 22 | `Value666` | 30 | `VoodooScroller` |
| 7 | `Model` | 15 | `Zombie` | 23 | `Soul` | 31 | `ReservedLineFlag` |

What each option and switch does is described with the `OPTIONS` lump, which sets the same variables: [../wad/definitions/options.md](../wad/definitions/options.md#game-options).
A switch's key there is `comp_` and its name in lower case (`comp_telefrag` for `Telefrag`; `comp_respawn` for `Respawn`).
`MoveBlock`, `Sound`, `Value666`, `MaskedAnim`, `OuchFace`, `MaxHealth` and `Translucency` have no key there; their meaning was not checked.

After reading, `G_Compatibility` overwrites every switch that was not yet optional at the demo's level with the value that level fixes.
So a byte in the vector only counts from the level at which its option became optional (the `levels` table in `G_Compatibility`).

## The MBF21 options block (21 + n bytes)

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 1 | uint8 | `monsters_remember`: a monster that sees no player goes back to its last enemy (`P_LookForPlayers`, `P_LookForMonsters`) |
| 1 | 1 | uint8 | `weapon_recoil`: firing pushes the player back (`p_pspr.cpp`) |
| 2 | 1 | uint8 | `player_bobbing`: the player's view bobs while moving (`P_CalcHeight`) |
| 3 | 1 | uint8 | Respawn: `respawnparm`, as `-respawn` |
| 4 | 1 | uint8 | Fast monsters: `fastparm`, as `-fast` |
| 5 | 1 | uint8 | No monsters: `nomonsters`, as `-nomonsters` |
| 6 | 4 | uint32, big-endian | `rngseed`, the seed of the random generators (`M_ClearRandom`) |
| 10 | 1 | uint8 | `monster_infighting`: monsters attack monsters (`P_DamageMobj`, `A_Chase`) |
| 11 | 1 | uint8 | `dogs`: number of helper dogs: outside net games, one is spawned at each start of players 2 to `dogs` + 1 (`P_SpawnMapThing`) |
| 12 | 2 | uint16, big-endian | `distfriend`: distance friends tend to keep from players, in map units (`P_NewChaseDir`) |
| 14 | 1 | uint8 | `monster_backing`: monsters may strafe or retreat (`P_NewChaseDir`) |
| 15 | 1 | uint8 | `monster_avoid_hazards`: monsters avoid hazards such as crushers (`P_SmartMove`) |
| 16 | 1 | uint8 | `monster_friction`: monsters are affected by friction (`P_Move`) |
| 17 | 1 | uint8 | `help_friends`: monsters help friends (`A_Chase`) |
| 18 | 1 | uint8 | `dog_jumping`: helper dogs may jump down ledges towards a target (`P_SmartMove`) |
| 19 | 1 | uint8 | `monkeys`: changes the 24-unit drop-off test for monsters (`P_TryMove`) |
| 20 | 1 | uint8 | n, the number of compatibility bytes that follow (`MBF21_COMP_TOTAL`, 25, when written) |
| 21 | n | uint8[n] | Compatibility switches, in the order below |

`variable_friction` and `allow_pushers` are always 1 and `demo_insurance` is always 0 in MBF21; they are not stored.

| j | `CompOption` | j | `CompOption` | j | `CompOption` | j | `CompOption` |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 0 | `Telefrag` | 7 | `Model` | 14 | `StayLift` | 21 | `LedgeBlock` |
| 1 | `DropOff` | 8 | `God` | 15 | `Zombie` | 22 | `FriendlySpawn` |
| 2 | `Vile` | 9 | `FallOff` | 16 | `Stairs` | 23 | `VoodooScroller` |
| 3 | `Pain` | 10 | `Floors` | 17 | `InfCheat` | 24 | `ReservedLineFlag` |
| 4 | `Skull` | 11 | `SkyMap` | 18 | `ZeroTags` | | |
| 5 | `Blazing` | 12 | `Pursuit` | 19 | `Respawn` | | |
| 6 | `DoorLight` | 13 | `DoorStuck` | 20 | `Soul` | | |

This is `mbf21_comp_translation` in `dsda/options.cpp`.
MBF21 drops `MoveBlock`, `Sound`, `Value666`, `MaskedAnim`, `OuchFace`, `MaxHealth` and `Translucency`: `G_Compatibility` sets them to 0.
When n is below 24, `VoodooScroller` is set to 1; when n is below 25, `ReservedLineFlag` is set to 0.
`dsda_ReadOptions21` returns the position after the n bytes, so the block really is 21 + n bytes long.

## Variants

| Version | Byte 2 | Compatibility level | Long tics |
| --- | --- | --- | --- |
| 200, 201 | | Flag 0: 8 (Boom 2.01); else 7 | No |
| 202 | | Flag 0: 9 (Boom 2.02); else 7 | No |
| 203 | `'B'` | 10 (LxDoom) | No |
| 203 | `'M'` | 11 (MBF) | No |
| 203 | other | Not set: the level stays as it was ([below](#versions-204209-and-203-with-another-byte-2)) | No |
| 204...209 | | Not set: the level stays as it was ([below](#versions-204209-and-203-with-another-byte-2)) | No |
| 210, 211, 212, 213 | | 13, 14, 15, 16 (PrBoom 2.1 to 2.4) | No |
| 214 | | 17 (current PrBoom) | Yes |
| 221 | | 21 (MBF21) | Yes |

For these versions `G_ReadDemoHeaderEx` sets the level from the header; it does not consult `-complevel`.

### Versions 204...209, and 203 with another byte 2

No `case` handles them, so the level is not set and nothing after the signature is skipped.
The rest is read with the compatibility level that was in force before the header (set by `G_ReloadDefaults` from `dsda_CompatibilityLevel`: `-complevel` from the command line or the footer, else the default compatibility level setting; a `COMPLVL` lump is not used during playback, see [complvl.md](../wad/definitions/complvl.md)):

| Offset | Size | Meaning |
| --- | --- | --- |
| 0 | 1 | Version |
| 1 | 6 | Signature, skipped |
| 7 | 5 | Skill, episode, map, deathmatch, console player (no compatibility byte, as for LxDoom) |
| 12 | 64, or 21 + n | Options block, read by the level in force: the MBF21 block when it is 21 (`mbf21`), else the 64-byte block, of which bytes 14...58 are read only when the level is 11 or above (`mbf_features`) |
| 76 (64-byte block) | 4, or 32 | Players: 4 bytes when the level is below 7 (`demo_compatibility`), else 4 read and 28 skipped |

The commands are 4 bytes (no case turns on long tics).
The header is read twice, at start-up to find the end marker and again when playback starts, and the level in force may differ between the two.
This game never writes these versions; there is no such demo in the repository. Checked against the code only.

This game writes 201 and 202 (with flag 0), 203 (MBF signature) and 210...214 and 221.
Recording at complevel 21 always writes long tics; without `-longtics` it also turns on `shorttics`, which makes `G_BuildTiccmd` round each turn to a multiple of 256, as a short tic would; the demo still stores 2 bytes.

## Limits and validation

| Check | Result |
| --- | --- |
| Fewer bytes left than the compatibility byte, the 5 game bytes, the options block or 4 player bytes | During playback: fatal "wrong demo header" (`CheckForOverrun`) |
| MBF21 n above 25 | Fatal "Encountered unknown mbf21 compatibility options!" |

## Quirks

- The console player byte is not range-checked: `G_ReadDemoHeaderEx` stores it in `consoleplayer` (and `displayplayer`) whatever its value, and does not check that the player is in game. Only `-consoleplayer N` is checked.
- None of the signatures is checked. Only version 203 looks at byte 2, and only to choose between MBF and LxDoom.
- Versions 204...209, and 203 with neither `'M'` nor `'B'` at byte 2, pass the version check but no case sets the compatibility level; the header is then read with whatever level was set before.
- The overrun checks for the player block test 4 bytes, but the code moves on by 32. For version 200, they test 64 option bytes and then skip 192 more without a test. For MBF21 they test 46 option bytes even when n is smaller.
- `G_BeginRecording` has a case for complevel 7 that writes version 202 with flag 1, but it is unreachable: the Boom branch runs only for levels above 7. Complevel 7 gets a Doom 1.9 header (version 109) instead ([vanilla.md](vanilla.md)), and the footer does not add `-complevel` for it, so such a demo plays back as complevel 2, 3 or 4 unless `-complevel 7` is given.
- Complevels 10 (LxDoom) and 12 (PrBoom 2.03beta) cannot be recorded: `G_BeginRecording` stops with "compatibility level unrecognised".
- Unread MBF21 switches other than the last two keep the value they had before the demo was read; at level 21, `G_Compatibility` changes none of the 25 switches the block can store.

## Checked against real files

`spec/support/lmps` has 12 Boom demos, all version 202 with compatibility flag 0 (level 9), and one MBF demo (`vae1-513.lmp`, version 203, byte 2 `'M'`, compatibility byte 0).
All 13 have a 109-byte header, and their 4-byte commands end exactly on the end marker.
The random seeds read as 2011...2539 and `distfriend` as 128 when read big-endian.
In all 13, options bytes 4, 16, 17 and 58...63 and player bytes 5...32 are 0, as this game writes them; the Boom signature is `1d 'B' 'o' 'o' 'm' e6` and the MBF one `1d 'M' 'B' 'F' e6 00`.
In the Boom demos, bytes 14...57 of the options block hold MBF values (for example `monster_infighting` 1 and a filled compatibility vector) that a Boom level does not read.
There are no demos of versions 200, 201, 210...214 or 221, and no LxDoom demo; those layouts, the 256-byte block and the MBF21 block are checked against the code only.

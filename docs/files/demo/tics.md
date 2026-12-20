# Commands and the end marker

After the header, a demo holds one command for every player in game, for every game tic, in player order.
A command is the player's input for that tic: movement, turning, buttons, and in Heretic and Hexen looking, flying and artifacts.
Its size depends on the game and the header: 4 bytes for Doom, 5 with long tics, 2 more for Heretic and Hexen, and in DSDA demos an actions byte with up to 4 bytes of data.
The commands end with the byte `0x80`.

## Name and lookup

The commands are part of a demo file (`*.lmp`) or a demo lump (`DEMO1`...); it has no name of its own.
How the game finds the file or lump, and how it names the files it writes, is in [README.md](README.md#name-and-lookup).

## Read by / written by

| Direction | Function | File |
| --- | --- | --- |
| Read one command | `G_ReadOneTick`, `dsda_ReadExCmd` | `g_game.cpp`, `dsda/excmd.cpp` |
| Write one command | `G_WriteDemoTiccmd`, `dsda_WriteExCmd` | `g_game.cpp`, `dsda/excmd.cpp` |
| One command per player per tic | `G_Ticker` (the loop over `g_maxplayers`) | `g_game.cpp` |
| Command size | `dsda_EvaluateBytesPerTic`, `dsda_BytesPerTic` | `dsda/demo.cpp` |
| Stop at the end | `dsda_EndOfPlaybackStream`, `dsda_TryPlaybackOneTick` | `dsda/playback.cpp` |
| The marker | `DemoMarker` | `g_game.hpp` |
| In memory | `ticcmd_t`, `excmd_t`, `ExCmdAction` | `d_ticcmd.hpp` |

## Layout

### Doom, short tics (4 bytes)

| Offset | Size | Type | Meaning | `ticcmd_t` field |
| --- | --- | --- | --- | --- |
| 0 | 1 | int8 | Forward move; negative is backwards | `forwardmove` |
| 1 | 1 | int8 | Side move; negative is left | `sidemove` |
| 2 | 1 | uint8 | Turn, high byte only | `angleturn` = byte << 8 (as int16) |
| 3 | 1 | uint8 | Buttons, below | `buttons` |

The writer stores `(angleturn + 128) >> 8`, so the turn is rounded to the nearest multiple of 256.

### Doom, long tics (5 bytes)

| Offset | Size | Type | Meaning | `ticcmd_t` field |
| --- | --- | --- | --- | --- |
| 0 | 1 | int8 | Forward move | `forwardmove` |
| 1 | 1 | int8 | Side move | `sidemove` |
| 2 | 2 | int16 | Turn, low byte first | `angleturn` |
| 4 | 1 | uint8 | Buttons | `buttons` |

Long tics are on for headers 111, 214 and 221, and for Heretic and Hexen demos whose flag byte has bit 4 set (or with `-longtics`).

### TASDoom (complevel 6; 4 bytes)

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 1 | uint8 | Buttons |
| 1 | 1 | int8 | Forward move |
| 2 | 1 | int8 | Side move |
| 3 | 1 | uint8 | Turn, high byte only |

`G_ReadOneTick` reads the 4 bytes as a normal short command, then rotates the fields into place.
`G_WriteDemoTiccmd` writes this order directly, and never uses long tics here.

The compatibility level chooses this order, not the header version: both functions test `compatibility_level == CompLevel::Tasdoom`.
For a Doom 1.4 to 1.9 header (versions 104...111) the level is `-complevel` from the command line, else from the footer's `CMDLINE`, else 6 for version 110 only (`G_GetOriginalDoomCompatLevel`).
So a 109 or 111 header with `-complevel 6` in the footer is read in TASDoom order, and a 110 header with `-complevel 2` is read in the normal order.
The 7-byte header is always level 0, Boom and later headers set their level from the version, and Heretic and Hexen are always level 0, so none of these is read in TASDoom order.
The exception is versions 204...209 and 203 with neither `'M'` nor `'B'` at byte 2: they keep the level in force, so with `-complevel 6` their commands are in TASDoom order too ([boom-mbf.md](boom-mbf.md#versions-204209-and-203-with-another-byte-2)).

With long tics (a 111 header) at level 6, `G_ReadOneTick` reads 5 bytes and rotates them as if they were 4: buttons from byte 0, forward move from byte 1, turn from byte 4 (as the high byte), and a side move of 0; bytes 2 and 3 are ignored (see the quirks).

### What the fields do in play

`P_MovePlayer` (`p_user.cpp`; `Raven_P_MovePlayer` in Heretic and Hexen) applies the command to the player every tic.

| Field | Effect | Values from this game's own input (Doom) |
| --- | --- | --- |
| `forwardmove` | Thrust along the facing direction, proportional to the value; positive is forward. | ±25 walking, ±50 running: the player class's `forwardmove` (`PClass::Null` in `dsda/pclass.cpp`), copied by `G_SetSpeed`. `G_BuildTiccmd` clamps its own commands to the running value (`MaxPlayerMove`). |
| `sidemove` | Thrust at right angles to the facing direction (`angle - Angle90`); positive is right. | ±24 walking, ±40 running, or ±25 and ±50 with the Always SR50 setting (`G_SetSpeed`); clamped like `forwardmove`. A turbo setting (`dsda_TurboScale`) scales both tables, up to 127. |
| `angleturn` | Added to the facing angle as `angleturn << 16`: 65536 units are a full turn, so one short-tic step (256) is 1/256 of a turn. | Any value. |
| `buttons` | See [Buttons](#buttons). | |

Playback takes any value of each byte; the values above apply only to commands this game builds from input.
A forward or side move above the player class's `turbo_threshold` (50 for Doom's player, `PClass::Null` in `dsda/pclass.cpp`) is what `analysis.txt` reports as `turbo` ([../analysis.md](../analysis.md)).
The values for Heretic and Hexen were not checked.

### Heretic and Hexen (6 or 7 bytes)

The Doom command (short or long), followed by:

| Offset (short / long) | Size | Type | Meaning | `ticcmd_t` field |
| --- | --- | --- | --- | --- |
| 4 / 5 | 1 | uint8 | Look and fly: low 4 bits look, high 4 bits fly | `lookfly` |
| 5 / 6 | 1 | uint8 | Artifact to use | `arti` |

`Raven_P_MovePlayer` in `p_user.cpp` reads each half of `lookfly` as a signed 4-bit number (values above 7 lose 16).
Look: a non-zero value changes the view pitch (`lookdir`) by 5 × value; `ToCenter` (-8, stored as 8) centres the view.
Fly: with the Flight power, a non-zero value sets the flying height to 2 × value and `ToCenter` stops flying; without it, a positive value uses the flight artifact (`g_arti_fly`).

`arti` (see `ArtiCommandFlag` in `d_player.hpp`):

| Game | Meaning |
| --- | --- |
| Heretic | The whole byte is the artifact (`ArtiType`); `0xff` selects the next artifact (`ArtiCommandNextArtifact`) |
| Hexen | Bits 0...5 are the artifact; bit 6 is suicide, bit 7 is jump. The whole byte 33 (`ArtiType::HexenCount`) uses one of each artifact except the puzzle items (`ArtiCommandUseAll`). |

The artifact numbers (`ArtiType` in `d_player.hpp`); 0 means no artifact:

| Value | Heretic | Hexen |
| --- | --- | --- |
| 0 | `None` | `HexenNone` |
| 1 | `Invulnerability` | `HexenInvulnerability` |
| 2 | `Invisibility` | `HexenHealth` |
| 3 | `Health` | `HexenSuperhealth` |
| 4 | `SuperHealth` | `HexenHealingradius` |
| 5 | `TomeOfPower` | `HexenSummon` |
| 6 | `Torch` | `HexenTorch` |
| 7 | `Firebomb` | `HexenEgg` |
| 8 | `Egg` | `HexenFly` |
| 9 | `Fly` | `HexenBlastradius` |
| 10 | `Teleport` | `HexenPoisonbag` |
| 11 | (`Count`) | `HexenTeleportother` |
| 12 | | `HexenSpeed` |
| 13 | | `HexenBoostmana` |
| 14 | | `HexenBoostarmor` |
| 15 | | `HexenTeleport` |
| 16 | | `HexenPuzzskull` (`HexenFirstpuzzitem`) |
| 17 | | `HexenPuzzgembig` |
| 18 | | `HexenPuzzgemred` |
| 19 | | `HexenPuzzgemgreen1` |
| 20 | | `HexenPuzzgemgreen2` |
| 21 | | `HexenPuzzgemblue1` |
| 22 | | `HexenPuzzgemblue2` |
| 23 | | `HexenPuzzbook1` |
| 24 | | `HexenPuzzbook2` |
| 25 | | `HexenPuzzskull2` |
| 26 | | `HexenPuzzfweapon` |
| 27 | | `HexenPuzzcweapon` |
| 28 | | `HexenPuzzmweapon` |
| 29 | | `HexenPuzzgear1` |
| 30 | | `HexenPuzzgear2` |
| 31 | | `HexenPuzzgear3` |
| 32 | | `HexenPuzzgear4` |
| 33 | | (`HexenCount`): use all, above |

`Count` and `HexenCount` are the number of artifacts, not artifacts.

### The actions byte (DSDA demos)

When the extended commands are on, every command ends with these bytes, after the game's own ones:

| Order | Size | Type | Present when | Meaning | `excmd_t` field |
| --- | --- | --- | --- | --- | --- |
| 1 | 1 | uint8 | Always | Actions, below | `actions` |
| 2 | 1 | uint8 | `Save` set | Save slot | `save_slot` |
| 3 | 1 | uint8 | `Load` set | Load slot | `load_slot` |
| 4 | 2 | int16 | `Look` set | Change of view pitch, low byte first; -32768 (`k_ExCmdLookReset`) resets the view instead | `look` |

| Bit | Mask | `ExCmdAction` | Meaning |
| --- | --- | --- | --- |
| 0 | `0x01` | `Jump` | Jump |
| 1 | `0x02` | `Save` | Save the game to the slot that follows |
| 2 | `0x04` | `Load` | Load the game from the slot that follows |
| 3 | `0x08` | `God` | Toggle god mode |
| 4 | `0x10` | `NoClip` | Toggle no-clipping |
| 5 | `0x20` | `Look` | Change the view pitch by the two bytes that follow |
| 6 | `0x40` | `FreeLook` | The player has free look on. No data. Since v0.30.2. |
| 7 | `0x80` | (none) | Nothing. This game never sets it. When read it adds no bytes, is kept in `actions` (and written back the same way), and no code tests it. |

The look value is a change, not an absolute pitch: `P_HandleExCmdLook` (`p_user.cpp`) adds `look << 16` to the player's pitch (`mobj_t::pitch`, an `angle_t`), then `CheckPitch` limits it to just under a quarter turn up or down.
So one unit of `look` is 1/65536 of a full turn, the same unit as `angleturn`; a positive value looks down, a negative one up.
-32768 sets the pitch to 0 (straight ahead).
Every command also sets the free-look setting to its `FreeLook` bit, on or off (`G_Ticker`). Demos from before v0.30.2 do not have the bit, so free look counts as off in them: the pitch still changes, but shots no longer follow it, see [Compatibility.md](../../../Compatibility.md).
With free look on, this game records the mouse's vertical movement (`mlooky`) as `look`; outside OpenGL mode it first cuts the value so the pitch stays inside the narrower Heretic and Hexen limits (`raven_angle_up_limit`, `raven_angle_down_limit`; `G_BuildTiccmd`).

So a command in a DSDA demo is 1 to 5 bytes longer than the plain one.
The extended commands are on when a DSDA prefix was read or written (`dsda_EnableExCmd`).
Outside demos (`allow_incompatibility`) they are always on, but nothing is written then.

### Buttons

| Bits | Mask | `ButtonCode` | Meaning |
| --- | --- | --- | --- |
| 0 | `0x01` | `Attack` | Fire |
| 1 | `0x02` | `Use` | Use |
| 2 | `0x04` | `Change` | Change weapon to the number in bits 3...6 |
| 3...6 | `0x78` | `WeaponMask` (`WeaponMaskOld` is `0x38`, bits 3...5) | Weapon number (`ButtonWeapon`) |
| 6 | `0x40` | `Join` | Set by this game on the tic a player takes over a demo that was playing back (`dsda_JoinDemoCmd`), when the bit is free; otherwise it is set on a later tic |
| 7 | `0x80` | `Special` | Special event; then bits 0...1 hold the code (`ButtonSpecial`) and the other bits are not buttons |

Of the special codes, only `Pause` (1) does something (`G_Ticker`).
After a special event Doom clears the whole buttons byte; Heretic and Hexen keep it.

### Size of a command

`dsda_EvaluateBytesPerTic`: 4, or 5 with long tics; plus 2 in Heretic and Hexen; plus 1 when the extended commands are on.
For DSDA demos this is the shortest command; the save, load and look data make some longer.

| Game | Short tics | Long tics |
| --- | --- | --- |
| Doom | 4 | 5 |
| Heretic, Hexen | 6 | 7 |
| DSDA, add | 1...5 | 1...5 |

### Variants

The size table above is the list of variants: the game (Doom, or Heretic and Hexen), short or long tics, the TASDoom byte order (complevel 6, see [TASDoom](#tasdoom-complevel-6-4-bytes)), and whether the actions byte is there (DSDA prefix).

### Order of commands

`G_Ticker` reads (or writes) one command for each player whose `playeringame` is set, from player 1 up, then runs the tic.
A 2-player demo therefore alternates: player 1's command, player 2's command, player 1's command, and so on.

## The end marker

The commands end with one byte, `0x80` (`DemoMarker`).
The readers look for it only where a command would start:

- During playback, `dsda_EndOfPlaybackStream` stops when the next byte is `0x80`, or when fewer bytes than one command are left.
- `dsda_DemoMarkerPosition` steps through the commands by the command size until it meets `0x80`, or uses the offset stored in a DSDA prefix.
- `dsda_DemoTicsCount` counts commands the same way, for the length shown on the HUD.

A demo without a marker still plays; it ends when the data runs out.
After the marker the file may go on with a footer ([footer.md](footer.md)).

## Limits and validation

There is no check on the values in a command.
A command whose first byte is `0x80` would end the demo; the code does not guard against it.
In TASDoom order, that first byte is the buttons, where `0x80` is the special bit.

## Quirks

- With `-longtics`, a complevel 6 (TASDoom) recording gets header 111, which announces 5-byte commands, but the TASDoom writer writes 4. Playing it back with complevel 6 reads 5 bytes per command, and the TASDoom rotation in `G_ReadOneTick` then always gives a side move of 0 (it takes the side move from `at`, which only the short-tic branch sets) and ignores bytes 2 and 3. Checked against the code only.
- `dsda_DemoTicsCount` counts the first command without checking whether it is the marker, so a demo with no commands counts as one.
- `G_StartDemoPlayback` passes the position after the header together with the length of the whole demo to `dsda_AttachPlaybackStream`. The end test in `dsda_EndOfPlaybackStream` therefore allows reading up to a header's length past the end of a demo that has no marker. `dsda_JoinDemo` copies the remaining commands with the same length.
- `G_WriteDemoTiccmd` builds the command in `char buf[10]`. A Heretic or Hexen command (6 bytes) with an actions byte that has `Save`, `Load` and `Look` all set (5 bytes) needs 11, so it would write past the buffer. Whether a recording can produce that combination was not checked.
- In the TASDoom-with-`-longtics` case above, the read-back right after writing (`G_ReadOneTick` on `buf`) takes a fifth byte that was never written.
- `G_WriteDemoTiccmd` reads each command back with `G_ReadOneTick` after writing it, so the game plays the rounded value (for example the short-tic turn), the same as a playback would.

## Checked against real files

All 1101 demos in `spec/support/lmps` were walked one command at a time with the sizes on this page: 4 bytes (30 Doom demos), 6 bytes (1067 Heretic and Hexen demos) and 7 bytes (4 Heretic demos with long tics).
Every one ends exactly on an end marker, and the number of commands is a multiple of the number of players in all of them (32 have two players, one has three, one has four).
There are no demos with long-tic Doom commands, TASDoom commands or actions bytes in the repository; those layouts are checked against the code only.

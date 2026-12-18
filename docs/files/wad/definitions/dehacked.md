# DEHACKED lumps and `.deh` / `.bex` files

A DeHackEd patch changes the game's tables: things, frames (states), code pointers, sounds, ammo, weapons, cheats, a few global numbers, texts, par times and sprite, sound and music names.
The same text format comes from a `DEHACKED` lump in a WAD or from a `.deh` or `.bex` file; BEX (Boom extensions) adds the blocks in square brackets.
The parser is the one in `d_deh.cpp`, descended from Boom's; this page describes what it does, including where that differs from the format's usual description.
The DSDHacked extensions (block numbers past the original tables, numeric keys in `[SPRITES]` and `[SOUNDS]`) are described in [dsdhacked.md](../../../dsdhacked.md) and are not repeated here.

## Read by

| Function | File | What it does |
| --- | --- | --- |
| `D_DoomMainSetup` | `d_main.cpp` | Decides which lumps and files are read, and in which order (below). |
| `ProcessDehFile` | `d_deh.cpp` | Reads one lump or file: finds the block headers and calls a `deh_proc*` handler for each block. Calls `deh_applyCompatibility` at the end. |
| `deh_procThing`, `deh_procFrame`, ... | `d_deh.cpp` | One handler per block type (table below). |
| `deh_GetData` | `d_deh.cpp` | Splits a `key = value` line. |
| `PostProcessDeh` | `d_deh.cpp` | Runs once after all patches: checks and completes the code pointer arguments. |
| `dsda_GetDehState`, `dsda_GetDehMobjInfo`, `dsda_GetDehSFX`, `dsda_GetOriginalSpriteIndex`, ... | `dsda/state.cpp`, `dsda/mobjinfo.cpp`, `dsda/sfx.cpp`, `dsda/sprite.cpp`, `dsda/music.cpp` | Turn block numbers and names into table entries, growing the tables for DSDHacked. |

## Sources and order

Every patch is applied on top of the ones before it, so a later patch wins.
`D_DoomMainSetup` reads them in this order:

| # | Source | Skipped by |
| --- | --- | --- |
| 1 | `DEHACKED` lumps of the IWAD, the engine WAD (`dsda-doom.wad`), autoloaded WADs and WADs autoloaded for a PWAD, in WAD load order. | `-nodeh` |
| 2 | The engine's built-in patches (below): `BFGBEX` for the BFG Edition, `NERVEBEX` for No Rest for the Living, `CHEXDEH` for Chex Quest. | `-nodeh` |
| 3 | `.deh` and `.bex` files in the autoload folders `all-all`, then the game's folder (`doom-all`, `heretic-all`, `hexen-all`, `chex-all` or `freedoom-all`), then the IWAD's folder. In each folder, loose files first (sorted, `D_AutoloadDehIWadDir`), then those found in the folder's `.zip` files. | `-noautoload` |
| 4 | `DEHACKED` lumps of all other WADs (the `-file` PWADs), in load order. | `-nodeh` |
| 5 | `.deh` and `.bex` files in each PWAD's autoload folder, then those in that folder's `.zip` files (`D_AutoloadDehPWadDir`). | `-noautoload` |
| 6 | The `-deh` list, in order: files given with `-deh` or as loose command line arguments (`DoLooseFiles`), then `.deh`/`.bex` files given with `-file` and those found in `-file` ZIPs, which `dsda_Loadfiles` appends to the list. | |

`-nodeh` stops only the lumps (rows 1, 2 and 4), not files.
An empty lump is skipped with a warning; a file that cannot be opened is skipped with the warning `-deh file ... not found`.

## Name and lookup

| Source | Name | How it is found |
| --- | --- | --- |
| Lump | `DEHACKED` | `W_ListNumFromName` in the global namespace: case ignored, at most 8 characters compared. Every lump of that name is read, oldest first, not only the last one. A `DEHACKED` lump between markers (in another namespace) is not found. |
| Built-in lump | `BFGBEX`, `NERVEBEX`, `CHEXDEH` | `W_CheckNumForName2` in the `B_START`...`B_END` namespace of the engine WAD; case ignored. |
| `-deh` file | any | `I_RequireDeh`: first `I_FindFile(name, ".bex")`, which tries each search directory with the name as given, then with `.bex` appended; if that finds nothing, the same with `.deh`. The directories are those of the [WAD page](../README.md#the-iwad). The game stops if nothing is found. |
| Loose argument, `-file` | `*.deh`, `*.bex` | The extension is tested ignoring case (`DoLooseFiles`, `dsda_HasFileExt`); the file then joins the `-deh` list. |
| Autoload directory | `*.deh`, `*.bex` | Globbed ignoring case and sorted by name ignoring case (`LoadDehackedFilesAtPath`). |
| Zip file | `*.deh`, `*.bex` | Members of a `-file` or autoload zip, as for the autoload directories. |
| `INCLUDE` file | the rest of the line | Opened as written (`M_OpenFile`), relative to the current working directory, not to the including file; no search, no default extension. Trailing blanks become part of the name. |

Patch files are opened in text mode (`"rt"`), so on Windows a CR LF line end is read as LF.

## Line syntax

`ProcessDehFile` reads the patch line by line (`dehfgets`: at most 1023 characters, so a longer line is read as several lines) and strips the trailing CR and LF (`lfstrip`).
Every block handler strips its lines the same way, so a CR LF line end never reaches a key or a value; a CR in the middle of a line is kept.
In a lump, a NUL byte ends the input.
"Logged" on this page means written to the [`-dehout` log](#the--dehout-log); without `-dehout` the parser shows nothing for these cases.
Outside a block:

| Line | Meaning |
| --- | --- |
| empty, or starting with `#` or a space | Ignored. |
| `INCLUDE file`, `INCLUDE NOTEXT file` | Reads another patch file at this point (nesting is allowed). `NOTEXT` skips its `Text` blocks. Refused (logged) inside a lump. The keyword is matched case-insensitively. |
| a block header | Starts a block (table below). |
| anything else | After a BEX block (the bracketed ones), the line is handed back to that block's handler, so a BEX block goes on until the next header even across blank lines. Otherwise the line is logged as `Unmatched Block` and ignored. |

A header is recognised when the line **starts with** the block's name, compared case-insensitively over the name's length only (`strncasecmp`): `Thingamajig 3` is a `Thing` header.
The header lines of the DeHackEd format, `Patch File for DeHackEd v3.0`, `Doom version = ...` and `Patch format = ...`, are not read: they fall into the last row and are only logged.
[dsdhacked.md](../../../dsdhacked.md) asks patches to set `Doom version = 2021`; this parser ignores the value.

| Header | Handler | Kind |
| --- | --- | --- |
| `Thing N` | `deh_procThing` | DEH |
| `Frame N` | `deh_procFrame` | DEH |
| `Pointer N (Frame M)` | `deh_procPointer` | DEH |
| `Sound N` | `deh_procSounds` | DEH |
| `Ammo N` | `deh_procAmmo` | DEH |
| `Weapon N` | `deh_procWeapon` | DEH |
| `Sprite N` | `deh_procSprite` | DEH (ignored) |
| `Cheat 0` | `deh_procCheat` | DEH |
| `Misc 0` | `deh_procMisc` | DEH |
| `Text FROM TO` | `deh_procText` | DEH |
| `[STRINGS]` | `deh_procStrings` | BEX |
| `[PARS]` | `deh_procPars` | BEX |
| `[CODEPTR]` | `deh_procBexCodePointers` | BEX |
| `[HELPER]` | `deh_procHelperThing` | BEX |
| `[SPRITES]` | `deh_procBexSprites` | BEX |
| `[SOUNDS]` | `deh_procBexSounds` | BEX |
| `[MUSIC]` | `deh_procBexMusic` | BEX |

The table is `deh_blocks`; the headers are tried in this order.
The number after a DEH header is read with `%i`, so it may be decimal, `0x` hex or `0` octal; text after it, such as `Thing 1 (Zombieman)`, is ignored.

### Block body and `key = value` lines

A block's lines follow its header.
A DEH block ends at the first empty line (or the end of the input).
Its lines are `key = value`, split by `deh_GetData`:

- The key is the text before the first `=` (at most 31 characters are kept).
  The **last character before the `=` is dropped**, because the code expects one space there, and leading blanks are removed; trailing blanks are not.
  So `Hit points = 50` gives the key `Hit points`, but `Hit points=50` gives `Hit point` and `Hit points  = 50` gives `Hit points ` (with a space); neither matches.
- The value is read by `M_StrToInt`: optional blanks, then `0x`/`0X` hex, a leading `0` for octal, or a decimal number with sign; anything after the number is ignored.
  It is a 32-bit signed number; hex and octal are read as unsigned 32 bits, so `0xFFFFFFFF` is -1.
  If the value is not a number it counts as 0 and the text is kept, for the keys that take names (`Bits`, `MBF21 Bits`, texts, names).
- A line without `=` is logged as `Bad data pair` and skipped.
- Keys are compared case-insensitively.
  With the Boom DEH parser mode (`-boom_deh_parser` while playing back a demo at complevels 7 to 9), the comparisons made with `deh_strcasecmp` (the keys of `Thing`, `Frame`, `Pointer`, `Sound`, `Ammo`, `Weapon` and `Misc`, and flag names) are case-sensitive, and flag names may only be separated by `+`.

A key line that starts with a space is still processed, but it ends the block.

**Blocks must be separated by an empty line.**
Inside a block the handler reads the lines itself until an empty line; it does not look for headers.
A header written directly after a block's last line is taken as one of that block's lines (logged as a bad line), and the lines after it are read as part of the earlier block.
A `Text` block is the exception: it ends after its character count.

### Comment lines

A line starting with `#` is a comment only where the code tests for it: outside a block, and inside `[STRINGS]`, `[SPRITES]`, `[SOUNDS]` and `[MUSIC]`, where it is skipped (in `[STRINGS]` also between the lines of a value continued with `\`).
Elsewhere it is an ordinary line:

| Block | A `#` line |
| --- | --- |
| `Thing`, `Frame`, `Pointer`, `Sound`, `Ammo`, `Weapon`, `Cheat`, `Misc`, `[HELPER]` | Read as a `key = value` line: without `=` it is logged as `Bad data pair`; with `=` its key starts with `#` and matches nothing (logged or silently ignored, as for any unknown key). Either way no field is set and the block goes on. In a `Pointer` block the number after `=` still grows the state table to that size (`dsda_GetDehState` runs before the key is tested). |
| `Sprite` | Logged and ignored, like every line of that block. |
| `[PARS]` | Logged as an invalid par line and ignored. |
| `[CODEPTR]` | Not a `FRAME` line: the handler returns and the line is lost (see [`[CODEPTR]`](#codeptr)). |
| `Text` | Part of the old or new text: the characters are counted like any others. |

## DEH blocks

### `Thing N`

`N` is the thing number counted from 1 (the `mobjinfo` index plus one).
Keys, in the order of `deh_mobjinfo_fields`; each sets the field as given, without scaling:

| # | Key | `mobjinfo_t` field | Meaning |
| --- | --- | --- | --- |
| 0 | `ID #` | `doomednum` | Editor number: the map thing type that spawns this thing (`P_SpawnMapThing`); -1 for none. |
| 1 | `Initial frame` | `spawnstate` | State number the thing starts in. |
| 2 | `Hit points` | `spawnhealth` | Health at spawn (scaled by the skill's health factor, if any). |
| 3 | `First moving frame` | `seestate` | State number entered when the monster sees a target. |
| 4 | `Alert sound` | `seesound` | Sound number played when it sees a target. |
| 5 | `Reaction time` | `reactiontime` | Tics it waits after waking before it may attack. |
| 6 | `Attack sound` | `attacksound` | Sound number of its attack. |
| 7 | `Injury frame` | `painstate` | State number entered when it flinches from pain. |
| 8 | `Pain chance` | `painchance` | Chance out of 256 to enter the pain state when hurt (`P_Random() < painchance`, `P_DamageMobj`). |
| 9 | `Pain sound` | `painsound` | Sound number played when hurt. |
| 10 | `Close attack frame` | `meleestate` | State number of its melee attack; 0 for none. |
| 11 | `Far attack frame` | `missilestate` | State number of its ranged attack; 0 for none. |
| 12 | `Death frame` | `deathstate` | State number entered at death. |
| 13 | `Exploding frame` | `xdeathstate` | State number entered at a gibbing death; 0 for none. |
| 14 | `Death sound` | `deathsound` | Sound number played at death. |
| 15 | `Speed` | `speed` | Monsters: map units per step (`P_Move` multiplies it by a 16.16 direction vector). Missiles: 16.16 fixed point units per tic (`P_SpawnMissile`, `FixedMul`). |
| 16 | `Width` | `radius` | Radius, 16.16 fixed point (65536 = 1 map unit). |
| 17 | `Height` | `height` | Height, 16.16 fixed point. |
| 18 | `Mass` | `mass` | How far damage pushes it (thrust = damage × `FRACUNIT/8` × factor / mass, `P_DamageMobj`). |
| 19 | `Missile damage` | `damage` | Damage of a missile or charging thing: 1 to 8 times this value (`(P_Random() % 8 + 1) * damage`, `p_map.cpp`). |
| 20 | `Action sound` | `activesound` | Sound number played now and then while it chases (chance 3 in 256 on each call of `A_Chase`). |
| 21 | `Bits` | `flags` | Flags (below). |
| 22 | `Bits2` | none (see below) | Ignored (below). |
| 23 | `Respawn frame` | `raisestate` | State number entered when an arch-vile raises it; 0 (null state) means it cannot be raised. |
| 24 | `Dropped item` | `droppeditem` | Thing number (from 1) dropped at death. |
| 25 | `Infighting group` | `infighting_group` | A thing hurt by a thing of the same group does not turn on it (`P_InfightingImmune`, `P_DamageMobj`). |
| 26 | `Projectile group` | `projectile_group` | Things of the same group are immune to each other's missiles (`P_ProjectileImmune`); unset, a thing is immune to missiles of its own type; negative, it is immune to none. |
| 27 | `Splash group` | `splash_group` | Things of the same group are immune to each other's splash damage (`P_SplashImmune`). |
| 28 | `MBF21 Bits` | `flags2` | MBF21 flags (below). |
| 29 | `Rip sound` | `ripsound` | Sound number played when a ripper missile passes through things. |
| 30 | `Fast speed` | `altspeed` | Speed used instead of `Speed` with fast monsters (`-fast`, nightmare); -1 for none (`G_RefreshFastMonsters`). |
| 31 | `Melee range` | `meleerange` | Melee reach, 16.16 fixed point (default 64 units, `MeleeRange`). |
| 32 | `Blood color` | `bloodcolor` | Blood colour, 1 to 8 a colour range, other values the default (`V_BloodColor`). |

- `Bits` replaces the whole `flags` field and marks the thing as edited, so the complevel-dependent defaults for translucency and the Lost Soul's `COUNTKILL` (`deh_applyCompatibility`) leave it alone.
  A number sets the flags bit by bit through the DeHackEd bit table in `getConvertedDEHBits`: 0 `SPECIAL`, 1 `SOLID`, 2 `SHOOTABLE`, 3 `NOSECTOR`, 4 `NOBLOCKMAP`, 5 `AMBUSH`, 6 `JUSTHIT`, 7 `JUSTATTACKED`, 8 `SPAWNCEILING`, 9 `NOGRAVITY`, 10 `DROPOFF`, 11 `PICKUP`, 12 `NOCLIP`, 13 `SLIDE`, 14 `FLOAT`, 15 `TELEPORT`, 16 `MISSILE`, 17 `DROPPED`, 18 `SHADOW`, 19 `NOBLOOD`, 20 `CORPSE`, 21 `INFLOAT`, 22 `COUNTKILL`, 23 `COUNTITEM`, 24 `SKULLFLY`, 25 `NOTDMATCH`, 26 `TRANSLATION1`, 27 `TRANSLATION2`, 28 `TOUCHY`, 29 `BOUNCES`, 30 `FRIEND`, 31 `TRANSLUCENT`.
  Text is a list of names separated by any of `,+| ` and tab, form feed or CR (`deh_getBitsDelims`), looked up in `deh_mobjflags`: `SPECIAL`, `SOLID`, `SHOOTABLE`, `NOSECTOR`, `NOBLOCKMAP`, `AMBUSH`, `JUSTHIT`, `JUSTATTACKED`, `SPAWNCEILING`, `NOGRAVITY`, `DROPOFF`, `PICKUP`, `NOCLIP`, `SLIDE`, `FLOAT`, `TELEPORT`, `MISSILE`, `DROPPED`, `SHADOW`, `NOBLOOD`, `CORPSE`, `INFLOAT`, `COUNTKILL`, `COUNTITEM`, `SKULLFLY`, `NOTDMATCH`, `TRANSLATION`, `TRANSLATION1`, `TRANSLATION2`, `UNUSED1`, `UNUSED2`, `UNUSED3`, `UNUSED4`, `TRANSLUCENT`, `TOUCHY`, `BOUNCES`, `FRIEND`.
  `TRANSLATION` is `TRANSLATION1`, `UNUSED1` is `TRANSLATION2` and `UNUSED4` is `TRANSLUCENT`, for Boom compatibility.
  An unknown name is logged and ignored.
  A value that starts with a digit is read as a number (see `deh_GetData` above), so `4+8` sets bit 2 only.
- `MBF21 Bits` replaces `flags2`. A number sets bit *i* to the *i*-th name, text is a list of names: 0 `LOGRAV`, 1 `SHORTMRANGE`, 2 `DMGIGNORED`, 3 `NORADIUSDMG`, 4 `FORCERADIUSDMG`, 5 `HIGHERMPROB`, 6 `RANGEHALF`, 7 `NOTHRESHOLD`, 8 `LONGMELEE`, 9 `BOSS`, 10 `MAP07BOSS1`, 11 `MAP07BOSS2`, 12 `E1M8BOSS`, 13 `E2M8BOSS`, 14 `E3M8BOSS`, 15 `E4M6BOSS`, 16 `E4M8BOSS`, 17 `RIP`, 18 `FULLVOLSOUNDS`.
- `Bits2` (key 22) is ignored. With `-force_incorrect_processing_of_respawn_frame_entry` during demo playback (also implied by `-emulate` with a PrBoom version before 2.4.8.3), `Bits2` sets `raisestate` and `Respawn frame` is ignored instead (`setMobjInfoValue`).
- `Dropped item` is a thing number counted from 1.
- `Infighting group` and `Splash group` must not be negative (the game stops); a negative `Projectile group` means no group. The groups are numbered after the built-in ones.
- `Blood color` goes through `V_BloodColor`.
- An unknown key is ignored without a log line.

### `Frame N`

`N` is the state number, from 0. A negative number is logged and the block is not read; its lines are then handled as lines outside a block.

| Key | `state_t` field | Meaning |
| --- | --- | --- |
| `Sprite number` | `sprite` | Sprite index (the order of the sprite names, `sprnames`). |
| `Sprite subnumber` | `frame` | Frame letter, 0 = `A`; add 32768 (`FrameFullBright`, 0x8000) for full brightness. |
| `Duration` | `tics` | Tics the state lasts; -1 means it never advances. |
| `Next frame` | `nextstate` | State number entered after the duration. |
| `Codep Frame` | none (see below) | Not used here (below). |
| `Unknown 1` | `misc1` | Extra value read by some code pointers (for example the thing number of `Spawn`). |
| `Unknown 2` | `misc2` | Second extra value read by some code pointers. |
| `Args1` | `args[0]` | Argument 1 of the MBF21 code pointer (see `[CODEPTR]`). |
| `Args2` | `args[1]` | Argument 2 of the MBF21 code pointer (see `[CODEPTR]`). |
| `Args3` | `args[2]` | Argument 3 of the MBF21 code pointer (see `[CODEPTR]`). |
| `Args4` | `args[3]` | Argument 4 of the MBF21 code pointer (see `[CODEPTR]`). |
| `Args5` | `args[4]` | Argument 5 of the MBF21 code pointer (see `[CODEPTR]`). |
| `Args6` | `args[5]` | Argument 6 of the MBF21 code pointer (see `[CODEPTR]`). |
| `Args7` | `args[6]` | Argument 7 of the MBF21 code pointer (see `[CODEPTR]`). |
| `Args8` | `args[7]` | Argument 8 of the MBF21 code pointer (see `[CODEPTR]`). |
| `MBF21 Bits` | `flags` | State flags (below). |

- `Codep Frame` is only logged here; it belongs in `Pointer` blocks.
- Setting an `ArgsN` key marks that argument as set, so `PostProcessDeh` does not replace it with the code pointer's default.
- `MBF21 Bits`: 0 `SKILL5FAST`: with fast monsters the state's duration is halved, except a duration of 1 (`G_RefreshFastMonsters`).
- An unknown key is logged.

### `Pointer N (Frame M)`

The header must have the form `Pointer N (Frame M)` (`%*s %*i (%s %i)`); `M` is the state to change, `N` is not used.
The only key is `Codep Frame = K`: state `M` gets the code pointer that state `K` had before any patch (`deh_codeptr`).
The log shows the matching `[CODEPTR]` line.
BEX `[CODEPTR]` is the other way to set code pointers.

### `Sound N`

| Key | Effect |
| --- | --- |
| `Value` | Sets the sound's `priority`. |
| `Zero 2` | Sets the sound's `pitch`. |
| `Offset`, `Zero/One`, `Zero 1`, `Zero 3`, `Zero 4`, `Neg. One 1`, `Neg. One 2` | Ignored. |

Any other key is logged. A negative `N` is logged but the block is still read.

### `Ammo N`

`N` is the ammo type, from 0.

| Key | Sets | Meaning |
| --- | --- | --- |
| `Max ammo` | `maxammo[]` | Most the player can carry without a backpack; a backpack doubles it (`P_TouchSpecialThing`). |
| `Per ammo` | `clipammo[]` | Ammo given per clip by a pickup: `P_GiveAmmo` multiplies the item's number of clips by it; a clip item dropped by a monster gives half (`P_TouchSpecialThing` passes 0 clips for it). |

Ammo numbers in Doom: 0 bullets, 1 shells, 2 cells, 3 rockets (`AmmoType`, `doomdef.hpp`); in Heretic 0 to 5 are the six ammo types. Other numbers are only logged, see [Quirks](#quirks).

### `Weapon N`

`N` is the weapon, from 0.

| Key | `weaponinfo_t` field |
| --- | --- |
| `Ammo type` | `ammo` |
| `Deselect frame` | `upstate` |
| `Select frame` | `downstate` |
| `Bobbing frame` | `readystate` |
| `Shooting frame` | `atkstate` |
| `Firing frame` | `flashstate` |
| `Ammo per shot` | `ammopershot` |
| `MBF21 Bits` | `flags` |

- Weapon numbers in Doom: 0 fist, 1 pistol, 2 shotgun, 3 chaingun, 4 rocket launcher, 5 plasma rifle, 6 BFG, 7 chainsaw, 8 super shotgun (`WeaponType`, `doomdef.hpp`). Other numbers are only logged, see [Quirks](#quirks).
- The frame keys are state numbers. `Deselect frame` sets `upstate`, the state used to raise the weapon (`P_BringUpWeapon`); `Select frame` sets `downstate`, used to lower it. `Bobbing frame` is the ready state, `Shooting frame` the attack and `Firing frame` the muzzle flash.
- `Ammo type = 5` means no ammo in Doom (`AmmoType::NoAmmo`); in Heretic and Hexen the number is used as it is.
- `Ammo per shot` also turns on the per-shot ammo for the weapon (`WeaponIntFlag::EnableAps`).
- `MBF21 Bits`: 0 `NOTHRUST`, 1 `SILENT`, 2 `NOAUTOFIRE`, 3 `FLEEMELEE`, 4 `AUTOSWITCHFROM`, 5 `NOAUTOSWITCHTO`.
- In Heretic the patched `Ammo per shot` is only partly used; see [Compatibility.md](../../../../Compatibility.md#heretic-ignores-a-patched-ammo-per-shot-when-firing).

### `Sprite N`

Not supported: the lines are logged and ignored. Use `[SPRITES]` or a `Text 4 4` block.

### `Cheat 0`

The key is the cheat's DeHackEd name (`deh_cheat` in the cheat table of `m_cheat.cpp`), compared case-insensitively; the value is the new key sequence.
Byte `0xFF` in the value ends it (DeHackEd pads cheats with it) and leading spaces are skipped.
The change is applied only when the setting `deh_apply_cheats` is on and `-nocheats` is not given.

| Key | Cheat |
| --- | --- |
| `Change music` | `idmus` |
| `Chainsaw` | `idchoppers` |
| `God mode` | `iddqd` |
| `Ammo & Keys` | `idkfa` |
| `Ammo` | `idfa` |
| `No Clipping 1` | `idspispopd` |
| `No Clipping 2` | `idclip` |
| `Invincibility` | `idbeholdh`, `idbeholdm`, `idbeholdv` |
| `Berserk` | `idbeholds` |
| `Invisibility` | `idbeholdi` |
| `Radiation Suit` | `idbeholdr` |
| `Auto-map` | `idbeholda` |
| `Lite-Amp Goggles` | `idbeholdl` |
| `BEHOLD menu` | `idbehold` |
| `Level Warp` | `idclev` |
| `Frame rate` | `idrate` |
| `Map cheat` | `iddt` |

A name shared by several cheats changes all of them: `Invincibility` sets the same sequence for `idbeholdh`, `idbeholdm` and `idbeholdv`.
An unknown key is ignored (for example `Player Position` in `CHEXDEH`: `idmypos` has no DeHackEd name).

### `Misc 0`

| Key | Sets | Meaning |
| --- | --- | --- |
| `Initial Health` | `initial_health` | Player health at the start and after death (`G_SetInitialHealth`). |
| `Initial Bullets` | `initial_bullets` | Bullets at the start and after death. |
| `Max Health` | `deh_maxhealth` | Limit of health bonuses (below). |
| `Max Armor` | `max_armor` | Limit of armour bonuses. |
| `Green Armor Class` | `green_armor_class` | Armour class of the green armour: it gives class × 100 points (`P_GiveArmor`). In Doom class 1 absorbs 1/3 of the damage and any other class 1/2; in Heretic 1/2 and 3/4 (`P_DamageMobj`). |
| `Blue Armor Class` | `blue_armor_class` | Armour class of the blue armour, as above; also used by the megasphere. |
| `Max Soulsphere` | `deh_max_soul` | Limit of health with the soulsphere. |
| `Soulsphere Health` | `soul_health` | Health the soulsphere adds. |
| `Megasphere Health` | `deh_mega_health` | Health the megasphere sets; also set by the `idbeholdh` cheat (`cheat_health`). |
| `God Mode Health` | `god_health` | Health set by `iddqd` (`M_CheatGod`). |
| `IDFA Armor` | `idfa_armor` | Armour points set by `idfa` and `idkfa` (`cheat_fa`, called by `cheat_kfa`) and by `idbeholdm` (`cheat_megaarmour`). |
| `IDFA Armor Class` | `idfa_armor_class` | Armour class set by the same cheats. |
| `IDKFA Armor` | `idkfa_armor` | Stored but never read: `idkfa` uses the `IDFA` values. |
| `IDKFA Armor Class` | `idkfa_armor_class` | Stored but never read, as above. |
| `BFG Cells/Shot` | `bfgcells`, `weaponinfo[Bfg].ammopershot` | Cells the BFG uses per shot. |
| `Monsters Infight` | `monsters_infight` | Whether monsters' missiles hurt monsters of their own type (below). |

- `Max Health`, `Max Soulsphere` and `Megasphere Health` are kept aside and applied by `deh_applyCompatibility`, after each patch and again whenever `G_Compatibility` runs (through `e6y_G_Compatibility`).
  With `comp_maxhealth` on, `Max Health` sets only the limit of health bonuses and `maxhealth` stays 100; otherwise it sets `maxhealth` and the bonus limit is twice that.
  An unpatched `Max Soulsphere` or `Megasphere Health` is 200, or 199 at complevel 0.
- `Monsters Infight` accepts only 202 (off) and 221 (on); other values are logged. With 221 a monster's missile hurts a monster of its own type instead of exploding harmlessly (`PIT_CheckThing`, `monsters_infight`).
- `BFG Cells/Shot` also sets the BFG's `Ammo per shot`; if a `Weapon` block sets a different `Ammo per shot` for the BFG, `PostProcessDeh` stops the game.

### `Text FROM TO`

After the header line come exactly `FROM + TO` characters (CR characters are not counted, line feeds are): the old text, then the new text, with no separator.
The CR characters are dropped wherever they are (`deh_procText`), so neither text ever contains one; a line break in either text is a single LF.
Reading goes on right after them, so the rest of that line is read as the next line.
The old text decides what is replaced, tried in this order:

1. `FROM` and `TO` are both 4: a sprite name not renamed yet (`dsda_GetDehSpriteIndex`); the new text is the new name.
2. Both are below 7: a sound name without its `ds` prefix, of length `FROM` and not renamed yet (the new name gets `ds` again), else a music name the same way.
3. Otherwise a text whose original English value equals the old text, ignoring case, among the [STRINGS] keys below (`deh_procStringSub`). The original values are listed in [dehacked-strings.md](dehacked-strings.md#texts).

"Not renamed yet" means by an earlier `Text` block in any patch of this start-up: the marks are kept until `PostProcessDeh`.
In the new text, `\n` becomes a line break.
The log shows the BEX line that does the same.
An `INCLUDE NOTEXT` file skips its `Text` blocks.

## BEX blocks

`[STRINGS]`, `[HELPER]`, `[SPRITES]`, `[SOUNDS]` and `[MUSIC]` split their lines with `deh_GetData` too, so the same spacing rule holds: write `KEY = value`, with one blank before the `=`.
`[CODEPTR]` and `[PARS]` read their lines with `sscanf` instead.

### `[STRINGS]`

```
[STRINGS]
KEY = text
LONGKEY = first part \
          second part\nnext line
```

- The key is matched case-insensitively against the 285 names of `DehNames` (the game's texts: messages, level names, intermission texts, ...; all listed in [dehacked-strings.md](dehacked-strings.md#texts)) and the rows of `deh_strlookup`:

| Key | Default |
| --- | --- |
| `BGFLATE1` | `FLOOR4_8` |
| `BGFLATE2` | `SFLR6_1` |
| `BGFLATE3` | `MFLR8_4` |
| `BGFLATE4` | `MFLR8_3` |
| `BGFLAT06` | `SLIME16` |
| `BGFLAT11` | `RROCK14` |
| `BGFLAT20` | `RROCK07` |
| `BGFLAT30` | `RROCK17` |
| `BGFLAT15` | `RROCK13` |
| `BGFLAT31` | `RROCK19` |
| `BGCASTCALL` | `BOSSBACK` |
| `SAVEGAMENAME` | `<project>-savegame` |

- A value ending in `\` goes on on the next line; that line's leading blanks are dropped, blanks before the `\` are kept.
- `\n` (or `\N`) in the value becomes a line break.
- Lines starting with `#` are skipped, also between the lines of a continued value.
- The trailing CR and LF of each line and the blanks at the end of the value are removed (`lfstrip`, `rstrip`), so no CR from a CR LF line end gets into the text.
- An unknown key is logged and skipped.
- The texts `DehNames` has no name for cannot be replaced: `LoadNetgame`, `QuickLoadNetgame`, `QuickSavePrompt`, `QuickLoadPrompt`, `AutomapStringRotateOn`, `AutomapStringRotateOff`, `AutomapStringOverlayOn`, `AutomapStringOverlayOff`, `AutomapStringTexturedOn`, `AutomapStringTexturedOff`.
  The last six are automap messages; see [Compatibility.md](../../../../Compatibility.md#deh-cannot-replace-six-automap-messages).

### `[PARS]`

Each line is lowercased, then read as `par E M SECONDS` (episode 1 to 3, map 1 to 9) or `par M SECONDS` (Doom II map 1 to 32).
Out-of-range numbers and other lines are logged and ignored.
Any accepted line marks the par times as changed (`deh_pars`).

### `[CODEPTR]`

```
[CODEPTR]
FRAME 123 = Chase
```

- Each line is `FRAME n = mnemonic` (`%s %i = %s`, the word `FRAME` in any case).
- The mnemonic is written **without** the `A_` prefix; the code adds `A_` and compares case-insensitively. `NULL` removes the action.
- A line not of this form, or a negative frame number, makes the handler return; that line is lost (logged). The next lines go back to `[CODEPTR]` as for any BEX block, so they are lost too until an empty line.
- An unknown mnemonic is logged.

The 115 mnemonics are in `deh_bexptrs`. Those without MBF21 arguments: `Light0`, `WeaponReady`, `Lower`, `Raise`, `Punch`, `ReFire`, `FirePistol`, `Light1`, `FireShotgun`, `Light2`, `FireShotgun2`, `CheckReload`, `OpenShotgun2`, `LoadShotgun2`, `CloseShotgun2`, `FireCGun`, `GunFlash`, `FireMissile`, `Saw`, `FirePlasma`, `BFGsound`, `FireBFG`, `BFGSpray`, `Explode`, `Pain`, `PlayerScream`, `Fall`, `XScream`, `Look`, `Chase`, `FaceTarget`, `PosAttack`, `Scream`, `SPosAttack`, `VileChase`, `VileStart`, `VileTarget`, `VileAttack`, `StartFire`, `Fire`, `FireCrackle`, `Tracer`, `SkelWhoosh`, `SkelFist`, `SkelMissile`, `FatRaise`, `FatAttack1`, `FatAttack2`, `FatAttack3`, `BossDeath`, `CPosAttack`, `CPosRefire`, `TroopAttack`, `SargAttack`, `HeadAttack`, `BruisAttack`, `SkullAttack`, `Metal`, `SpidRefire`, `BabyMetal`, `BspiAttack`, `Hoof`, `CyberAttack`, `PainAttack`, `PainDie`, `KeenDie`, `BrainPain`, `BrainScream`, `BrainDie`, `BrainAwake`, `BrainSpit`, `SpawnSound`, `SpawnFly`, `BrainExplode`, `Detonate`, `Mushroom`, `Die`, `Turn`, `Face`, `Scratch`, `PlaySound`, `RandomJump`, `LineEffect`, `FireOldBFG`, `BetaSkullAttack`, `Stop`.
Those with an argument count in the table (the MBF21 pointers, which use `Args1` to `Args8` of the frame, and `Spawn`), with the defaults `PostProcessDeh` gives to arguments the patch did not set (none listed: 0):

| Mnemonic | Arguments | Defaults (`Args1`...) | Holds a thing number |
| --- | --- | --- | --- |
| `Spawn` | 0 |  | `Misc1` |
| `SpawnObject` | 8 |  | `Args1` |
| `MonsterProjectile` | 5 |  | `Args1` |
| `MonsterBulletAttack` | 5 | 0, 0, 1, 3, 5 |  |
| `MonsterMeleeAttack` | 4 | 3, 8, 0, 0 |  |
| `RadiusDamage` | 2 |  |  |
| `NoiseAlert` | 0 |  |  |
| `HealChase` | 2 |  |  |
| `SeekTracer` | 2 |  |  |
| `FindTracer` | 2 | 0, 10 |  |
| `ClearTracer` | 0 |  |  |
| `JumpIfHealthBelow` | 2 |  |  |
| `JumpIfTargetInSight` | 2 |  |  |
| `JumpIfTargetCloser` | 2 |  |  |
| `JumpIfTracerInSight` | 2 |  |  |
| `JumpIfTracerCloser` | 2 |  |  |
| `JumpIfFlagsSet` | 3 |  |  |
| `AddFlags` | 2 |  |  |
| `RemoveFlags` | 2 |  |  |
| `WeaponProjectile` | 5 |  | `Args1` |
| `WeaponBulletAttack` | 5 | 0, 0, 1, 5, 3 |  |
| `WeaponMeleeAttack` | 5 | 2, 10, 65536, 0, 0 |  |
| `WeaponSound` | 2 |  |  |
| `WeaponAlert` | 0 |  |  |
| `WeaponJump` | 2 |  |  |
| `ConsumeAmmo` | 1 |  |  |
| `CheckAmmo` | 2 |  |  |
| `RefireTo` | 2 |  |  |
| `GunFlashTo` | 2 |  |  |

`Spawn` takes its thing number from `Unknown 1` (`misc1`), not from an argument.

### `[HELPER]`

`type = N` (the key is compared on its first four letters, case-insensitively) makes the MBF helper dogs spawn as thing `N`, counted from 1 (`HelperThing`, used in `P_SpawnMapThing`).

### `[SPRITES]`, `[SOUNDS]`, `[MUSIC]`

```
[SPRITES]
TROO = DOGS
[SOUNDS]
PISTOL = SHOTGN
[MUSIC]
RUNNIN = MESSAG
```

The key is an original name (before any patch): a sprite name compared on 4 characters, a sound name without `ds` or a music name without `d_`, compared on 6 characters, all ignoring case.
The music names are listed in [dehacked-strings.md](dehacked-strings.md#music-names), the sound names in [sound-names.md](../sound/sound-names.md).
A new sprite name must have exactly 4 characters; a sound or music name 1 to 6 (longer values are cut to 6).
In `[SPRITES]` and `[SOUNDS]` a numeric key is a DSDHacked index ([dsdhacked.md](../../../dsdhacked.md)); `[MUSIC]` has no numeric keys (the code for it is commented out).
Lines starting with `#` are skipped; an unknown key is ignored.
For sounds that play another sound's lump, a rename can depend on the order of the patch; see [Compatibility.md](../../../../Compatibility.md#a-sound-link-ignores-renames-made-after-the-sound-table-grows).

## After all patches: `PostProcessDeh`

If any patch was read, every state is checked against its action's entry in `deh_bexptrs`:

- An `ArgsN` beyond the action's argument count must be 0, or the game stops (`Action ... expects no more than ... nonzero args`). Actions without MBF21 arguments, and actions not in the table, take none.
- Arguments the patch did not set get the defaults from the table above.
- Arguments that hold a thing number are translated like block numbers (DSDHacked).
- The flag arguments of `AddFlags`, `RemoveFlags` (`Args1`, `Args2`) and `JumpIfFlagsSet` (`Args2`, `Args3`) are translated to the engine's flags: in the first, bit *i* is the *i*-th flag of `deh_mobjflags_standard` (0 `SPECIAL`, 1 `SOLID`, 2 `SHOOTABLE`, 3 `NOSECTOR`, 4 `NOBLOCKMAP`, 5 `AMBUSH`, 6 `JUSTHIT`, 7 `JUSTATTACKED`, 8 `SPAWNCEILING`, 9 `NOGRAVITY`, 10 `DROPOFF`, 11 `PICKUP`, 12 `NOCLIP`, 13 `SLIDE`, 14 `FLOAT`, 15 `TELEPORT`, 16 `MISSILE`, 17 `DROPPED`, 18 `SHADOW`, 19 `NOBLOOD`, 20 `CORPSE`, 21 `INFLOAT`, 22 `COUNTKILL`, 23 `COUNTITEM`, 24 `SKULLFLY`, 25 `NOTDMATCH`, 26 `TRANSLATION1`, 27 `TRANSLATION2`, 28 `TOUCHY`, 29 `BOUNCES`, 30 `FRIEND`, 31 `TRANSLUCENT`); in the second, bit *i* is the *i*-th MBF21 flag of the `Thing` list above.

## The `-dehout` log

`-dehout FILE` writes a log of what the parser did; `-dehout -` writes it to standard output.
The file is truncated by the first patch and appended to by the rest.
The log is described in [deh-log.md](../../deh-log.md).

## Built-in patches

The engine WAD carries three patches between its `B_START` and `B_END` markers (namespace `LumpNamespace::Prboom`, looked up with `W_CheckNumForName2`).
`D_DoomMainSetup` applies each when its game is detected, unless `-nodeh` is given:

| Lump | Applied when | Content |
| --- | --- | --- |
| `BFGBEX` | `bfgedition` (the Doom BFG Edition IWADs) | `[STRINGS]`: the names of MAP31 and MAP32. |
| `NERVEBEX` | `gamemission == GameMission::PackNerve` (No Rest for the Living) | `[STRINGS]` level names and `C6TEXT`, `[PARS]` for MAP01 to MAP09, `[MUSIC]` renames. |
| `CHEXDEH` | `gamemission == GameMission::TcChex` (Chex Quest) | A DeHackEd patch emulating `chex.exe`: `Text` blocks, a few `Thing` and `Frame` blocks, `Cheat 0`. |

Their sources are `prboom2/data/lumps/bfgbex.lmp`, `nervebex.lmp` and `chexdeh.lmp`.

## Variants

- The same parser runs for Doom, Heretic and Hexen; the numbers then index that game's tables. Doom-only parts: `Ammo type = 5`, the translucency and Lost Soul defaults of `deh_applyCompatibility`.
- `-boom_deh_parser` (demo playback, complevels 7 to 9): case-sensitive keys, `+` as the only flag separator.
- `-force_incorrect_processing_of_respawn_frame_entry` (demo playback): `Bits2` sets `raisestate`.

## Limits and validation

| Case | Result |
| --- | --- |
| Line longer than 1023 characters | Read as several lines. |
| Key longer than 31 characters | Cut to 31; the rest of the key is then read as the value, so the line does nothing useful. |
| `Infighting group` or `Splash group` below 0 | Game stops. |
| MBF21 argument beyond the action's count not 0 | Game stops (`PostProcessDeh`). |
| `BFG Cells/Shot` and the BFG's `Ammo per shot` differ | Game stops (`PostProcessDeh`). |
| `-deh` file not found | Game stops (`I_RequireDeh`). |
| Negative `Frame` or `Pointer` number, bad `[CODEPTR]` line | Logged; block skipped or ended. |
| Unknown key, unknown flag name, unmatched line | Logged (an unknown `Thing` key not even that); ignored. |

## Quirks

- The character before `=` is dropped from the key (see `deh_GetData`), so the spacing around `=` matters.
- A block line that starts with `=` makes `deh_GetData` write a zero byte before the start of its key buffer (`buffer[--i]` with `i` 0).
- Headers are prefix matches; `Doom version`, `Patch format` and the `Patch File for DeHackEd` line are ignored.
- `Ammo N` and `Weapon N` with `N` out of range are logged (`Bad ammo number`, `Bad weapon number`) but the block still writes `maxammo[N]`, `clipammo[N]` or `weaponinfo[N]`.
  The weapon message prints the number of ammo types instead of the number of weapons.
- `Thing 0` or a negative thing number is not refused; its `Bits` and `MBF21 Bits` keys then write before the start of `mobjinfo` (the other keys are range-checked in `setMobjInfoValue`).
- A `Text` block reads `FROM + TO` characters into a buffer of 2048 bytes without checking the sum.
- With `INCLUDE NOTEXT`, a skipped `Text` block runs until a line that starts with a space or the end of the file: the skipped lines are not stripped, so an empty line (`\n`) does not stop it.

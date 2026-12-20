# Compatibility

Deliberate differences in behaviour from upstream dsda-doom.
Anything not listed here should behave exactly as upstream does.

## Fix signed integer overflow
The first fixes of this kind are in upstream too since v0.30.1 ([PR 999](https://github.com/kraflab/dsda-doom/pull/999) for angles, [PR 1007](https://github.com/kraflab/dsda-doom/pull/1007) for the side of a line); the rest of this section goes further than upstream.

Overly-active compiler could optimize integer overflow, causing a demo desync for one of tested demo files.
The fix is somewhat simple (use unsigned `angle_t` and convert it to signed only at the end) but necessary.

There are other similar Undefined Behaviors throughout the code. We fixed just enough to have working demo (and a little on top of it), not all instances.

`R_CompatiblePointOnSide` and `R_ZDoomPointOnSide` (`prboom2/src/r_main.cpp`) had the same kind of bug.
`x - node->x` overflows once the two points are 32768 map units apart, and clang used that UB to keep the difference in 64 bits for the multiplication, while vanilla wrapped it to 32 bits.
Up to v0.30.0 upstream worked around it by making the parameters `volatile` (only under clang); that is deprecated in C++20.
The subtraction is done in `uint32_t` instead, here and in upstream since v0.30.1, which wraps exactly as vanilla did.
Verified with `competn/doom/movie/e2fa3655.zip` (`fp2-3655.lmp`), which desyncs in E2M3 without either fix.
The other demo upstream names, `dmn01m909.lmp` for `dmnsns.wad`, was not found.

`FixedDiv` (`prboom2/src/m_fixed.hpp`) and `P_InterceptVector2` (`prboom2/src/p_maputl.hpp`) also overflowed, and clang's optimised builds gave a different line of sight over long distances.
`FixedDiv` took `abs` of `INT_MIN`, a value it returns itself when it saturates; `P_InterceptVector2` overflowed in the subtraction for its denominator.
Both now wrap (`WrappingAbs`, `WrappingSub`, `WrappingAdd`), which gives the result GCC builds already had; upstream still has the original expressions.
Verified with `jf267m1443.lmp` (`Junkfood2.wad`, MAP67), which desynced in clang builds only; it needs both fixes.

`FixedDiv(INT_MIN, 0)` returns `INT_MIN` here.
Upstream saturates every other division by zero (`INT_MIN` for a negative number, `INT_MAX` otherwise), but `INT_MIN` itself slips past its check: the game divides by zero and crashes in GCC builds, while clang's optimised builds happen to return `INT_MIN`.
No demo can depend on the crash, and none was seen to reach this.

`P_CheckPosition` and `P_CreateSecNodeList` (`prboom2/src/p_map.cpp`) and `P_XYMovement` (`prboom2/src/p_mobj.cpp`) overflowed for things near the edge of the coordinate range (+-32768 map units) or far from the blockmap's origin: in the thing's bounding box, its offset from the blockmap's origin, and its next position.
They use the same wrapping helpers now.
No behaviour changes: the compilers we use already wrapped here, this only stops relying on it.
Verified with the same demo, which overflowed in 24 places there; the game state is the same on every tic.

More places that overflow on large maps, with huge damage or in very long games wrap now too:
- **`P_PathTraverse`** (`prboom2/src/p_maputl.cpp`), which finds what a shot or a use hits, and its copy for Doom 1.2 demos, `P_SightPathTraverse` (`prboom2/src/p_sight.cpp`). **This changes clang builds:** on maps more than 32768 units wide or high, a line that crosses the point 32768 units from the blockmap's origin could hit other walls than in GCC builds and vanilla, because clang compared the two ends instead of taking the sign of the wrapped difference. Upstream's code does the same when built with clang. In a test of the compiled `P_PathTraverse`, 1.3% of such shots differed before the fix and none after it.
- **`P_AproxDistance`** (`prboom2/src/p_maputl.hpp`), for things more than 32768 map units apart. **This changes clang builds** for a distance of exactly `INT_MIN`, because `abs(INT_MIN)` is undefined.
- **`P_DamageMobj`** (`prboom2/src/p_inter.cpp`) and `PIT_RadiusAttack` (`prboom2/src/p_map.cpp`, the vertical push, where the map asks for it), the knockback of very high damage: a telefrag (10000) overflows, so it pushes by a wrapped, often negative amount.
- **`A_PosAttack`, `A_SPosAttack`, `A_CPosAttack`** (`prboom2/src/p_enemy.cpp`), the angle of the shot. It is an `angle_t` now (upstream: `int`), which may wrap.
- **Scrolling walls, floors and ceilings** (`prboom2/src/dsda/scroll.cpp`), whose offsets grow for as long as the level runs.
- **The remaining sums of the same kinds:** bounding boxes and their offset from the blockmap's origin (`p_map.cpp`, `p_enemy.cpp`, `p_spec.cpp`, `p_setup.cpp`, `p_maputl.cpp`, `hexen/po_man.cpp`), the ends of traced lines, and the line differences of the normal sight check (`p_sight.cpp`). No demo was seen to overflow in these; clang compiles them to the same code as before.

GCC builds do not change: they already wrapped everywhere here. Clang builds now give the same results as GCC builds.

The UDMF thruster flags (`ThrustFlagsFromUdmf`, `prboom2/src/dsda/scroll.hpp`) are `thrustgroup + (thrustlocation << 5)`, which upstream computes in `int` and can overflow for absurd map values.
We compute it in `uint32_t`; for every value that does not overflow the result is the same.

## Unreadable autoload files are skipped

A `.wad`, `.lmp` or `.zip` found in an autoload directory that cannot be read, a
dangling symlink or a file without read permission, is skipped with a warning:

```
Skipping unreadable /home/user/.dsda-doom/autoload/doom-all/DOOM2.WAD
```

Upstream stops the game instead: `W_AddFile: couldn't open ...` for a WAD, or the
not-found error from `I_RequireZip` for a ZIP. On POSIX the WAD case also
segfaulted while exiting, which has been fixed separately.

Only files found by scanning the autoload directories are affected. A file named
on the command line (`-file`, `-iwad`, ...) that cannot be opened still ends the
game, as upstream.

Code: `IsReadableOrWarn` in `prboom2/src/d_main.cpp`, called from
`LoadWADsAtPath` and `LoadZIPsAtPath`.

## Game controller button names are bounds-checked

Upstream checks the button number against `sizeof(button_names)`, the table's size in bytes rather than its number of entries.
A button number from 23 up to the byte size read past the table; it now gets the name `misc`, like any unknown button.
Only the name shown in the menu is affected, not input or demos.

Code: `dsda_GameControllerButtonName` in `prboom2/src/dsda/game_controller.cpp`.

## Text file name no longer overruns its buffer

With `-export_text_file`, a demo whose name does not end in `.lmp` gets `.txt` appended (`demo.foo` becomes `demo.foo.txt`).
Upstream allocates the name's length plus 4 bytes for it, one short of the terminating zero, so `strcat` writes one byte past the buffer.
The name is now built as a `std::string`, so there is no buffer to overrun. The file name and its contents are unchanged; only the heap write past the end is gone.
Demos ending in `.lmp` (in any case) never took this path.

Code: `dsda_TextFileName` in `prboom2/src/dsda/text_file.cpp`.

## Too many explicit polyobject segs no longer overrun a buffer

`SpawnPolyobj` collects the segs of a polyobject whose lines are numbered explicitly (`PO_LINE_EXPLICIT`, here `k_PolyLineExplicit`) in an array of 64.
Upstream stores each seg first and checks the count afterwards, so the 65th seg is written one entry past the end of the array, and only then does the game stop with its error.
We check before storing.
Maps that load are not affected: 64 segs still work, and more still stop with the same message.

Code: `prboom2/src/hexen/po_man.cpp`.
Upstream should move its check too.

## `-setmem` checks its arguments

`-setmem` tells the overrun emulation (the donut special and the "missed back side" overrun read it) what the start of DOS memory held: `dos622`, `dos71`, `dosbox` or a list of 1 to 10 bytes.
Upstream reads past the end of the argument array in two cases:
- **`dos622`:** an `else` is missing after its test, so upstream selects the DOS 6.22 bytes and then also reads the arguments as a list of 10 bytes, although only one was given. This crashed our build before the fix. Here it gives the DOS 6.22 bytes, which are also the default without `-setmem`.
- **A list of fewer than 10 bytes:** upstream always reads 10. Here the bytes that were not given keep their DOS 6.22 values.

Upstream also ignores it when an argument is not a number (a typo such as `dos62`, or `1 x 3`): it stores whatever its variable holds, which is the previous number, or an undefined value for the first one.
Repeating the previous number could be meant as a shorthand, but that is unlikely: an undefined first value makes no sense for one, and the old PrBoom+ manual and change log only mention `dosbox`, `dos71` and `dos622`, not lists.
The game does not store `-setmem` in demo footers, so it is only ever typed by hand, and `1 1 3` says the same as `1 x 3` did.
Here the game stops with an error that names the argument, when the emulation first needs the bytes.

`dos71`, `dosbox` and a full list of 10 numbers work as before.

Code: `GetMemoryValue` in `prboom2/src/g_overflow.cpp`.
Upstream should add the `else`, stop the loop at the number of arguments (as it did until commit `e6745a8f2`, 2022) and check the result of `M_StrToInt`.

## Player starts outside the 8 slots are not stored

A player start is stored in `playerstarts[arg1][player]`, which has 8 slots (`MaxPlayerStarts`), but upstream does not check `arg1`.
HEXDD's `MAP36` has seven starts (players 2 to 8) with an `arg1` of 99, so upstream writes them far past the end of the array, over whatever the compiler put there.
In the 0.30.0 build we tested that was `linespeciallist`, the list of scrolling walls; the game did not crash.

A UDMF map can also give a negative `arg1`, which writes before the array. With a slot of -1 (set in the debugger on the same map), our build without this check crashed while loading the level.

Here such starts are not stored.
The 8 slots hold the same as in upstream, and nothing else is overwritten. The start can still place its player when the level begins, as upstream's does.

Upstream does this in v0.29.0, v0.29.4, v0.30.0 and v0.30.2. [PR 982](https://github.com/kraflab/dsda-doom/pull/982) stored such starts in slot 0 instead, without a check for negative values, but it was reverted before v0.30.0 (commit `0fab2470d`, without a reason).
Upstream should skip them too.

Code: `P_TrySpawnPlayer` in `prboom2/src/p_mobj.cpp`.

## Hexen level exits to a slot that does not exist use slot 0

A level exit names the slot of player starts to arrive at (see the section above). In Hexen the game looks the start up in `playerstarts` with that number, for the arrival and later for every rebirth in co-op; upstream does not check it, so a number outside the 8 slots reads outside the array.
What happens depends on what lies there. Leaving `MAP01` for `MAP02`, in the 0.30.0 build and in ours without this fix:

- **99 and -5**: no player is placed. The player keeps pointing to the deleted object from `MAP01`, whose memory another thing of `MAP02` uses by then.
- **8**: the game stops with `P_SpawnPlayer: Unknown class type`.

Here the players arrive at slot 0, the default one, and are reborn there.
No line in `HEXEN.WAD` or `HEXDD.WAD` exits to a slot above 5.

In Hexen an exit to 99 ignores a start with slot 99, even where the map has both. In upstream such a pair can work by luck: the start is written outside the array and read back from the same place.
On ZDoom-format maps in Doom and Heretic such a pair works, here and upstream: there the level start compares the two numbers (`P_ShouldSpawnPlayer`) and does not use the array.

Upstream should check the number too.

Code: `G_DoTeleportNewMap` in `prboom2/src/g_game.cpp`.

## The `ANG*` (here `Angle*`) angle constants have one type

The binary-angle constants in `tables.hpp` used to have mixed types: `ANG45`, `ANG90`, `ANG135` (and so `ANG1 = ANG45/45`; here `Angle45`, `Angle90`, `Angle135`, `Angle1`) were `int`, while `ANG180`...`ANG315`, `ANG60` and `ANGLE_MAX` (here `Angle180`...`Angle315`, `Angle60`, `AngleMax`) were `unsigned int`, because a hex literal is `unsigned` only when it does not fit in an `int`.
They are all `unsigned int` (`angle_t`) now (`0x20000000u`...), as `constexpr angle_t` constants.

Where the old code did signed arithmetic with an `int` constant, the use site now says so, to keep the old result:
- `SignedAngle(...)` (`tables.hpp`) for comparisons with signed angles: `AngleToSlope` and `P_RandomHitscanSlope` (a pitch from -90 to +90 degrees), and every `AngleAbs(...)` compared with an angle (`A_PotteryCheck`, `A_DragonFlight`, `DragonSeek`, `MAX_ANGADJUST` (here `MaxAngleAdjust`) in `AdjustPlayerAngle`) - `AngleAbs` gives `INT32_MIN` for the half circle, which must stay below the limit;
- `-(Angle90 / 20)` instead of upstream's `-ANG90 / 20` in `A_Saw` and `A_GauntletAttack` (the same value as the old `int` division);
- `lookdir * SignedAngle(Angle1)` (upstream `lookdir * ANG1`) in `dsda_PlayerPitch` (a negative `lookdir` must stay negative before the conversion to `double`).

Two expressions overflowed `int`, which is undefined behaviour, and so behaved differently depending on the compiler:

| Expression | GCC (any level), clang `-O0`, vanilla | clang `-O2` (our optimised builds) |
| --- | --- | --- |
| `G_CheckSpot` (Doom's respawn teleport fog, multiplayer): `(ANG45 * (angle / 45)) >> ANGLETOFINESHIFT` (here `Angle45`, `AngleToFineShift`) | wraps: spots facing 180...315 degrees give -4096...-1024 | no wrap: 4096...7168 |
| polyobject speed (`EV_RotateZDoomPoly`, both halves of a swing door in `EV_OpenZDoomPolyDoor`): `(speed * direction * (ANG90 / 64)) >> 3` (here `Angle90`) | wraps for `speed` >= 128: only the low byte counts, read as signed (200 acts as -56, 256 as 0) | no wrap (linear up to 1023), except for the mirrored half of a swing door, which wrapped |

Both now wrap as in vanilla for every build, computed without undefined behaviour (an unsigned product for `G_CheckSpot`, `SignedAngle(product) >> shift` for the polyobjects).
Upstream has fixed `G_CheckSpot` the same way since v0.30.1 ([PR 1036](https://github.com/kraflab/dsda-doom/pull/1036), [PR 1037](https://github.com/kraflab/dsda-doom/pull/1037)), so only the polyobjects still differ.
For our optimised builds this changes:
- `G_CheckSpot` in complevels up to Final Doom and PrBoom 4: the `switch` there emulates vanilla's reads for the wrapped values, but used to see 4096...7168 - 180 degrees took the plain `case 4096` instead of the emulated `case -4096`, and 225 degrees or more ended in `Log::Fatal("G_CheckSpot: unexpected angle")`. All eight directions now get the vanilla emulation.
  The tables are read with the unsigned index, so newer complevels (no `switch`) keep the values our optimised builds read; GCC and Debug builds read before the start of the tables there.
- Polyobject speeds 128...255 (the most a Hexen-format map can pass; UDMF can pass more) now behave as in vanilla, and both halves of a mirrored swing door turn alike.

Verified by comparing every object file of the game, with debug info stripped, before and after: byte-identical except `G_CheckSpot`, `EV_RotateZDoomPoly` and `EV_OpenZDoomPolyDoor` (above), two jump tables in `g_game.cpp` that moved with `G_CheckSpot`'s, and `A_PotteryCheck`, where the same signed comparison is compiled the other way round.
The two new expressions give the same results as the old ones compiled by GCC for every spot angle (all 65536 `short` values) and for speeds -2048...2048 in both directions.
The spec suite and the Heretic archive pass (neither reaches these two places).

Code: `prboom2/src/tables.hpp` and the use sites above.

## Packed structures use `#pragma pack` on every compiler

Structures read from files as they are (WAD map lumps, texture and animation lumps, MIDI, GENMIDI and ACS headers, automap and GL vertex data) were packed with `__attribute__((packed))` on GCC and Clang, and some of them with `#pragma pack` under `#ifdef _MSC_VER` for MSVC.
They now use `#pragma pack(push, 1)` / `#pragma pack(pop)`, which all three compilers support, and each has a `static_assert` on its size, so the layout is pinned on every compiler.
Apart from `mapthing_t` below, Clang builds are unchanged (identical object files). The other changes:
- `mapthing_t` (`doomdata.hpp`) sat inside the MSVC-only pack region without being a lump, so only MSVC packed it: 58 bytes there, 60 on GCC and Clang. It is part of `mobj_t`, which savegames store as it is, so upstream's MSVC Windows package and its MinGW, Linux and macOS packages write different savegame layouts.
  We follow MSVC, because upstream's MSVC Windows package is the most played build: `mapthing_t` is packed on every compiler (58 bytes, pinned by a `static_assert`). Savegames from upstream's GCC and Clang builds (MinGW, Linux, macOS) no longer load in ours; savegames from its MSVC build keep this part of the layout.
  It is also the original layout. Until upstream commit `8a6a73e13` ("Migrate to new mapthing_t", kraflab, 2023-01-26), `mapthing_t` was the Hexen map lump structure marked `PACKEDATTR`, so `spawnpoint` was packed on every compiler.
  That commit broke it: it renamed the lump structure to `hexen_mapthing_t` and added the larger internal `mapthing_t` inside the MSVC-only pack region, but without `PACKEDATTR`. Since then only MSVC packs it (58 bytes), while GCC and Clang builds - MinGW, Linux, macOS - use 60. No report of this was found; each build reads its own savegames, so it only shows when a savegame moves between builds.
- MSVC: the structures in `r_data.cpp`, `gl_intern.hpp`, `gl_map.cpp`, `am_map.hpp`, `p_spec.hpp` and `MUSIC/oplplayer.cpp` had no MSVC packing at all. They are packed there now too, but none of them has padding in its natural layout either, so nothing changes in practice; they are only pinned now.

Code: `prboom2/src/doomdata.hpp` and the files above.

## A GENMIDI lump too short for its instruments is refused

The OPL music player reads the GENMIDI lump as an 8-byte header and 175 instruments of 36 bytes (6,308 bytes), without checking the lump's length.
Upstream reads past the end of a shorter lump (a broken PWAD); even a lump under 8 bytes has its header compared.
Such a lump is now refused, as a lump with a wrong header already was: the OPL player does not start, the other music players are unaffected.
The GENMIDI of the IWADs (11,908 bytes, with the instrument names) and any complete one load as before.
Upstream could add the same check.

Code: `LoadInstrumentTable` in `prboom2/src/MUSIC/oplplayer.cpp`.

## Lump and texture names use a plain hash

The lookup tables for lumps and textures put each name in a bucket by `W_LumpNameHash`. Upstream uses Lee Killough's hash (the first character, then the second times 3, the others times 2, the eighth taken whenever the seventh is not NUL); ours is a plain `hash * 31 + toupper(c)` over the name, stopping at the first NUL or after 8 characters.
The hash values differ, but nothing stores them, and every lookup finds the same lump or texture: the lookups compare names with `strncasecmp(..., 8)`, both hashes fold case and stop where that comparison stops, so all lumps of one name share a bucket in either case, in the same order (the latest one first). A test built the tables of all four IWADs with both hashes and compared every lookup (each name, lower case, longer than 8 characters, random names, in three namespaces): no difference.
The new hash also passes each character to `toupper` as `unsigned char`; upstream passes a `char`, which is undefined for bytes above 127 (glibc accepts it, MSVC's debug runtime asserts).
Upstream's hash is kept, commented out, next to ours as the fully compatible variant.

Code: `W_LumpNameHash` in `prboom2/src/w_wad.cpp`; used by `W_HashLumps`, `W_FindNumFromName2` and the texture table in `prboom2/src/r_data.cpp`.

## Degree and radian conversions are more precise

`DEG2RAD` and `RAD2DEG` (`r_main.hpp`) are the functions `DegreesToRadians` and `RadiansToDegrees` here.
They multiply once by pi/180 (or 180/pi) computed at compile time, in the argument's precision (`double` for a `double`); the macros multiplied and divided, and used the `float` pi even for a `double`.
They are exact at the points that matter, asserted at compile time: 360 degrees is the correctly rounded 2 pi, 180 degrees is pi, and pi goes back to 180 degrees.

Only the OpenGL renderer uses them: the sky dome (`SkyVertex`, whose code is unchanged) and `M_ChangeFOV` (the vertical field of view, the sky box plane and the sky offsets).
Those values change slightly and are closer to the exact ones. Measured in a test program built with the game's flags (`-O2 -ffast-math`) on Clang and GCC, over the whole `gl_render_fov` range (20 to 160) and 4:3, 16:9 and 16:10 screens: the largest relative error against an exact reference drops from 4.0e-4 to 4.6e-5 for the sky's upward angle (where `asin` is close to its limit), and from 3.1e-7...1.8e-6 to 1.5e-7...6.3e-7 for the vertical field of view, the sky box plane and the sky offsets.
The changes are far below a pixel. It is not game state, so demos are not affected (the spec suite passes on both compilers).

Code: `prboom2/src/r_main.hpp`, `M_ChangeFOV` in `prboom2/src/e6y.cpp`.

## Upstream documentation corrected

Three of upstream's documents described the code wrongly or incompletely; they are corrected here, checked against the code (the same in upstream at `08d0369c3`).
Upstream has the same text, so these are worth reporting.

- `docs/dsda_demo_format.md`:
  - the end marker location and the count after it are big-endian, and the location counts from byte 0 of the file;
  - that count is the number of commands (one per player per tic), not of tics;
  - the header has a flags byte (format version 2) and a UDMF version byte (version 3), so the complevel-specific header starts at byte 16, 17 or 18 by format version, not always at 16;
  - a demo that starts from a key frame has the key frame after that header;
  - action bit 5 is Look (2 bytes), not reserved.
- `docs/hud.md`: a `DSDAHUD` lump does not replace the default lump as a whole; each game and variant is taken from the first source that defines it (the `-hud` file, then the lumps from the last loaded WAD to the first).
- `docs/dsdhacked.md`: it asks patches to set `Doom version = 2021`; DSDA-Doom itself does not read that value.

The full descriptions are in `docs/files` (`demo/dsda.md`, `wad/definitions/dsdahud.md`, `wad/definitions/dehacked.md`).

The test data had a macOS AppleDouble file, `spec/support/lmps/heretic/54391/._e3m1-02614.lmp` (metadata that macOS writes beside a file it copies to a non-Mac disk, not a demo); it is removed here, and upstream still has it.

## The custom skill does not use pointers from a savegame

A savegame of the custom skill (since v0.30.2, [PR 750](https://github.com/kraflab/dsda-doom/pull/750)) holds its `skill_info_t` as it is in memory, with the pointers to its texts.
Upstream uses them after loading. In another run of the game they point anywhere, so asking for the skill's name (the skill cheat) reads invalid memory and can crash.
Verified in v0.30.2: after loading in a new process the name cannot be read.
Here the numbers are taken from the savegame and the texts from the running game. The file format is the same.

Hexen has names for its own five skills only (`hexen_skill_fighter` and the others); upstream reads past their end for the custom skill, here it is called "Custom Skill" as in the other games.

Upstream should do the same.

Code: `dsda_UnArchiveCustomSkill` in `prboom2/src/dsda/save.cpp`, `dsda_skill_str` in `prboom2/src/m_cheat.cpp`.

## Two small display differences

- **`map_totals` in a deathmatch** (`dsda_PrintDMStats`, `prboom2/src/dsda/hud_components/stat_totals.cpp`): upstream's text has a space after the last player's frags, ours does not. It is invisible.
- **Automap line traces** (`AM_drawLineTraces`, `prboom2/src/am_map.cpp`): when a trace has faded, upstream removes the earliest one in its list, ours removes the faded one. They are the same unless a trace has no length (it starts and ends at one point): upstream then removes another trace that may still be visible.

# To report upstream

Behaviour that looks like an upstream bug, kept as it is here for compatibility.

## Dead single-player stats state `#define`s removed

`wi_stuff.cpp` defined states for the single-player stats screen that nothing used, and that do not match the states the code steps through:

| `#define` | Value | What the code uses |
| --- | --- | --- |
| `SP_KILLS` | 0 | kills are counted in state 2 |
| `SP_ITEMS` | 2 | items in state 4 |
| `SP_SECRET` | 4 | secrets in state 6 |
| `SP_FRAGS` | 6 | single-player has no frags stage (state 6 is secrets) |
| `SP_TIME` | 8 | time is counted in state 8 (the only match) |
| `SP_PAR` | `ST_TIME` | `ST_TIME` is not defined anywhere; par is counted with the time in state 8 |
| `SP_PAUSE` | 1 | every odd state is a pause, not just 1 |

They were removed with the switch to the `SingleStatsState`, `NetgameStatsState` and `DeathmatchStatsState` enums, which keep the numbers the code always used.
Behaviour is unchanged. Here they are removed; upstream could remove them too.

Code: the stats screens in `prboom2/src/wi_stuff.cpp` (`WI_updateStats`, `WI_updateNetgameStats`, `WI_updateDeathmatchStats`).

## `analysis.txt` writes `signature -1`

Every flag in `analysis.txt` is written as 0 or 1, and `signature` reads like one of
them. It has a third value: `-1` when the
demo's `FEATURES` lump is malformed or its signature does not match (`0` means there
is no lump, `1` a valid signature). A reader that treats it as a flag takes `-1` as
set, so a demo with a bad signature passes as signed. Our own spec suite did exactly
that until it was fixed.

We still write `-1`. Upstream could document the three values, or split them into
separate keys.

Code: `DemoEx_GetFeatures` in `prboom2/src/dsda/exdemo.cpp` sets the value
(`Signature` in `prboom2/src/dsda/exdemo_signature.hpp`), and `dsda_WriteAnalysis`
in `prboom2/src/dsda/analysis.cpp` writes it.

## Heretic ignores a patched "Ammo per shot" when firing

A DEHACKED `Weapon N` block can set `Ammo per shot`, which writes `weaponinfo[N].ammopershot`; in Heretic `weaponinfo` is `wpnlev1info`.
Heretic reads that field only to decide whether the weapon has enough ammo (`Heretic_P_CheckAmmo`, also when picking a weapon to switch to).
The fire functions subtract fixed amounts instead (`A_FireGoldWandPL1` and the others subtract `GoldWandAmmoPerShot` and so on, upstream's `USE_GWND_AMMO_1`...).
So a patch that changes it changes when the weapon can fire, but not how much each shot uses: with `Ammo per shot = 5` the Gold Wand needs 5 ammo to fire and still uses 1 per shot.

We keep this, as changing it would change behaviour under patches.
Upstream could make the fire functions subtract `ammopershot`, as Doom's weapons do through `P_SubtractAmmo` for MBF21.

Code: `Heretic_P_CheckAmmo` and the Heretic `A_Fire...` functions in `prboom2/src/p_pspr.cpp`; the patch is applied in `deh_procWeapon` (`prboom2/src/d_deh.cpp`).

## `ST_TALLNUMWIDTH` could not compile

`st_stuff.cpp` defined `#define ST_TALLNUMWIDTH (tallnum[0]->width)`, but `tallnum` is an array of `patchnum_t` structs (`static patchnum_t tallnum[10]`), so `->` is invalid; nothing used the macro, so no compiler ever saw it.
Here it is the function `StatusTallNumWidth()` reading `tallnum[0].width`, still unused and marked `[[maybe_unused]]`. Behaviour is unchanged.
Upstream could fix or drop the macro.

Code: `prboom2/src/st_stuff.cpp`.

## Three functions marked "pure" have side effects

`PUREFUNC` (`__attribute__((pure))`, `doomtype.hpp`) promises the compiler that a function only reads memory and has no other effect, so it may merge repeated calls or drop a call whose result is unused. Three of the functions marked so do have effects:
- `R_TextureNumForName` (`r_data.cpp`) stops the game with `Log::Fatal` when the texture does not exist;
- `R_SafeTextureNumForName` (`r_data.cpp`) writes a debug log line for a missing texture;
- `P_FindDoomedNum` (`p_mobj.cpp`) allocates and fills its hash table on the first call.
The other functions marked `PUREFUNC` or `CONSTFUNC` are pure. The promise matters: building without these attributes changes the code of 22 object files.
In practice the three are harmless - their results are always used (they are `[[nodiscard]]` now, and nothing warns), and the effects are an error exit, a log line and a one-time setup; the attribute never merged or dropped a call to them (the number of calls in every object file is the same with and without it).
Here the attributes are comments (see `TODO.md`); these three keep the "pure" note as their intent, with the effect named next to it.
Upstream could remove `PUREFUNC` from them.

Code: `prboom2/src/r_data.cpp`, `prboom2/src/p_mobj.cpp`.

## DEH cannot replace six automap messages

The automap's "Rotate Mode ON/OFF", "Overlay Mode ON/OFF" and "Textured Mode ON/OFF" messages have the
same kind of replaceable string variable as every other message (`s_AMSTR_ROTATEON`, ..., here `GameTextId::AutomapStringRotateOn`, ...), but no row in
DEH's string table, so a BEX `[STRINGS]` entry such as `AMSTR_ROTATEON = ...` is ignored and an old-style
`Text` replacement cannot find them. Every other automap message (`AMSTR_FOLLOWON`, `AMSTR_GRIDON`, ...) can
be replaced. It looks like the rows were forgotten when the messages were added.

Kept as it is: here they stay not replaceable (an empty DEH name in the `DehNames` table, `d_deh.cpp`).
Upstream could add the six rows.

Code: `deh_strlookup` in `prboom2/src/d_deh.cpp` (rows), the `s_AMSTR_*` variables next to it, and their
use in `prboom2/src/am_map.cpp`.

## A sound link ignores renames made after the sound table grows

Some sounds play another sound's lump (`sfxinfo_t::link`): the chaingun (`dschgun`) plays the pistol's at its own
pitch, and eight Heretic sounds link the same way. Upstream's link is a pointer into the game's static sound table.
DEH/BEX renames (BEX `[SOUNDS]`, old-style `Text` blocks) write into `S_sfx`, which is that static table until the
table first grows (a DEHEXTRA `Sound` number past the end, a BEX `[SOUNDS]` number past the end, a new ambient
sound); from then on `S_sfx` is a heap copy, and a rename changes only the copy while the link still reads the
original. So the result depends on the order in a patch:

| Patch | Pistol plays | Chaingun plays |
|---|---|---|
| BEX `PISTOL = SHOTGN` | DSSHOTGN | DSSHOTGN |
| the rename, then `Sound 700` | DSSHOTGN | DSSHOTGN |
| `Sound 700`, then the rename | DSSHOTGN | DSPISTOL |

Kept as it is: links are an `SfxId` here, resolved by `dsda_LinkedSFX` through the original table, which reproduces
the table above. Upstream could resolve links through `S_sfx`, so that a link always follows the current name.

Code: `dsda_LinkedSFX` and `dsda_PrepAllocation` in `prboom2/src/dsda/sfx.cpp`, `I_GetSfxLumpNum` in
`prboom2/src/SDL/i_sound.cpp`.

## A chicken that cannot turn back loses its D'Sparil mark

Since 0.30.0 ([PR 989](https://github.com/kraflab/dsda-doom/pull/989)) the wizards D'Sparil summons do not count towards the maximum kills.
They carry a mark for it (`MobjIntFlag::SpawnedByDSparil`, upstream `MIF_SPAWNED_BY_DSPARIL`), which is passed on when one is turned into a chicken and when the chicken turns back.

When there is no room to turn back, `P_UpdateChicken` replaces the chicken with a new one, which does not get the mark.
Killing it, or the wizard it turns into later, then counts as a normal kill, so the HUD and `levelstat.txt` can show more kills than the maximum.
Only the statistics are affected, not the game.

Kept as it is; upstream's v0.30.2 still has it.
Upstream could copy the mark to the new chicken too, as it already does for the monster a few lines above.

Code: `P_UpdateChicken` in `prboom2/src/p_enemy.cpp`.

## `-dsdademo` demos depend on the viewer's "Allow Jumping"

Steering in the air is allowed when jumping is (`dsda_LegacyAirControl`).
In demos recorded with `-dsdademo` jumping used to be always allowed. Since 0.30.0 ([PR 1006](https://github.com/kraflab/dsda-doom/pull/1006)) it needs the "Allow Jumping" setting (`dsda_allow_jumping`, off by default) there too, or a map whose `UMAPINFO` has `jumping = require`.

The setting is the viewer's and is not stored in the demo, so such a demo goes out of sync when the player steers in the air and the viewer's setting differs from what it was recorded with. That includes demos from v0.29.4, where it was always on.
The jumps recorded in the demo still happen with the setting off (playback does not ask for it, `P_PlayerThink`); only the steering during them is lost.
Verified with a demo made for it: in 0.30.0 and here the player ends in another place with the setting off.

Kept as it is; upstream's v0.30.2 still has it. (The demo format promises no compatibility between versions for these demos, see [docs/dsda_demo_format.md](docs/dsda_demo_format.md).)
Upstream could let the setting decide only about the jump key, and keep the air control of `-dsdademo` demos always on.

Code: `dsda_AllowJumping` in `prboom2/src/dsda/excmd.cpp`, `dsda_LegacyAirControl` in `prboom2/src/dsda/mapinfo/legacy.cpp`.

## The silent line teleport special crashes without a line

`Teleport_Line` (215) moves a thing from the line that was used to another one, so `EV_SilentLineTeleport` reads that line without checking that there is one.
A ZDoom special can also run without a line: a monster's death special, a picked up item's special, and since 0.30.0 a boss action (`DSDADoom_SpecialAction` in `UMAPINFO`).
The game then crashes if a two-sided line with the tag exists.
Verified by calling the special without a line in 0.30.0 and here: both crash.

Kept as it is for now; fixing it is in [TODO.md](TODO.md), with a check of the other specials.
Upstream could return 0 when there is no line, as most other specials do.

Code: `EV_SilentLineTeleport` in `prboom2/src/p_telept.cpp`, called by `P_ExecuteZDoomLineSpecial` in `prboom2/src/p_spec.cpp`.

## The beta sprites are listed twice and misnamed in `.gitattributes`

[PR 948](https://github.com/kraflab/dsda-doom/pull/948) (0.30.0) added `bon3a0.ppm` and `bon4a0.ppm` with two slips, both still in v0.30.2:

- `prboom2/data/CMakeLists.txt` has them in `SPRITES` twice: after the dog sprites and in a group of their own. They are only dependencies there, so `dsda-doom.wad` is the same.
- `.gitattributes` calls them `.lmp` instead of `.ppm`, so `-text` does not apply to them and git decides by itself whether they are text. That does no harm today: both contain zero bytes, so git takes them for binary. It also lists them in `sprites/free/`, a folder that does not exist (nor do the dog sprites listed there).

Here they are listed once, with the right names. `dsda-doom.wad` has the same lumps as the one from 0.30.0.
Upstream could do the same.

## `-skiptic` and `-skipsec` count from the start of each level

They skip to a moment of a demo. Until v0.30.0 that was counted from the start of the demo; since v0.30.1 ([PR 1016](https://github.com/kraflab/dsda-doom/pull/1016)) it is counted from the start of the current level.
That makes them work together with `-warp` (`-warp 3 -skiptic 500` now stops 500 tics into `MAP03`; before, the 500 tics had already passed), but it changes them without `-warp` in a demo of several levels:

| `30uv1755.lmp` (54312 tics, 30 levels) | v0.30.0 | v0.30.1 and here |
| --- | --- | --- |
| `-skiptic 500` | stops at tic 500 | stops at tic 727, 500 tics into the second level |
| `-skiptic 20000` | stops at tic 20000 | never stops: no level is that long, so the whole demo is skipped and the game exits |

Kept as it is; upstream's v0.30.2 still has it. Negative numbers (counted from the end of the demo) are not affected.
Upstream could count from the start of the level only when `-warp` is used.

Code: `dsda_EvaluateSkipModeBuildTiccmd` in `prboom2/src/dsda/skip.cpp`.

## Hexen's kill counts survive a new game

Since v0.30.1 ([PR 840](https://github.com/kraflab/dsda-doom/pull/840)) Hexen keeps the kill counts of every map of a hub (`hub_mapstats`), so they are back when the players return to a map.
They are cleared when the players enter another hub, but not when a new game starts, although the stored maps themselves are (`SV_Init`).
The first visit to a map in the new game then shows the kills from the game before.
Verified in v0.30.1 and here: 17 kills on `MAP02`, then a new game; `MAP02` starts with 17 kills.

Kept as it is; upstream's v0.30.2 still has it. Only the statistics are affected, not the game.
Upstream could clear `hub_mapstats` in `SV_Init`, which both cases call.

Code: `SV_MapTeleport` in `prboom2/src/hexen/sv_save.cpp`, `dsda_HexenPrepareInitNew` in `prboom2/src/dsda/mapinfo/hexen.cpp`.

## Hexen savegames from v0.30.0 stop v0.30.1

The same change adds data to Hexen savegames, but the savegame version stays 7 (`SaveGameVersion`).
A Hexen savegame from v0.30.0 therefore passes the version check and is read wrongly: the game stops with "G_DoLoadGame: Bad savegame" instead of asking first.
Verified with upstream's builds of both versions.

Kept as it is, also in upstream's v0.30.2. Savegames of the other games are not affected.
Upstream should have increased the version.

Code: `SaveGameVersion` in `prboom2/src/p_saveg.hpp`, `dsda_ArchiveAll` in `prboom2/src/dsda/save.cpp`.

## `-dsdademo` demos with free look from before v0.30.2 go out of sync

Since v0.30.2 ([PR 1039](https://github.com/kraflab/dsda-doom/pull/1039)) every command of such a demo says whether free look is on (`ExCmdAction::FreeLook`), and playback follows it.
Older demos do not have that bit, so free look counts as off in them: the pitch still changes, but shots no longer follow it.
Before, the first look turned the setting on.

Upstream did this on purpose (its commit says "removes compat with older dsdademos"), and the demo format promises no compatibility between versions for these demos (see [docs/dsda_demo_format.md](docs/dsda_demo_format.md)). It did not change the format version, so the game cannot tell the two kinds apart and gives no warning.
Verified with a demo made for it, which looks up and shoots: in v0.30.2 and here, the random state differs from v0.30.1.

Kept as it is.
Upstream could have increased the format version and kept the old behaviour for the older ones.

Code: `G_Ticker` and `G_BuildTiccmd` in `prboom2/src/g_game.cpp`.

## The custom skill is lost when its savegame is loaded in a new game process

The current skill (`skill_info`) is a copy, made while the savegame is being loaded, before the custom skill in it is read.
After a start of the game its settings are still empty at that point, so the loaded game runs without them: no fast or respawning monsters, normal damage and ammo.
It lasts until something sets the skill up again, such as loading the savegame a second time.
Verified in v0.30.2 and here with fast, respawning monsters, half damage and four times the ammo: all of them are gone after loading.

Kept as it is. Upstream could call `dsda_RefreshGameSkill` after `dsda_UnArchiveCustomSkill`.

Code: `dsda_UnArchiveAll` in `prboom2/src/dsda/save.cpp`.

## Nightmare savegames do not move between normal and `-solo-net` games

The custom skill is stored if the game is on the last skill. Net games (also `-solo-net`) do not have the custom skill, so there the last one is the hardest of the game's own, and its data is stored and expected instead.
A savegame on that skill (Nightmare in Doom) from a normal game, loaded with `-solo-net`, is therefore read wrongly and stops the game with "G_DoLoadGame: Bad savegame".
Verified in v0.30.2 and here.

Kept as it is. Upstream could store the skill only if `customskill` is set, and store a marker that says so.

Code: `dsda_ArchiveCustomSkill` in `prboom2/src/dsda/save.cpp`.

## The custom skill settings are not saved

The options of the custom skill (`dsda_skill_...`) are not in the list of options written to the configuration file (`cfg_defs`), so after a restart the custom skill builder shows the defaults again.
The other game modifiers (`dsda_fast_monsters` and so on) are not saved either, so this may be on purpose.

Kept as it is. Upstream could add them to the list.

Code: `cfg_defs` in `prboom2/src/m_misc.cpp`.

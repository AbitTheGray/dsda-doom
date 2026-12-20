# TODO

The final goal is to separate the gameplay part from the window. We want to be able to run the game headless, to render it into a video stream (using `ffmpeg`) without a window...
For that, we need to eliminate global-scope variables and everything `extern`.
We should end up with a library and an executable projects.

Things below are noted for later.
Nothing here is being worked on right now.

## Approach notes

Lessons from the cleanup series that will matter again, also once we start restructuring real C++ code.

- **Convert by contiguous block or by file, not by name prefix.**
  Grouping by prefix leaves blocks half converted: after `SORCBALL_`/`SORC_DEFENSE_` (`p_enemy.cpp`), `BOUNCE_TIME_UNIT`, `SORCFX4_RAPIDFIRE_TIME` and `SORCFX4_SPREAD_ANGLE` are still macros right below the new constants.
- **Take an inventory before planning a series.**
  A read-only script (in the scratch folder, not in the repo) that classifies every candidate - for `#define`s: a value, a function-like macro, used in `#if`/`#ifdef`/`defined()`, text or string - shows how much is real work and which items need a design rather than a mechanical change.
  Rerun the same idea for later series (globals, `extern`s, C arrays).
- **Parallel named constants may want to become one table keyed by an enum.**
  E.g. the Heretic ammo values: `<Weapon>AmmoPerShot`/`<Weapon>AmmoPerShotLevel2` (keyed by weapon) and `<Weapon>AmmoWimpy`/`<Weapon>AmmoHefty` (keyed by ammo type) could be `constexpr` tables, as `CLAUDE.md` asks for tables.
  This is a redesign, not a cleanup, and must respect DEHACKED: a patch writes into the runtime tables (`weaponinfo` via `Weapon N` / `Ammo per shot`, `mobjinfo` via `Thing N` / `Hit points`), while a constant used directly in code is never patched.
  Upstream reads some values from the table and some from the constant (Heretic's fire functions in `p_pspr.cpp` subtract the constant, while `Heretic_P_CheckAmmo` reads `ammopershot` from `wpnlev1info`/`wpnlev2info`), so merging the two changes behaviour under patches.

- **The game is built with `-ffast-math` (`dsda_target_enable_fast_math`), so turning a floating-point macro into a function can change results.**
  Fast math lets the compiler regroup floating-point arithmetic and fold constants; a macro shows all of its constants to the call site at once, a function body is optimised on its own first.
  A first `DegreesToRadians` that copied the macro folded `360 * pi / 180` one unit in the last place differently in `SkyVertex`; only the data comparison showed it (the code was the same). The final functions multiply once by a factor computed at compile time, exact at 360 and 180 degrees (asserted at compile time), and are described in `Compatibility.md`.
  Compare the constant sections too whenever a float macro becomes a function.

## C arrays

For later; `CLAUDE.md` already asks for `std::array` and `std::inplace_vector`.
A rough scan (2026-12-14) finds about 980 C array declarations: ~440 at file level, ~420 nested (struct fields and locals), 118 `extern` declarations; ~290 of them are `char`/`byte` buffers. Most are in `m_menu.cpp` (111), `d_deh.cpp` (58) and `wi_stuff.cpp` (33).
Take a proper inventory first (see "Approach notes"); the kinds need different handling:
- **Fields of structs the savegame copies byte for byte** (`player_t`, `mobj_t`, the thinkers): `std::array` has the same layout in practice; pin each with a `static_assert` on the struct's size.
- **`extern T x[];` without a size:** the declaration must carry the size.
- **A fixed array plus a "used" count** (e.g. `BossSpots` + `BossSpotCount` in `p_enemy.cpp`, `MaceSpots` + `MaceSpotCount` in `p_pspr.cpp`): `std::inplace_vector`.
- **Arrays indexed by an enum:** `EnumArray` (`cpp/Util.hpp`); tables that still need C designators are listed below.
- **Array parameters:** `std::span` (see "Buffers as `std::span`").
- **`char` buffers:** part of the string work - `std::string`, or `std::array<char, N>` where a C API writes into it.
- **Reads outside the array on purpose** (`finecosine = finesine + 2048`, vanilla's out-of-bounds reads that `G_CheckSpot` emulates): keep plain indexing there, never `.at()`, and keep the same memory layout.
Prove each batch with the stripped-object comparison; an inlined `std::array` index should compile to the same code.

## Build with MSVC

Not tried yet; there is no MSVC here. Clang and GCC both find the game's code standard (`-Wpedantic` is clean on both).
What only a real MSVC build can show: C++26 features MSVC has not implemented yet, headers it lacks, and its own warnings.

## Remove undefined behavior

UBSan has been run before, and only enough UB was fixed to make the test demos sync (see the signed-overflow entry in `Compatibility.md`).
Other instances of the same kinds remain throughout the code and should be removed.

## Code no test demo reaches

Make sure our tests get a demo for each of these:
- **The Doom 1.2 sight check** (`P_CheckSight_12` and `P_SightPathTraverse`, `p_sight.cpp`): needs a demo recorded with Doom 1.2 (`CompLevel::Doom12`).
- **3D explosions and their vertical push** (`PIT_RadiusAttack`, `p_map.cpp`): needs a demo on a map whose `UMAPINFO` sets `DSDADoom_ExplodeIn3D` and `DSDADoom_VerticalExplosionThrust`, where an explosion hits something.

## Bugs found while documenting the file formats

Found while writing `docs/files` (2026-12-17), by reading the code; none is fixed yet.
When one is fixed, find out what the faulty code overwrites or reads today, decide whether demos or savegames depend on it (and so whether it must be emulated), and record the change in `Compatibility.md`.

Confirmed (read in the code, and present in upstream at the merge base `08d0369c3`):
- **`VerifySequencePtr` (`hexen/sn_sonix.cpp`)**: the SNDSEQ compile buffer is `SoundSequenceTemporaryBufferSize` (1024) **bytes**, 256 `int`s, but the check compares the pointer distance in **`int`s** with 1024, so a sound sequence script of more than 256 entries writes past the heap buffer; `stopsound` and `end` are not checked at all.
- **`M_CheckWritableDir` (`m_misc.cpp`)**: allocates `len + 1` bytes, copies the directory name and appends `"/"`, one byte past the buffer when the name has no trailing slash; it also leaks the previous buffer.
- **`G_WriteDemoTiccmd` (`g_game.cpp`)**: `buf[10]` holds a Heretic or Hexen command of 6 bytes (7 with long tics, which a continued long-tics Heretic demo would use; to verify), and `dsda_WriteExCmd` can add 5 (actions, save slot, load slot, two look bytes): 11 or 12 bytes on the stack.
- **`EV_SilentLineTeleport` (`p_telept.cpp`)**: uses its line without a check, but the special can run without one, and the game then crashes (tested; see `Compatibility.md`). Return 0 when there is no line.
  Then look deeper for other crashes of this kind:
  - Run every special of `P_ExecuteZDoomLineSpecial` (`p_spec.cpp`), and of Hexen's `P_ExecuteHexenLineSpecial`, without a line. Only a quick read was done; it found one more place, the error message of `P_SpawnDonut` (`p_floor.cpp`).
  - Do the same without a thing: `p_inter.cpp` runs an artifact's special with neither a line nor a thing.
  - Try arguments a map author can get wrong, now that `DSDADoom_SpecialAction` in `UMAPINFO` takes any action with any arguments, in every map format (polyobject specials on a Doom-format map, for example).
- **`dsda_EvaluateDemoStartPoint` (`dsda/demo.cpp`)**: for a DSDA demo recorded from a key frame, the key frame is stored as a 4-byte length followed by its data, but `key_frame.buffer` is set to the position of the length instead of the data, so `dsda_RestoreKeyFrame` reads the length as the first 4 bytes of the key frame. Read from the code only (same in upstream): verify by recording and playing back such a demo before treating it as a fault.
- **`DemoEx_GetFeatures` (`dsda/exdemo.cpp`)**: since upstream widened the feature bitmap to 128 bits (#613), a footer with the older 16-digit bitmap is read into the wrong feature slots (its slot 0 becomes slot 8); the signature check is not affected.

- **`dsda_FileExtension` (`dsda/utility.cpp`)**, to explore: it scans back to the last `.` in the whole path, not only in the file name, so a `-file` name without an extension but with a `.` in a directory (`../wads/scythe`, `./scythe`, `my.maps/scythe`) is taken to have the "extension" `/wads/scythe`; `dsda_Loadfiles` (`d_main.cpp`, its only caller) then skips the `.wad`/`.lmp`/`.zip`/`.deh`/`.bex` search and stops with `File type "/wads/scythe" is not supported`. Explore: which names are affected (relative paths, dotted directories, Windows `\` separators, hidden files such as `.scythe`, names with several dots), how upstream behaves, and whether other code (`dsda_HasFileExt`, `AddDefaultExtension`, `ExtractFileBase`) has the same assumption; then fix it to look only at the last path component.

- **Floating point in the game state, to audit** (see the rule in `CLAUDE.md`): a first search of `p_*.cpp`, `g_game.cpp` and `dsda/aim.cpp` found float only in the view, the renderer, input and tools, but `d_deh.cpp`, `dsda/udmf.cpp`, `umapinfo.cpp`, `hexen/po_man.cpp` and the rest of the game code were not searched. List every float or double that can reach the game state, and replace it with integer or fixed-point code (with demo proof).

Candidates, not yet verified (one line each; see the "Quirks" sections of the pages in `docs/files` for details):
- WAD loading (`w_wad.cpp`, `wadtbl.cpp`, `dsda/zipfile.cpp`): `lumpinfo_t::name` is `char[9]`, filled with `strncpy(..., 8)` into memory that is not zeroed, so `name[8]` is never set and 8-character names are read as C strings past their end (`W_LumpName`, `sc_man.cpp`, `r_patch.cpp`, `dsda_CreateWadStats`); the markers added by `W_CoalesceMarkedResource` leave `source`, `flags` and `position` uninitialised; no checks of `numlumps`, `infotableofs` or a lump lying inside the file (with `w_mmap.cpp` the pointer leaves the mapping); `W_LumpLength` does not reject -1; `ExtractFileBase` calls `toupper` on a plain `char`; `ReadPWADTable` uses unaligned `int` reads, swaps only the header, overflows on `filepos + size` and accepts negative sizes; zip temporary directories can leak (`dsda_UnzipFile` and `dsda_ReadUnzippedFile` share `temp_dirs`); `WadSource::Lmp` is never assigned, so the `Demos` namespace is always empty; `dsda_HasFileExt` needs a character before the extension (a file named `.wad` is a single lump).
- Maps (`p_setup.cpp`, `dsda/udmf.cpp`, `hexen/p_acs.cpp`): `udmf_namespace` is never reset between maps; lump -1 reaches the loaders (UDMF `hexen` namespace without `BEHAVIOR`, UDMF `ZNODES` with `XNOD`/`ZNOD`); Hexen maps take the lump at marker + 11 as `BEHAVIOR` unchecked; the ACS header and script count are not validated, and a count of 0 keeps the previous map's strings; missing range checks for linedef vertices, ZDoom/GL seg vertices, node children, subsector seg ranges and UDMF sidedef sectors; `CheckZNodesOverflow` can wrap; a `BLOCKMAP` that fails `P_VerifyBlockMap` is still used; `R_PointInSubsector` does not handle child -1; `P_RemoveSlimeTrails` stops at the first seg without a line; THINGS `options` bit 15 sign-extends into the skill bits; `dsda_GetLevelCheckSum` hashes binary lump positions for UDMF maps; a GL miniseg first in its subsector gets no sector; `dsda_HexenMapLumpName` and `dsda_UMapLumpName` always return false; `P_CreateBlockMap`'s `horiz` branch can never run, and `dy * (x - x1)` can overflow on very large maps; the UDMF `Scanner` and `dsda_StringToFixed` read number literals differently (`010`, `0x10`, `.5`, `1.5e3`).
- Graphics (`r_data.cpp`, `r_patch.cpp`, `v_video.cpp`, `dsda/endoom.cpp`): texture and patch data are not bounds-checked (`R_InitTextures`, patch posts, `V_GetPatchColor`, `dsda_CalculateFontBounds`, which can divide by zero); `R_SetupFrame` tests `cm > numcolormaps` instead of `>=`; Hexen fade tables do not rebuild `c_zlight`/`c_scalelight`; Hexen-format scrolling flats read past a 4096-byte flat; no size checks on `TRANMAP`, `PLAYPAL`, colormaps, `trantbl`, and lump -1 reaches `V_DrawRawScreenSection` and the `GAMMATBL` readers; only 3 of Hexen's 21 translation tables are reachable; `cp437_to_utf8[0x9A]` has a stray `\t`; `c > HU_FONTSIZE` should be `>=` (`hu_lib.cpp`, `wi_stuff.cpp`, `f_finale.cpp`); `dsda_InitFont` never sets the last `hu_font2` slot; Raven font indexing is not clamped and the `FBULA0` lookup is unchecked; an `ENDBOOM` of the wrong size hides a valid `ENDOOM`; Hexen `R_ColormapNumForName` subtracts a `firstcolormaplump` of -1; zero textures divides by zero; `DOUBLESKY` and the Hexen sky scroll offsets are never read; `menu_scrollbar` is missing from the engine WAD's `DSDATC`.
- Text lumps and files: `dsda_SplitString` sizes its array by `\n` but also splits on `\r` (a CR-only `DSDACR`, `DSDATC`, `DSDAHUD`, `DSDAPREF` or `stats.txt` overflows it); `sc_man` `SC_GetString` reads one byte past the lump; DEHACKED: `deh_GetData` writes `buffer[-1]` for a line starting with `=`, `deh_procText` copies into 2048 bytes unchecked, out-of-range `Ammo`/`Weapon`/`Thing` numbers still write (`mobjinfo[-1]`), `[CODEPTR]` reads keys with an unlimited `%s`; Hexen `MAPINFO` `map 99` writes past `MapInfo`; `ANIMDEFS` `rand` can take a remainder by zero; `ANIMATED`/`SWITCHES` are not checked against the lump length; `DSDAHUD` reads its variant word with `%s` into `char[5]`; a NUL byte makes the `OPTIONS` parser loop forever; `COMPLVL` is not recognised with a trailing newline; DEH `IDKFA Armor` and `IDKFA Armor Class` are never read; a blank-only line inside a `DSDAHUD` definition stops the game and `doomex` is accepted as `doom ex`; a texture name starting with `-` in `ANIMATED`/`SWITCHES` becomes texture 0 instead of an error; Heretic and Hexen DEH patches never build the sound and music name lists, so a `[SOUNDS]`/`[MUSIC]` line or a short `Text` block matching such a name reads a null pointer; `comp_infcheat` and `mapInfo_t::songLump` are never read; a quoted script token over 255 characters loses one character.
- Sound (`hexen/sn_sonix.cpp`, `mus2mid.cpp`, `s_sound.cpp`): `delayrand` compiles to 3 `int`s but the runtime skips 2, and `min == max` divides by zero; restoring several sound sequences from a savegame puts all saved data on the first; `SN_StartSequence` leaves `currentSoundID` uninitialised; `mus2mid` keeps static state between songs; a `SNDCURVE` under 10 bytes divides by zero; the 16-bit mixer reads 2 bytes past the converted sample; MIDI program numbers of 128 or more read past the instrument table; the engine WAD's DMX sounds have no padding, so their first and last 16 samples are never played; Heretic E6M7 formats a null music name.
- Demos and ghosts (`g_game.cpp`, `dsda/demo.cpp`, `dsda/exdemo.cpp`, `dsda/ghost.cpp`): `dsda_ReadDSDADemoHeader` reads the offset and tic count even for format version 0; `DemoEx_GetFeatures` overruns its 33-byte buffer with a bitmap of more than 32 hex digits; `G_BeginRecording` has an unreachable complevel 7 case and writes a long-tics header over 4-byte commands at complevel 6; `dsda_DemoMarkerPosition` and `PartitionDemo` can read past the end of the file; ghosts read from one file share a `FILE*` that the first to reach the end closes; a demo footer cannot switch the game to Heretic or Hexen (the game is chosen before the footer is read); the demo header's console player and Hexen class bytes are used unchecked; recording past `-99999` overwrites the last name; footers of the first DemoEx version (`PARAMS` lump) give no files or options; at complevel 6 with long tics `G_ReadOneTick` always gives a side move of 0; if tic 0 is paused the ghost frame count is never written; once a ZDoom-style level has been loaded, a later new game gets complevel 21 even over `-complevel`.
- Savegames, key frames, config (`g_game.cpp`, `p_saveg.cpp`, `hexen/sv_save.cpp`, `m_menu.cpp`, `m_misc.cpp`): no length checks when loading, so a truncated savegame is read past its buffer; `P_ArchiveAmbientSound` and thing references write pointer-sized fields; Hexen map archives store up to 1023 bytes of stale heap; `M_AutoSaveSlot` reads and writes `slots[]` out of bounds; `M_ReadSaveStrings` reads 7 slots per page where Heretic and Hexen have 5; `M_LoadDefaults` leaks and drops the last character of every string value; key frames store `playback_p`, a raw pointer; a DEH `SAVEGAMENAME` without the word "savegame" hides saves from the autosave slot scan; `mus_opl_gain` is never read; `ansi_endoom` 0 and 1 behave the same; the `map_grid_size` menu label promises a "-1 for auto" that is read as the default 128; `map_things_appearance` changes meaning with SDL2_image; `KeyCode::Mouse1`...`Mouse3` are never produced; `map_trail_size` 0 with `map_trail` on divides by zero (`AM_updatePlayerTrail`); recording at complevel 10, 12 or 18 to 20 stops the game (`G_BeginRecording` has no case for them; 18 to 20 also have no name), check whether upstream means it; a trigger dead zone of 0 reads the trigger as pressed at rest (`dsda_AxisValue`); `dsda_command_history_size` is 0 in strict mode, below its range of 1 to 20; the status bar colours health with `<` the thresholds where the HUD components use `<=`; `map_lines_overlay_trans` applies only with `automap_overlay` 1; the zero tests in `AccelerateMouse` and `AccelerateAnalog` can never be true; `input_novert` changes `movement_vertmouse` for the session without saving it.
- Output files and the console (`e6y.cpp`, `dsda/split_tracker.cpp`, `i_capture.cpp`, `dsda/console.cpp`, `d_deh.cpp`): `e6y_WriteStats` builds a `%0s` format in single player; `dsda_WriteSplits` leaks and can run past its buffer; `parsecommand` can move past its buffer; `ProcessDehFile` returns without closing the DEH log; `M_ScreenShot` never stops looking for a free name after 9999; console scripts and commands read uninitialised buffers on blank lines or missing arguments, and a nested `script.run` breaks the outer script.

## C file IO to C++ streams

13 source files still use C's `FILE*` (`M_OpenFile`/`fopen`, `fprintf`, `fclose`).
Replace them with `std::ofstream` / `std::ifstream`, which close themselves (RAII), and format the text with `std::format` instead of `printf`-style strings.

The written files must not change:
- keep each file's mode: `"wb"` becomes `std::ios::binary` (e.g. `levelstat.txt` writes `\r\n` on every platform), `"w"` stays text;
- print flags as `{:d}`, because `std::format` writes a `bool` as `true`/`false`;
- `M_OpenFile` converts the UTF-8 name to wide on Windows; open streams from a `std::filesystem::path` built with `std::u8string` so non-ASCII paths keep working.

## `dsda_StringConfig` storage and return type

`dsda_StringConfig` still returns `const char*`.
The value is a `char*` in the `dsda_config_value_t` union, managed by hand (`Z_Strdup`/`Z_Free`) and replaced by `dsda_UpdateStringConfig` and `dsda_HackStringConfig`.
Most of its 22 callers need a zero-terminated string: `sscanf` (resolutions in `SDL/i_video.cpp`), `strcasecmp` (`MUSIC/portmidiplayer.cpp`, `SDL/i_sound.cpp`), `strncpy`/`M_CopyText`/`Z_Strdup` (menu, console), `M_remove`/`M_CheckWritableDir`, `parsecommand` (capture), and the FluidSynth, PortMidi and SDL settings; several keep the pointer in a `const char*` global.

Plan: store the value as a `std::string` (replacing the union), return a `std::string_view` that is valid until that config is updated, and convert the callers step by step.
Where a C API needs a zero-terminated string, the caller makes a `std::string` from the view; these are read at startup or when a setting changes, so the copies are cheap.

## Buffers as `std::span`

Functions that take a buffer as a pointer plus a separate length should take one `std::span` (or `std::string_view` for text), so the two cannot disagree and callers pass what they hold.
- **Read-only data** (`std::span<const std::byte>` or `std::span<const unsigned char>`): `dsda_ParseUDMF` (`dsda/udmf.hpp`), `ParseUMapInfo` (`umapinfo.hpp`), `G_StartDemoPlayback`, `G_ReadDemoHeaderEx` (`g_game.hpp`), `dsda_AttachPlaybackStream` (`dsda/playback.hpp`), `dsda_WriteToDemo`, `dsda_WriteQueueToDemo`, `dsda_WriteTicToDemo`, `dsda_DemoMarkerPosition` (`dsda/demo.hpp`), `I_RegisterSong` (`i_sound.hpp`), `ReadPWADTable` (`wadtbl.hpp`).
  Most callers pass `W_LumpByNum(lump)` with `W_LumpLength(lump)`; a helper returning a lump as a span would cover them.
- **Text**: `Scanner(const char* data, int length = -1)` (`-1` means "measure it") and the DEHACKED key lookups `dsda_GetDehSFXIndex`, `dsda_GetDehMusicIndex` take `std::string_view`.
- **Output buffers** (`std::span<char>`, written with `FormatTo` from `cpp/Util.hpp`): the HUD components' `(char* str, size_t max_size)` (`dsda/hud_components/*.hpp`) and `M_getcwd`.
- **The menu's choice lists** (`std::span<const char* const>`): `setup_menu_t::selectstrings` is a `nullptr`-terminated `const char**`, read until the `nullptr` in `M_IndexInChoices`, the choice stepping and the `~` skipping (`m_menu.cpp`). With spans the 10 `*_list` arrays lose their terminator, and `fake_contrast_list` becomes an `EnumArray<const char*, FakeContrastMode>` (give the enum a `Count`), replacing its `static_assert` on the enum's values. The menu is not covered by the demo tests.

`memio.hpp` mirrors C's `fread`/`fwrite` on purpose and stays as it is.
Mind the length types: several take `int`, the span's size is `size_t`.

## Enums still written as `#define`

Groups of `#define`s that are really an enum or a set of flags, to become `enum struct`s (see the enum rules in `CLAUDE.md`).
Convert a few groups per batch, then build and run the spec suite.

Left, both blocked:
- **Flags:** `RDC_` (`r_draw.cpp`: only used in `#if` inside `r_drawcolumn.inl`/`r_drawflush.inl`, which `r_draw.cpp` includes once per pipeline - it needs those files turned into templates with `if constexpr`, not just an enum, and the demo tests do not check the renderer).
- **Plain enumeration:** `PRB_MB_` (`e6y.hpp`; really a packed Windows `MessageBox` type - a button set plus `DEFBUTTON` bits - and only `PRB_MB_OK` is used). The `PRB_ID*` return codes next to it are never read by a caller, and `I_MessageBox` only does something on Windows, so a change there cannot be checked by a Linux build.

The scans looked for groups of 2 or more adjacent numeric `#define`s with a shared prefix; groups that turned out to be plain constants (sizes, coordinates, ids) belong to the next section.

## Remaining `#define`s

Go through all `#define`s and convert each one to either a variable or a function.
A `#define` that only names a value (a size, a speed, a coordinate, like the `TALLY_` or `KORAX_` constants) becomes a `constexpr` variable.
A function-like `#define` becomes an `inline` (or `constexpr`) function.
Sentinel values that share an `int` with real indices stay integers, e.g. `MOBJ_NULL`/`MOBJ_XX_PLAYER` (`hexen/sv_save.cpp`, written into the savegame's mobj references) and `LumpNotFound` (`w_wad.hpp`).
Only what really has to be a macro (e.g. build configuration tested in `#if`, or text pasting) stays one.

471 `#define`s are left (2026-12-19), many of them build switches and other macros that must stay.

Method: add the new constant beside the old macro with a temporary `static_assert(std::is_same_v<decltype(OLD), std::remove_cv_t<decltype(New)>> && OLD == New)`, build, then switch the uses and delete both; the layout constants have no test coverage, so this is the proof that nothing changed.
The assert cannot see precedence: a body without outer parentheses (e.g. `KORAX_BOLT_HEIGHT 48*FRACUNIT`) can bind differently as a variable, so read every use of such a macro.
Compare the disassembly (`objdump -dr`) of the changed objects too; it covers only code, so for a constant used in a static table initializer also compare the data (e.g. `objdump -s -j .data -j .rodata`).

Open points from earlier batches:
- **Hexen sector specials** have no names of their own: `hexen/p_anim.cpp` names 198-200 (`LightningSpecial`, `LightningSpecial2`, `SkyChangeSpecial`), while `P_PlayerInSpecialSector` (`p_spec.cpp`, its switch on `sector->special`) lists the same numbers as bare `case 198:`, `case 199:`, `case 200:` (the other `case 198`-`200` in `p_spec.cpp` are line specials, a different set) One shared set of names (or an enum, if the field allows it) would cover both.
- **`CHECK_WEAPON_CODEPOINTER`** (`p_pspr.cpp`, 30 uses) contains a `return;`, so it becomes a function only together with an `if(...) return;` at each use.
- **`M_PI` in `MUSIC/opl3.cpp`** (`OPL_SIN`, inside `#if OPL_ENABLE_STEREOEXT`, which is off): the vendored Nuked OPL3 code still defines `_USE_MATH_DEFINES` and takes `M_PI` from `<math.h>`; switch it to `std::numbers::pi` (a `double` use) like the rest of the code, and drop the `_USE_MATH_DEFINES` block. The block is compiled out, so build it once with `OPL_ENABLE_STEREOEXT` set to check it.
- **`KeyboardNavigation`** (-1, `m_menu.cpp`) is a sentinel in `menu_mouse_setup_scroll`, which otherwise holds a scroll position: a candidate for `std::optional<int32_t>`.
- **The `*_template` copies** of the setup entries (`m_menu.cpp`) could use the `constexpr` entries (`SetupTitle(...)`, ...) directly.
- **The Heretic and Hexen texts** (`heretic/dstrings.hpp`, `p_inter.cpp`, `doomdef.hpp`) stay `const char*` until the functions they are passed to take `std::string_view`.
- **The Hexen script keywords and names** (`hexen/sn_sonix.cpp`, `hexen/p_anim.cpp`, `dsda/mapinfo/hexen.cpp`) are `static constexpr const char*` for the same reason: `SC_OpenLump` and `SC_Compare` (`sc_man.hpp`) take `const char*`. Making those two take `std::string_view` (a case-insensitive compare, used by every script parser) comes first; `W_GetNumForName` already has a `std::string_view` overload, so switching `DefaultFadeTable` alone would change which overload is called.

## Declarations the warnings do not check

`-Wmissing-variable-declarations` and `-Wmissing-prototypes` (`dsda_target_set_warnings`) only look at the file that defines a global; the build skill's section 4 (an `extern` grep and a GCC LTO build) covers the rest.
- **The menu pages' forward declarations** in `m_menu.cpp` (`extern setup_menu_t keys_movement_settings[];` and 27 more): the tables refer to each other before their definitions, and C++ cannot forward-declare a `static` variable (an unnamed namespace could).

## Review keypad digits in typed input

Keypad keys are `0x100 +` their character (`KeyCode::Keypad1` is `0x100 + '1'`), and three places treat them differently, all kept exactly as upstream for now:
- **Cheats** (`M_FindCheats`, `m_cheat.cpp`): the key is truncated to a `char`, so keypad digits type digits (`idclev` on the keypad works).
- **Numeric setup entry** (`M_SetupCommonSelectResponder`, `m_menu.cpp`): only the low byte is tested with `isdigit` and stored, so keypad digits are accepted. The keypad minus is not, because the `'-'` test compares the whole code.
- **Weapon-number entry** (`M_WeaponResponder`, `m_menu.cpp`): the whole code minus `'0'` must be 1 to 9, so keypad digits are rejected.

Decide whether the inconsistency is a bug. If it is, fix it (probably one helper that maps keypad digits and minus to their characters) and log the change in `Compatibility.md`.

## Old PKZIP compression methods in zip loading

The game unpacks zips given to `-file` through libzip (`dsda_UnzipFile` in `dsda/zipfile.cpp`), and libzip reads neither of two methods that 1990s zips still use:
- **"Shrink" (method 1):** LZW with codes growing from 9 to 13 bits and a "partial clear" that frees the entries nothing else extends. 54 files in the idgames mirror and the Compet-N archive use it, 10 of them WADs.
- **"Implode" (method 6):** a 4 or 8 KB sliding window with Shannon-Fano coded literals, lengths and distances. 782 files use it, WADs and demos among them.

Such a zip cannot be loaded today: `-file levels/doom/p-r/pggm.zip` stops with `dsda_WriteZippedFilesToDest: Failed to open zipped file PGGM.WAD.`
The game should decode both itself for the members libzip reports as unsupported (`zip_compression_method_supported`).
`spec/support/pkzip.py` is a working reference: it decodes all 836 of those files with matching CRC-32s, the two shrunk WADs `JACKINBX.WAD` and `PGGM.WAD` byte for byte as Info-ZIP's `unzip` does.
The trap it documents: a shrink entry is only (the code it extends, one byte) and its string must be rebuilt from that chain when used, because a partial clear can free a code that later entries still extend.
The spec suite's archive test has the same gap (it reads demos through libzip too) and skips those demos for now.

Approach - keep libzip for the container and decode only these members ourselves:
1. Ask libzip whether it can unpack a member: `zip_compression_method_supported(method, 0)`.
2. If not, open it with `zip_fopen_index(..., ZIP_FL_COMPRESSED)`, which hands over the raw compressed bytes.
3. Unshrink or explode them, then compare the result with the CRC-32 from `zip_stat`; a mismatch is an error, never silently wrong data.

Why not the alternatives:
- **Adding the methods to libzip:** it has no public API to register decompressors, so it would mean a fork (breaking the system and vcpkg packages we build against) or an upstream contribution we cannot count on.
- **Another library:** libarchive recognises methods 1 and 6 but does not decompress them, and neither does minizip-ng; 7-Zip does, but it is a large LGPL C++ codebase, not a library.

The decoders: a C++ port of `spec/support/pkzip.py` (about 250 lines), taking a `std::span` of bytes and returning `std::expected<std::vector<std::byte>, ...>` - corrupt data is an expected outcome here, not an exceptional one.
Hans Wennborg's write-up (https://www.hanshq.net/zip2.html) and its C code, hwzip, are a good second reference and also cover "Reduce" (methods 2-5), which neither archive uses; check hwzip's license before copying any of it.

Build it as one component that both the game (`dsda/zipfile.cpp`) and the spec suite (`ArchiveTest`) use, so one implementation closes both gaps.
Test it with spec unit tests that decode known files and compare CRC-32s - the two shrunk WADs above and all four implode variants (4 or 8 KB window, with or without a literal tree) - skipped when the idgames mirror is absent; the archive test then replays the demos it skips today.

## Explain archive-listed vs measured times

In `spec/support/archive/*.json`, the time upstream `measured` differs from the listed `time` for 985 Compet-N and 1500 SDA demos (433 and 1151 of them measured `00:00`, i.e. no level finished).
The suite compares against `measured`, so nothing fails, but the differences are unexplained.
Sort them into causes - a wrong PWAD version, a demo that does not finish a level on purpose or desyncs, a zip whose one listed time covers several demos (e.g. SDA's `0-a/10lvls.zip`), a different way of counting time (e.g. Compet-N's `doom/built/ep2-0428.zip`: listed 4:28, measured 5:02) - and record the cause per demo, so the real desyncs stand out.

## `fixed_t` and `angle_t` as real types

For later; the highest priority of this section and the two after it.

`fixed_t` is `typedef int` (`m_fixed.hpp`) and is used as a plain integer everywhere: about 1,575 `fixed_t`, 2,455 `FRACUNIT` (2,060 of them `n * FRACUNIT`), 420 `FRACBITS` (`>>`/`<<`), 530 `FixedMul` and 110 `FixedDiv`, across ~110 files.
A 4-byte trivially copyable struct with `constexpr` inline operators keeps the layout (savegames copy `mobj_t`/`player_t` byte for byte; pin it with `static_assert` on size and alignment) and should compile to the same code (check hot functions with a disassembly diff and a timedemo).
Gains: `fixed * fixed` stops compiling (it must go through `FixedMul`), and add/subtract can wrap through `uint32_t` as vanilla did, removing a class of signed-overflow UB.
Hard parts: every int <-> fixed crossing needs a named conversion (`FromInt`/`ToInt`, plus a raw accessor for bit tricks such as FixedDiv's `(a ^ b) >> 31`, the trig tables and DEHACKED writing raw values into `radius`); the `info.cpp` tables (thousands of `20*FRACUNIT`) need a `constexpr` constructor to stay constant data; float conversions (UDMF, OpenGL); and field types such as `mobj_t::x` are shared by the whole program, so it cannot be converted one module at a time.
Path: first, while it is still an `int`, replace `* FRACUNIT` / `>> FRACBITS` with named functions (mechanical, behaviour-preserving, demo-checked); then switch the typedef to the struct and let the compiler list the remaining mixing. `ufixed_t` goes along.

`angle_t` (`unsigned`, ~360 uses plus the `Angle*` constants, `tables.hpp`) is the same kind of type at a smaller scale: a binary angle that wraps on purpose, turned into a trig-table index with `>> AngleToFineShift`, and often cast to `int` for signed comparisons. Do it after `fixed_t`.
`ticcmd_t::angleturn` is a second angle unit: a signed 16-bit turn per tic (part of the demo and network format, so it stays 16 bits), applied as `cmd->angleturn << 16` (four places in `p_user.cpp`). Name that conversion in one function (e.g. `AngleFromTurn`) when `angle_t` becomes a type; `QuickReverse` (`g_game.cpp`, 180 degrees as -32768) belongs beside it.

## Other plain-int types

For later.

- **`dboolean`** (`int` used as a bool, ~1,820 uses): switching to `bool` changes the size of fields in structs the savegame copies byte for byte (`player_t` has 8, `mobj_t` 9), and some `dboolean`s hold values other than 0/1. Needs a field-by-field review.
- **`byte`** -> `uint8_t` (`lighttable_t` too): a plain rename.
- **`long` fields** in `state_t` (`frame`, `tics`, `misc1`, `misc2`, `info.hpp`): 64-bit on Linux, 32-bit with MSVC, so their range differs between platforms; give them a fixed-width type (DEHACKED writes them, and `FrameNumber`/`IsFullBright` take either type).
- **The `signed`/`unsigned` keywords** (~800 lines, 2026-12-16: `unsigned int` variables, `signed char` fields, casts such as `(signed short)` in `g_game.cpp`): replace with the fixed-width type that is the same type (`int8_t`, `int16_t`, `uint32_t`, ...), so nothing changes but the spelling; `angle_t` itself goes with "`fixed_t` and `angle_t` as real types".
- **Indices without their own type today**: tic counts (`gametic`, `leveltime`), lump numbers (`int` with the `LumpNotFound` sentinel), sector/line/side indices, trig-table indices made from `angle_t`. All `int`, so mixing them compiles; distinct types (`Tic`, `LumpId`, `SectorIndex`) would catch it, which matters more once gameplay is a library.

## Split gameplay into a library

For later; this is the final goal stated at the top of this file.

Already there: snapshots - the savegame code (`p_saveg.cpp`) serializes the game state and `dsda/key_frame.cpp` uses it to store/restore in memory for rewind; running without output - the spec suite uses `-fastdemo ... -nosound -nomusic -nodraw` (not yet checked whether a window still opens).

Coupling, counted in the 21 core gameplay files (`p_*.cpp`, `g_game.cpp`):
- `S_*` ~440 calls - sound events, not logic.
- `R_*` ~150 - mostly geometry and data (`R_PointToAngle2` 53, `R_PointInSector`, texture/flat lookups by name), plus interpolation resets.
- `AM_`/`ST_`/`HU_`/`V_`/`M_`/`I_` ~50 - automap, status bar, messages.
- `dsda_*` ~610 - demo, analysis, HUD and config reads; compatibility settings read during gameplay are game state in disguise.
State: ~1,000 `extern` declarations in headers, 211 file-level variables and 51 function-level `static`s in those 21 files (hidden state a snapshot would miss), and the level itself (`sectors`, `lines`, thinkers, `players`, RNG, `gametic`) in globals.

Plausible order:
1. Inventory the globals by owner: game state, presentation, config, tooling.
2. Move the geometry helpers out of the renderer (`R_PointToAngle2`, `R_PointInSector`).
3. Turn presentation calls into events the game emits and the front end handles (sounds, HUD messages, interpolation resets, automap marks).
4. Gather game state into one world object (start with one global instance); snapshots then follow from it.
5. Read config into that state at level start instead of during gameplay.
6. Split the build: a gameplay library (game, WAD data, demos) and an executable (SDL, OpenGL, sound, menu, HUD).
7. Make the spec suite the first headless client of the library.
Demo sync and savegame compatibility constrain every step; `fixed_t`/`angle_t` as real types would make the library's interface much clearer.

## G_CheckSpot respawn fog: vanilla or fixed, by flag

For later.
`G_CheckSpot` (`g_game.cpp`, Doom only, multiplayer starts and respawns) places the teleport fog 20 units in front of the spot, in the direction it faces: `an = (Angle45 * (angle / 45)) >> AngleToFineShift`, unsigned.
- **Vanilla**: the product wraps, so spots facing 180 degrees or more give -4096...-1024, and vanilla reads `finecosine`/`finesine` before their start (into `finetangent`), placing the fog at a wrong offset.
- **Now**: wraps as vanilla for every build (see `Compatibility.md`); complevels up to Final Doom and PrBoom 4 emulate vanilla's reads in a `switch`, newer complevels read the tables with the unsigned index, i.e. the correct direction.
- **Fixed**: the correct direction for every spot.
The choice is already tied to the complevel; a flag would make it independent of it. Constraint: the MBF compatibility vector (`CompOption`, stored in demo headers) is full - 32 of 32 slots (`MbfCompTotal`) - so a new option needs another home (a dsda option or a complevel rule), and demos must keep reproducing.
The fog is a visual effect (it spawns the same way, only its position differs), so this does not affect demo sync; check that before relying on it.

## Polyobject speeds: vanilla or fixed, by flag

For later.
Rotating polyobjects and swing doors (`EV_RotateZDoomPoly`, `EV_OpenZDoomPolyDoor` in `hexen/po_man.cpp`) compute their speed as `SignedAngle(speed * direction * (Angle90 / 64)) >> 3`.
- **Vanilla** (and now every build, see `Compatibility.md`): wraps for `speed` >= 128 - only the low byte counts, read as signed, so 128 turns the same way in both directions, 200 acts as -56 and 256 as 0. Speeds above 127 are broken.
- **Fixed**: linear, `speed * direction * 2^21` computed without overflow (e.g. in `int64_t`, or limited so it cannot wrap), so any speed works as a mapper expects.
Where to switch: Hexen has no compatibility options at all and its demos need vanilla; the speed comes from Hexen-format maps (a byte, 0...255) and from ZDoom/UDMF maps (any value). The map format (`dsda/map_format.cpp`, `map_format_t`) may be a better switch than a flag: vanilla for Hexen, fixed for ZDoom/UDMF - check what ZDoom itself does first. Otherwise a dsda option, since the MBF compatibility vector is full (see above).
Log the change in `Compatibility.md`; it changes gameplay (polyobject timing) for affected maps.

## Player starts outside the 8 slots: skipped or in slot 0, by flag

For later.
A Hexen or UDMF player start names a slot (`arg1`) of `playerstarts`, which has 8. HEXDD's `MAP36` has starts of players 2 to 8 with slot 99 (`P_TrySpawnPlayer`, `p_mobj.cpp`).
- **Now**: not stored, so slot 0 holds the same as in 0.30.0 (see `Compatibility.md`).
- **Slot 0**: stored in slot 0, so players 2 to 8 have a start there in co-op. That is how older versions with upstream's PR 982 behave; only development builds between 2026-09-15 and 2026-09-28 (and ours of that time) had it, no release.
A compatibility flag should bring the slot 0 behaviour back. Decide with it what happens when both a normal start and one outside the slots want slot 0 for the same player (PR 982: the later one wins).

Level exits belong to it: an exit names the slot to arrive at, and in Hexen one outside the 8 arrives at slot 0 now (`G_DoTeleportNewMap`, `g_game.cpp`). Not decided yet whether that shares the flag or gets its own.
An exit and a start that both use 99 match, so a map could mean it. In Hexen the two do not find each other (in Doom and Heretic they do, see `Compatibility.md`); storing the starts by their number instead of in 8 slots would allow any number. `HEXEN.WAD` and `HEXDD.WAD` have no line that exits to a slot above 5.

## Custom skill: savegames and settings

For later. These are upstream's problems too (v0.30.2), described in `Compatibility.md`; here they can be fixed.
- **The custom skill is lost after loading in a new process**: probably one line, a `dsda_RefreshGameSkill()` after `dsda_UnArchiveCustomSkill()` in `dsda_UnArchiveAll` (`dsda/save.cpp`). Not tried yet. The file format stays the same.
- **Nightmare savegames do not move between normal and `-solo-net` games**: `dsda_IsCustomSkillGame` (`dsda/save.cpp`) should ask for the custom skill, not for the last one. This changes what is in a Nightmare savegame from a net game, and upstream's savegames have the same version number.
- **The settings are not saved**: the `dsda_skill_...` options are missing in `cfg_defs` (`m_misc.cpp`), so they are back to the defaults after a restart. Find out first whether upstream means it that way, as for the other game modifiers.

## Remove the `extern "C"` blocks

For later; see the rule in `CLAUDE.md`.
The blocks are left over from the C code and nothing external depends on them: 232 headers still have one, and `umapinfo.cpp` has one around its C API.
They shrink as code moves out (types, enums and helpers go above the block). Once a header needs no C linkage, drop the block and its `#ifdef __cplusplus` guards; the `.cpp` side must change together with its declaration, so every declaration and definition of a function keeps the same linkage.

## Decode generalized linedef specials

For later (found while converting `p_spec.hpp`).
Boom's generalized line specials pack their options into `line->special`: the range tells the category (`GenCrusherBase` 0x2F80 ... `GenFloorBase` 0x6000 ... `GenEnd` 0x8000), and bit fields inside hold the options (`GenFloorSpeedMask` / `GenFloorSpeedShift` and so on). The decoded values already have enums (`GenTriggerType`, `MotionSpeed`, `GenFloorTarget`, ...).
- **A category enum:** `GenSpecialCategory(special)` returning `enum struct { None, Crusher, Stairs, Lift, Locked, Door, Ceiling, Floor }` would replace the three copies of the `>= GenEnd / >= GenFloorBase / ...` chain (`p_spec.cpp` twice, `p_switch.cpp` once). Mind that only `P_CrossCompatibleSpecialLine` checks `mbf21 &&` before the crusher range; `P_ShootCompatibleSpecialLine` and the use code in `p_switch.cpp` do not.
- **Extractor functions** (the `CLAUDE.md` rule for packed fields, as `HexenLineSpacIndex`): one per field returning its enum (`GenTrigger(special)`, `GenFloorSpeed(special)`, ...), or one decoder per category returning a small struct. The masks and shifts then become internal. About 100 use sites in `p_genlin.cpp`, `p_spec.cpp`, `p_switch.cpp` and `dsda/map_format.cpp`; `p_genlin.cpp` subtracts the base first, the others mask the raw special (the same result, because the fields sit below the base bits).
- **Quirk:** the crusher branches in `p_spec.cpp` test `GenStairMonsterMask` where `p_switch.cpp` tests `GenCrusherMonsterMask`; both are 0x0020, so it works, but the decoder should use the crusher one.
- `MaxButtons` (the `buttonlist` size) and `MaxAmbientSfx` are array sizes; see "C arrays".

## Status bar face index

For later (found while converting `st_stuff.cpp`).
The status bar face is an index into the face patches, built from constants: `painLevel * StatusFaceStride + offset`, where the offset is a kind of face (straight 0...2, `StatusTurnOffset`, `StatusOuchOffset`, `StatusEvilGrinOffset`, `StatusRampageOffset`), plus `StatusGodFace` and `StatusDeadFace` after all pain levels.
A typed helper - an `enum struct` for the face kind and `FaceIndex(painLevel, kind)` - would replace the arithmetic at the use sites in `ST_updateFaceWidget` and friends; the index itself stays an `int` (`st_faceindex`, also used for the face patch array).

## Level table page sizes

For later (found while testing the level-table rewrite in a scratch harness).
`M_ResetLevelTable` (`m_menu.cpp`) allocates each level-table page once, sized from `wad_stats.map_count` at that time, and on every later call clears it with `memset` using the size computed from the current `map_count`.
That is safe today only because `map_count` is set once, when the WAD statistics are loaded at startup (`dsda_InitWadStats`); if it ever grew during a session, the `memset` would write past the end of the pages.
When the level table moves to C++ containers (see "C arrays"), size the pages together with what is cleared - e.g. a `std::vector<setup_menu_t>` per page, resized on reset.

## Replace `__attribute__` with standard attributes

The code must build with Clang, GCC and MSVC with as little compiler-specific code as possible (see `CLAUDE.md`).
- **Packed structures:** keep them unpacked in memory and do the packing by hand where files are read and written (field by field, which also handles byte order) - starting with `mapthing_t`, which is packed only because savegames store `mobj_t` as it is. Until then each `#pragma pack` region carries a warning comment, because compilers do not warn about taking the address of a member packed that way.
- **`format(printf, ...)`** on `dsda_StringCatF` / `dsda_StringPrintF` (`dsda/utility.hpp`): goes away with `std::format`, which checks format strings on all three compilers. Until then, `doomdef.hpp` keeps `#define __attribute__(x)` so MSVC ignores it.
- **Functions called through pointers** (`P_PointOnLineSide`, `P_PointOnDivlineSide`, `R_PointOnSide`, `R_PointOnSegSide`, chosen per map format) only have the comment; neither the attribute nor `inline` helps an indirect call.
- **`FixedDiv`** is not `constexpr` because `D_abs` is the C library's `abs`.
- **`C_DECL`** (`__cdecl` on Windows, `doomtype.hpp`) marks seven `qsort` comparators (`gl_main.cpp`, `p_setup.cpp`, `dsda/wad_stats.cpp`); it goes away when they become `std::sort` with lambdas.

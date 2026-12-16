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

## C arrays

For later; `CLAUDE.md` already asks for `std::array` and `std::inplace_vector`.
A rough scan (2026-12-14) finds about 980 C array declarations: ~440 at file level, ~420 nested (struct fields and locals), 118 `extern` declarations; ~290 of them are `char`/`byte` buffers. Most are in `m_menu.cpp` (111), `d_deh.cpp` (58) and `wi_stuff.cpp` (33).
Take a proper inventory first (see "Approach notes"); the kinds need different handling:
- **Fields of structs the savegame copies byte for byte** (`player_t`, `mobj_t`, the thinkers): `std::array` has the same layout in practice; pin each with a `static_assert` on the struct's size.
- **`extern T x[];` without a size:** the declaration must carry the size.
- **A fixed array plus a "used" count** (e.g. `BossSpots` + `BossSpotCount` in `p_enemy.cpp`): `std::inplace_vector`.
- **Arrays indexed by an enum:** `EnumArray` (`cpp/Util.hpp`); tables that still need C designators are listed below.
- **Array parameters:** `std::span` (see "Buffers as `std::span`").
- **`char` buffers:** part of the string work - `std::string`, or `std::array<char, N>` where a C API writes into it.
- **Reads outside the array on purpose** (`finecosine = finesine + 2048`, vanilla's out-of-bounds reads that `G_CheckSpot` emulates): keep plain indexing there, never `.at()`, and keep the same memory layout.
Prove each batch with the stripped-object comparison; an inlined `std::array` index should compile to the same code.

## Tables left on compiler extensions

These still rely on C extensions that Clang accepts in C++: array designators (`[x] = ...`, the last one is `doom_S_sfx`), flexible array members with a static initializer, a zero-size array.
Once the designators are gone, `-Wno-c99-designator` can be dropped from `cmake/DsdaTargetFeatures.cmake`.
They block MSVC (none of them is accepted there), and the designators also GCC (it only supports simple cases).

- **`doom_S_sfx` in `sounds.cpp`.** It would be an `EnumArray<sfxinfo_t, SfxId, SfxId::DoomCount>` (its `[500]`...`[699]` are `SfxId::Fre000`...`Fre199`), but `sfxinfo_t::link` is a raw pointer into the table itself (`dschgun` links to the pistol, and every `doom_disambiguated_sfx` entry links into it), which a constant initializer cannot form.
  Plan: make `link` an `SfxId` (`SfxId::None` = no link) and resolve it in `I_GetSfxLumpNum` (its only reader) through the table passed to `dsda_InitializeSFX`, not through `S_sfx`.
  Once DEHEXTRA grows the sound table, `dsda/sfx.cpp` moves `S_sfx` to a heap copy that DEHACKED edits, while the pointers keep reading the original static table; resolving through `S_sfx` would change which name a link reads.
  At the same time, drop the `typedef struct sfxinfo_struct sfxinfo_t;` and declare it as `struct sfxinfo_t`.
- **Flexible array members, initialized statically** (a GNU extension MSVC does not have; `-Wgnu-flexible-array-initializer`): `dsda_compatibility_t::options[]` in `dsda/compatibility.cpp`, 37 per-WAD tables of a checksum string and a list of `CompOption`s. They could become separate `constexpr` arrays referred to by a `std::span<const CompOption>`.
- **The zero-size array** `bmalpool_s::used[0]` in `z_bmalloc.cpp` (`-Wzero-length-array`): the "struct hack" for a pool allocated with room for its `used` bytes after the header; a runtime layout, so it needs the allocation and its size computed differently (e.g. `used` as a pointer just past the header).

Done (2026-12-16): `main_info`/`fuzz_info` (`gl_shader.cpp`) hold their uniforms in a `DesignatedArray<shader_uniform_t, MAX_UNIFORMS>` filled with `{At(...), ...}` (no more flexible array member or `UNIF`/`UNIF_END` macros; an eleventh uniform does not compile, and the "Too many uniforms" check stays, guarding `shader->indices` if the sizes ever diverge); its `MAX_TEXTURES`/`MAX_UNIFORMS`/`MAX_STACK`/`UNIF_VAL_END` are `constexpr` (`MaxTextures`, `MaxUniforms`, `MaxStack`, `UniformValuesEnd`; objects identical); a scratch harness compared both tables, walked like the old and new loops, and caught a misplaced entry. `components_template` (`dsda/exhud.cpp`) is a `constinit EnumArray` with every field named (standard C++20); the object only changed the table's section alignment (16 for a C array, 8 for the class), the data and relocations are identical. `fake_contrast_list` (`m_menu.cpp`) is a plain list with a `static_assert` on the enum's values, and `toggle_inputs` became a `constexpr std::array` whose four booleans are one `ToggleFlag` set (`AllowedInStrictMode`, `Persist`, `InvertMessage`, `PlaySound`); a scratch harness compared all 12 rows with the old table and the new on/off logic with the old nested conditions (and caught a planted wrong flag).

## Remove undefined behavior

UBSan has been run before, and only enough UB was fixed to make the test demos sync (see the signed-overflow entry in `Compatibility.md`).
Other instances of the same kinds remain throughout the code and should be removed.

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
Done so far: `MTF_*` (now `MapThingFlag`), `UDMF_TF_*` (`UdmfThingFlag`), and `SKILL4`/`SKILL5` (local constants, because `gameskill` is an open index).
Convert a few groups per batch, then build and run the spec suite.

Candidates found by scanning for 3+ adjacent numeric `#define`s with a shared prefix; check each one, some may turn out to be plain constants:
- **Flags (blocked):** `RDC_` (`r_draw.cpp`: only used in `#if` inside `r_drawcolumn.inl`/`r_drawflush.inl`, which `r_draw.cpp` includes once per pipeline - it needs those files turned into templates with `if constexpr`, not just an enum, and the demo tests do not check the renderer).
- **Plain enumerations (blocked):** `PRB_MB_` (`e6y.hpp`; really a packed Windows `MessageBox` type - a button set plus `DEFBUTTON` bits - and only `PRB_MB_OK` is used). The `PRB_ID*` return codes next to it are never read by a caller, and `I_MessageBox` only does something on Windows, so a change there cannot be checked by a Linux build.

The scan misses two-entry groups like the old `SKILL4`/`SKILL5`, so expect a few more.

Found by a later scan that also counts 2-entry groups:
- **Checked, plain constants:** `USE_*_AMMO_*` (`doomdef.hpp`) and `AMMO_*_WIMPY`/`_HEFTY` (`p_mobj.hpp`) are ammo amounts, the rest of `MENU_MOUSE_` (`m_mouse.inl`), `DM_`/`SP_` coordinates (`wi_stuff.cpp`) and `TALLY_` (`hexen/in_lude.cpp`) are layout sizes, `SORCBALL_`/`SORC_DEFENSE_`/`KORAX_` (`p_enemy.cpp`) are speeds, heights, times and TIDs, `STAIR_` (`p_floor.cpp`) and `LUMP_NOT_FOUND` (`w_wad.hpp`) are a sector type, a queue size and a sentinel index, `OPL_` (`MUSIC/opl.hpp`) are OPL register addresses and sizes, and the `ST_` sizes (`st_stuff.cpp`), `GENMIDI_NUM_` (`MUSIC/oplplayer.cpp`), `SS_` (`hexen/sn_sonix.cpp`), `MAX_ACS_` (`hexen/p_acs.hpp`) and `LIGHTNING_SPECIAL`/`LIGHTNING_SPECIAL2` (`hexen/p_anim.cpp`, line specials) are counts and ids; none of them is an enum.

## Remaining `#define`s

Go through all `#define`s and convert each one to either a variable or a function.
A `#define` that only names a value (a size, a speed, a coordinate, like the `TALLY_` or `KORAX_` constants) becomes a `constexpr` variable.
A function-like `#define` becomes an `inline` (or `constexpr`) function.
Sentinel values that share an `int` with real indices stay integers, e.g. `MOBJ_NULL`/`MOBJ_XX_PLAYER` (`hexen/sv_save.cpp`, written into the savegame's mobj references) and `LUMP_NOT_FOUND` (`w_wad.hpp`).
Only what really has to be a macro (e.g. build configuration tested in `#if`, or text pasting) stays one.

Inventory (2026-12-13, approximate, before constexpr batch 1): 1,619 `#define`s - 547 plain literals, 369 expressions (some read runtime values, some are aliases), 442 strings (mostly game text, see `d_englsh.hpp`), 191 function-like, 70 that must stay macros (build switches or tested in `#if`).

Method: add the new constant beside the old macro with a temporary `static_assert(std::is_same_v<decltype(OLD), std::remove_cv_t<decltype(New)>> && OLD == New)`, build, then switch the uses and delete both; the layout constants have no test coverage, so this is the proof that nothing changed.
The assert cannot see precedence: a body without outer parentheses (e.g. `KORAX_BOLT_HEIGHT 48*FRACUNIT`) can bind differently as a variable, so read every use of such a macro.
Done so far: `USE_*_AMMO_*` (`doomdef.hpp`, now `<Weapon>AmmoPerShot`/`<Weapon>AmmoPerShotLevel2`), `AMMO_*_WIMPY`/`_HEFTY` (`p_mobj.hpp`, `<Weapon>AmmoWimpy`/`<Weapon>AmmoHefty`), `SORCBALL_`/`SORC_DEFENSE_` (`p_enemy.cpp`), `STAIR_` (`p_floor.cpp`) and `CARRYFACTOR` (`p_spec.cpp`); the Sorcerer and Korax blocks (`p_enemy.cpp`), `TALLY_` (`hexen/in_lude.cpp`) and the stats-screen coordinates (`wi_stuff.cpp`, `NG_STATSX` is now the function `NetgameStatsX()`).
Batch 3 finished `p_enemy.cpp`, `hexen/in_lude.cpp` and `wi_stuff.cpp` (`WI_LONGER_NOW_ENTERING` is now the function `LongerNowEntering()`, the alias `WI_endStats` a direct call).
Batch 4 converted `p_spec.hpp`: the generalized linedef masks and shifts are now `Gen<Category><Field>Mask`/`...Shift` (e.g. `GenFloorSpeedMask`), freeing the plain names for the motion constants (`FloorSpeed`, `CeilingSpeed`, ...); `MO_TELEPORTMAN` (unused, the teleport destination's doomednum) was dropped.
Batch 5 converted `st_stuff.cpp`, `st_stuff.hpp` (`ST_*` -> `Status...`, e.g. `StatusAmmoX`, `StatusBarY`) and the `PLAYPAL` palette layout in `heretic/sb_bar.hpp` (`StartRedPalettes`, ...), which `st_stuff.cpp` had duplicated. Its 12 unused layout constants are kept for now, marked `[[maybe_unused]]`; `ST_TALLNUMWIDTH` (`tallnum[0]->width`, which never compiled since `tallnum` became a `patchnum_t` array) was dropped.
Batch 6 converted the value constants of `m_menu.cpp` (layout, buffer sizes, the setup pages' columns such as `KB_X` -> `KeyBindingsX`); `KeyboardNavigation` (-1) is a sentinel in `menu_mouse_setup_scroll`, which otherwise holds a scroll position - a candidate for `std::optional<int32_t>` later. Its table-building macros followed: the setup entries are `constexpr` (`SetupTitle(...)`, `SetupNextPage(...)`, `SetupFinalEntry`, ...; no more C designator in `NEXT_PAGE`/`PREV_PAGE`), and the level-table macros are lambdas inside `M_BuildLevelTable` (`forEachMapRow(...)`, `insertColumn(...)`, ...). The `*_template` copies next to them could now use the `constexpr` entries directly.
Batch 8 converted the values of `doomdef.hpp` (`MaxMaxPlayers`, `OriginalFriction`, `TeleFogHeight`, ...; it now includes `m_fixed.hpp`), and Hexen's weapon pieces became the flags enum `WeaponPiece` (`player_t::pieces` is typed with it, still 4 bytes). The `TXT_ARTIPUZZ*` puzzle item names followed in game texts step 1.
Batch 9 converted `am_map.cpp`: the map/frame conversions are functions (`FrameToMap`, `MapToFrameX`, ...; the precise ones are templates, so `x - m_x` keeps the argument's type as in the macros), the speed and zoom macros are functions, `DOOUTCODE` is `FrameOutcode`, and the arrow and symbol tables use `PlayerArrowRadius` / `SymbolRadius`. A scratch harness compared the old macros with the new functions bit for bit (30 million results, `-O2` and `-O0`); with the helpers forced inline and `std::size` put back, `am_map.o` matched the baseline except for instruction order in the two speed reads, and deleted template overloads showed every call passes exactly `int32_t`.
Game texts, step 1: the Heretic and Hexen texts, which DEH cannot replace, are `constexpr const char*` constants named by game (`heretic/dstrings.hpp`: `HereticTextGotBlueKey`, `HereticEpisode1Text`, ...; `p_inter.cpp`: `HexenTextKeySteel`, `HexenTextWeaponFighter2`, ...; `doomdef.hpp`: `HexenTextArtifactPuzzleSkull`, ...). They stay `const char*` until the functions they are passed to take `std::string_view`. All objects matched the baseline; a script compared the 145 texts themselves, since unused ones never reach an object file.
Game texts, step 2: the Doom texts have one id each, `GameTextId` (`dstrings.hpp`, in the order of DEH's `deh_strlookup`, since an old-style `Text` replacement takes the first matching row), and `English` (`d_englsh.hpp`) is an `EnumArray<const char*, GameTextId>` written with `At(GameTextId::...)` and a `static_assert` that every id has a text. The `s_` variables in `d_deh.cpp` are initialized from `English`. `PRESSKEY`/`PRESSYN` inside other texts, and the 7 messages in `m_menu.cpp` that used the built-in `PRESSKEY`, are written out. `dstrings.hpp` lost the dead `#ifdef FRENCH` / `d_french.h` switch (that file is not in the repo). All objects matched the baseline; a script compared all 295 texts.
Game texts, step 3: `current_game_text` (`d_deh.hpp`, a `GameText` that starts as `English`) replaces the 291 `s_` variables, and `DehNames` (`d_deh.cpp`, the BEX name of each id, `""` for the 6 automap texts and the 4 unused ones) replaces the text rows of `deh_strlookup`, which keeps only the 12 non-text rows (`BGFLAT*`, `BGCASTCALL`, `SAVEGAMENAME`). DEH replacements are stored in a `std::deque<std::string>` that is never shrunk (upstream orphaned `Z_Strdup` copies). Proof: a temporary dump of every DEH string, the automap texts and the pointer tables (`endmsg`, the map-name tables) after loading test DEH/BEX files (BEX keys in any case, `\n`, continuation, a key given twice, unknown keys, non-text rows, old-style `Text` blocks matching exactly and ignoring case, the same original twice), plus the `-dehout` logs: identical to the previous build, and two deliberate bugs in the new code were caught. A script compared all 297 BEX names with the old table, and re-applied the explicit name mapping to the 191 uses in 9 files; a scratch harness compared the `\n` conversion with upstream's in-place loop (200,009 strings, the dump cannot tell `\n` from a newline). `current_game_text` is `constinit`, so no startup order can read it unfilled; only `d_deh.o` gained a startup initializer (the `std::deque`).
The 12 non-text rows are a `constexpr std::array` whose original values are named constants (`BackgroundFlatE1Default`, ..., `SaveGameNameDefault`), so two `static_assert`s can guarantee that `deh_procStringSub`'s lookup order (texts first; upstream tried `HUSTR_SECRETFOUND` after the 12) cannot change a result: all DEH names differ, and so do all original values, ignoring case as `stricmp` does.
Declarations that did not match their definitions were fixed by giving each variable one declaration in its header: `mapnames`/`mapnames2`/`mapnamesp`/`mapnamest` (`d_deh.hpp`; `char**` in `dsda/mapinfo/legacy.cpp`, an unused `char*` in `st_stuff.cpp`), `TextKeyMessages` (`p_inter.hpp`; `char*` in `p_spec.cpp` and `hexen/p_acs.cpp`) and `finalestage` (`f_finale.hpp`; `int` in `heretic/f_finale.cpp`, left from the switch to `FinaleScreen`; Heretic's stage 2, its title screen, keeps the value of `FinaleScreen::Cast`, which `F_ShowCast()` checks). All objects stayed identical.
Batch 2 also compared the disassembly (`objdump -dr`) of the changed object files before and after: identical, which proves the untested layout constants too.
`objdump -d` covers only code: a constant used in a static table initializer (as batch 1's `heretic/info.cpp` and `d_items.cpp`) lands in a data section, so for those also compare the data (e.g. `objdump -s -j .data -j .rodata`).

## Give every global one declaration in a header

A variable declared with `extern` inside a `.cpp` file is never checked against its definition, which is how the mismatches above survived.
Done (2026-12-15): every global is either `static` or declared in a header its definition includes (except the menu pages below), and `dsda_target_set_warnings` (`cmake/DsdaTargetFeatures.cmake`) turns on `-Wmissing-variable-declarations` and `-Wmissing-prototypes` for Clang (`-Wmissing-declarations`, functions only, for GCC; MSVC has neither), outside the cached `DSDA_ENABLED_WARNINGS` so existing build trees get them too.
The warnings only look at the defining file: a new `extern` declaration written in another `.cpp` file, or one in the defining file above the definition, still compiles unchecked. A grep for `extern` in `.cpp` files (outside the menu pages and the two `extern const` definitions in `gl_main.cpp`) would catch those.
- **Declarations** (all objects stayed byte-identical): each global used by another file is declared once, in its owner's header, built from its definition; a definition with an `extern "C"` prefix gets its declaration inside the header's `extern "C"` block, any other one after it. 661 `extern` declarations inside `.cpp` files went (51 more became `static` forward declarations, below), among them five that declared things defined nowhere (`M_ChangeAllowFog`, `gld_ResetShadowParameters`, `dsda_ResetMapVariables`, `EpiCustom`, `P_ZBumpCheck`) and the unused `RGB2COLOR` macro (`v_video.cpp`).
  The action functions are declared with their real parameters in their owners' headers (`p_enemy.hpp`, `p_pspr.hpp`, `hexen/a_action.hpp`, ...), grouped by the game whose state table uses them; `heretic/p_action.hpp` and the 226 local declarations in `hexen/info.cpp` (all `void A_X();`, which linked only because of C linkage) are gone.
  The map-format variants (`P_SpawnZDoomSectorSpecial`, `T_MoveHexenFloor`, ...) are declared in their owners' headers under "Map format variants". The demo-state tables and `demostates` are in `d_main.hpp`, Heretic's `LevelNames` in the new `heretic/level_names.hpp`. Several headers became self-contained on the way (`r_patch.hpp`, `dsda/stretch.hpp`, the `MUSIC/*player.hpp`, ...).
- **`static`** (proof: the executable lost exactly the 443 intended global symbols and gained none; spec and Heretic suites pass): 443 globals only their own file used, including 51 functions that had only an in-file `extern "C"` forward declaration (which counts as a prototype for the warning).
Left over:
- **Unused globals, now visible because they are `static`:** deleted, as upstream leftovers: `audio_fd` (from the OSS driver), `leds_always_off` (Boom's DOS keyboard LEDs), `clipnodes` (came with GZDoom's clipper), `gldepthmin`/`gldepthmax` (`gl_ztrick`), `viewimage`, `r_nearclip` (hidden from the start by a local of the same name in `R_SetupMatrix`) and the function `M_ChangeUseGLSurface` (its menu item went with the switch to SDL2). `doom_disambiguated_sfx` (`sounds.cpp`, ZDoom-style names for Doom's sounds, never used) is kept for a future SNDINFO-style lookup, marked `[[maybe_unused]]`.
- **Globals set but never read** (`-Wunused-but-set-global`, clang 23): deleted, after checking that no store had a side effect and that upstream (`master`) never read them either: `vileobj` (`p_enemy.cpp`, vanilla), `veryfirsttime`/`st_clock` (`st_stuff.cpp`, vanilla), `st_notdeathmatch` (`st_stuff.cpp`, its `w_armsbg` widget was removed upstream), `firstrefresh` (`wi_stuff.cpp`, vanilla), `StartDelay`/`TextureChange` (`p_floor.cpp`, from Hexen), `tempfuzzmap` (`r_draw.cpp`, its read went with upstream's blocky fuzz), `previous_page` (`m_menu.cpp`, its reads went when the setup pages became tabs), `percussion_names` and `main_instr_names` (`MUSIC/oplplayer.cpp`, GENMIDI instrument names from Chocolate Doom) and the ten `sb_full_*` (`heretic/sb_bar.cpp`, the layout of the removed `DrawFullScreenStuff`). `disable_message_box` (`lprintf.cpp`) stays, marked `[[maybe_unused]]`: only Windows reads it. Five objects changed: their disassembly, with call, jump and function-address targets resolved, differs only by the removed stores (in `Hexen_EV_BuildStairs` the compiler now also drops the phased-stairs values of `delay`/`resetDelay`, which `ProcessStairSector` never reads for phased stairs); data sections are unchanged.
- **The menu pages' forward declarations** in `m_menu.cpp` (`extern setup_menu_t keys_movement_settings[];` and 27 more) stay: the tables refer to each other before their definitions, and C++ cannot forward-declare a `static` variable (an unnamed namespace could).
- `linespeciallist` is declared without its bound (`p_spec.hpp`), because the bound is the macro `MAXLINEANIMS` private to `p_spec.cpp`; it belongs to the `#define` series.
- GCC's LTO build (`-Wlto-type-mismatch`) can check declarations across files too, once GCC builds the project.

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

`angle_t` (`unsigned`, ~360 uses plus the `ANG*` macros, `tables.hpp`) is the same kind of type at a smaller scale: a binary angle that wraps on purpose, turned into a trig-table index with `>> ANGLETOFINESHIFT`, and often cast to `int` for signed comparisons. Do it after `fixed_t`.
Done: the `ANG*` constants all have the type `angle_t` (`unsigned`) now; the use sites that relied on the old `int` ones are kept signed with `SignedAngle(...)` (see `Compatibility.md`). They are still macros with upstream's names; converting them to `constexpr angle_t` belongs to the `#define` series.

## Other plain-int types

For later.

- **`dboolean`** (`int` used as a bool, ~1,820 uses): switching to `bool` changes the size of fields in structs the savegame copies byte for byte (`player_t` has 8, `mobj_t` 9), and some `dboolean`s hold values other than 0/1. Needs a field-by-field review.
- **`byte`** -> `uint8_t` (`lighttable_t` too): a plain rename.
- **Indices without their own type today**: tic counts (`gametic`, `leveltime`), lump numbers (`int` with the `LUMP_NOT_FOUND` sentinel), sector/line/side indices, trig-table indices made from `angle_t`. All `int`, so mixing them compiles; distinct types (`Tic`, `LumpId`, `SectorIndex`) would catch it, which matters more once gameplay is a library.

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
`G_CheckSpot` (`g_game.cpp`, Doom only, multiplayer starts and respawns) places the teleport fog 20 units in front of the spot, in the direction it faces: `an = SignedAngle(ANG45 * (angle / 45)) >> ANGLETOFINESHIFT`.
- **Vanilla**: the product wraps, so spots facing 180 degrees or more give -4096...-1024, and vanilla reads `finecosine`/`finesine` before their start (into `finetangent`), placing the fog at a wrong offset.
- **Now**: wraps as vanilla for every build (see `Compatibility.md`); complevels up to Final Doom and PrBoom 4 emulate vanilla's reads in a `switch`, newer complevels read the tables with `an & FINEMASK`, i.e. the correct direction.
- **Fixed**: the correct direction for every spot.
The choice is already tied to the complevel; a flag would make it independent of it. Constraint: the MBF compatibility vector (`CompOption`, stored in demo headers) is full - 32 of 32 slots (`MbfCompTotal`) - so a new option needs another home (a dsda option or a complevel rule), and demos must keep reproducing.
The fog is a visual effect (it spawns the same way, only its position differs), so this does not affect demo sync; check that before relying on it.

## Polyobject speeds: vanilla or fixed, by flag

For later.
Rotating polyobjects and swing doors (`EV_RotateZDoomPoly`, `EV_OpenZDoomPolyDoor` in `hexen/po_man.cpp`) compute their speed as `SignedAngle(speed * direction * (ANG90 / 64)) >> 3`.
- **Vanilla** (and now every build, see `Compatibility.md`): wraps for `speed` >= 128 - only the low byte counts, read as signed, so 128 turns the same way in both directions, 200 acts as -56 and 256 as 0. Speeds above 127 are broken.
- **Fixed**: linear, `speed * direction * 2^21` computed without overflow (e.g. in `int64_t`, or limited so it cannot wrap), so any speed works as a mapper expects.
Where to switch: Hexen has no compatibility options at all and its demos need vanilla; the speed comes from Hexen-format maps (a byte, 0...255) and from ZDoom/UDMF maps (any value). The map format (`dsda/map_format.cpp`, `map_format_t`) may be a better switch than a flag: vanilla for Hexen, fixed for ZDoom/UDMF - check what ZDoom itself does first. Otherwise a dsda option, since the MBF compatibility vector is full (see above).
Log the change in `Compatibility.md`; it changes gameplay (polyobject timing) for affected maps.

## Remove the `extern "C"` blocks

For later; see the rule in `CLAUDE.md`.
The blocks are left over from the C code and nothing external depends on them: 232 headers still have one, and `umapinfo.cpp` has one around its C API.
Done: the `extern "C"` prefix on 565 function definitions in 48 `.cpp` files is gone (2026-12-15); each of those functions is declared in a header's block, so the definition keeps C linkage from that declaration (all objects stayed byte-identical).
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
Done:
- `noreturn` is `[[noreturn]]` (`I_SafeExit`).
- Packing is `#pragma pack(push, 1)` / `#pragma pack(pop)` on every compiler, with a `static_assert` on each packed struct's size (see `Compatibility.md`).
  Compilers do not warn about taking the address of a member packed by `#pragma pack` (they only do for `__attribute__((packed))`), so each pack region carries a warning comment instead. Later: keep these structs unpacked in memory and do the packing by hand where files are read and written (field by field, which also handles byte order) - starting with `mapthing_t`, which is packed only because savegames store `mobj_t` as it is.
- `INLINE` and `finline` are plain `inline`.
- `const` / `pure` (`CONSTFUNC`, `PUREFUNC`) are comments on the functions (`// const: ...`, `// pure: ...`, and `// pure (intended): ... but ...` for the three that have side effects) plus `[[nodiscard]]`. The small directly called ones (`P_AproxDistance`, `P_BoxOnLineSide`, `P_InterceptVector`, `P_InterceptVector2`, the sector tests `P_*Active`, `P_*Secret`, `P_IsDeathExit`) are `inline` in their headers, so the compiler sees the bodies at every call site; the `m_fixed.hpp` math functions are `constexpr` where the body allows it. A timedemo shows no change in speed.
Left:
- **`format(printf, ...)`** on `dsda_StringCatF` / `dsda_StringPrintF` (`dsda/utility.hpp`): goes away with `std::format`, which checks format strings on all three compilers. Until then, `doomdef.hpp` keeps `#define __attribute__(x)` so MSVC ignores it.
- **Functions called through pointers** (`P_PointOnLineSide`, `P_PointOnDivlineSide`, `R_PointOnSide`, `R_PointOnSegSide`, chosen per map format) only have the comment; neither the attribute nor `inline` helps an indirect call.
- **`FixedDiv`** is not `constexpr` because `D_abs` is the C library's `abs`.
- **`C_DECL`** (`__cdecl` on Windows, `doomtype.hpp`) marks seven `qsort` comparators (`gl_main.cpp`, `p_setup.cpp`, `dsda/wad_stats.cpp`); it goes away when they become `std::sort` with lambdas.

# Definition lumps

Text and binary lumps that change the game's data, levels and settings rather than holding pictures, sounds or maps.
Most are optional: a WAD carries the ones it needs, and the engine WAD (`dsda-doom.wad`) carries defaults for `ANIMATED`, `SWITCHES`, `DSDAHUD` and the built-in DeHackEd patches.
Several of them also exist as files (`.deh`/`.bex` patches, the `-hud` file).

## Pages

| Lump or file | Kind | Game | What it does | Page |
| --- | --- | --- | --- | --- |
| `DEHACKED`, `*.deh`, `*.bex`, `BFGBEX`, `NERVEBEX`, `CHEXDEH` | text | all | DeHackEd and BEX patches: things, frames, code pointers, sounds, weapons, cheats, texts, par times, names. | [dehacked.md](dehacked.md) |
| `[STRINGS]` keys, original texts, music names | list | Doom | The names a DEHACKED or BEX patch can use for texts and music, with the original texts a `Text` block matches. | [dehacked-strings.md](dehacked-strings.md) |
| `UMAPINFO` | text | Doom, Heretic | Per-level settings: names, next levels, music, sky, intermission and endings, episodes, boss actions. | [umapinfo.md](umapinfo.md) |
| `bossaction` thing names | list | Doom, Heretic | The thing names `UMAPINFO` `bossaction` accepts. | [umapinfo-actors.md](umapinfo-actors.md) |
| `MAPINFO` | text | Hexen | Hexen's level information: names, hubs, warp numbers, skies, lightning, fade tables. | [mapinfo.md](mapinfo.md) |
| `ANIMATED` | binary | Doom, Heretic | Boom's animated flats and textures. | [animated.md](animated.md) |
| `SWITCHES` | binary | Doom, Heretic | Boom's switch texture pairs. | [switches.md](switches.md) |
| `ANIMDEFS` | text | Hexen | Hexen's animated flats and textures, with per-frame and random durations. | [animdefs.md](animdefs.md) |
| `GAMEINFO` | text | all | Names the IWAD a PWAD needs. | [gameinfo.md](gameinfo.md) |
| `OPTIONS` | text | Doom (colours: all) | MBF game options and automap colours. | [options.md](options.md) |
| `COMPLVL` | text | Doom | The complevel the WAD is made for. | [complvl.md](complvl.md) |
| `DSDAPREF` | text | all | The renderer the WAD is made for. | [dsdapref.md](dsdapref.md) |
| `DSDAHUD`, `-hud` file | text | all | The extended HUD layout. | [dsdahud.md](dsdahud.md) |

`DSDATC` (text colours) and `DSDACR` (colour ranges) are also text lumps in the engine WAD; they are not described here. What they mean is in [text_color.md](../../../text_color.md) and [color_range.md](../../../color_range.md); how the code parses them, with the list of `DSDATC` keys, is in [color-tables.md](../graphics/color-tables.md).
`SNDINFO`, `SNDSEQ` and `MUSINFO` are on the [sound page](../sound/README.md).

## When the game reads them

`D_DoomMainSetup` (`d_main.cpp`) reads them in this order at start-up:

| Step | Lump | Function |
| --- | --- | --- |
| 1 | `GAMEINFO`, before the IWAD is chosen and only without `-iwad`. Only the `-file` WADs and the WADs autoloaded for them are loaded at this point. | `IdentifyVersion`, `dsda_LoadGameInfo` |
| 2 | (all WADs are loaded: IWAD, engine WAD, autoload, `-file`, PWAD autoload) | `W_Init` |
| 3 | `OPTIONS` | `dsda_ParseOptionsLump` |
| 4 | `COMPLVL`, to set the complevel | `G_ReloadDefaults`, `dsda_CompatibilityLevel` |
| 5 | `DEHACKED` lumps, built-in patches, autoloaded and `-deh` patches, then `PostProcessDeh` | `ProcessDehFile` |
| 6 | `DSDAPREF` | `dsda_LoadWadPreferences` |
| 7 | `MAPINFO` (Hexen), then `UMAPINFO` (not Hexen) | `dsda_LoadMapInfo` |
| 8 | `SWITCHES`, `ANIMDEFS` (Hexen), `ANIMATED` (not Hexen) | `P_Init` |
| 9 | `DSDAHUD` and the `-hud` file, the first time the HUD is set up and not hidden | `dsda_InitExHud` |

Where the order matters:

- The complevel (step 4) is set before the patches (step 5): `deh_strcasecmp` and `deh_getBitsDelims` depend on it for the Boom DEH parser mode, and `deh_applyCompatibility` uses it.
- The patches come before the level information and the animations; `R_Init` (texture and flat lists) runs between steps 5 and 6, before `SWITCHES`, `ANIMATED` and `ANIMDEFS` look up their names.
- In Hexen, `ANIMDEFS` is read again at every level start (`Hexen_P_SpawnSpecials`).

## Which lump is used when there are several

| Lump | Lookup | Case of the lump name | Result |
| --- | --- | --- | --- |
| `DEHACKED` | `W_ListNumFromName` | Ignored | All, in load order; each patches on top of the earlier ones. |
| `UMAPINFO` | `W_ListNumFromName` | Ignored | All, in load order; a later entry for a level replaces the earlier one. |
| `DSDAHUD` | `W_FindNumFromName` | Ignored | All, newest first, after the `-hud` file; the first definition of each game and variant wins. |
| `ANIMATED`, `SWITCHES` | `W_GetAnimatedOrSwitchesLump` | Ignored for the first lookup; the IWAD fallback (`strncmp`) and the engine WAD's file name test (`strcmp`) are case-sensitive | The last one; but if that is the engine WAD's, the IWAD's when it has one. |
| `MAPINFO`, `ANIMDEFS` | `W_GetNumForName` | Ignored | The last one; the game stops if there is none. |
| `GAMEINFO`, `OPTIONS`, `COMPLVL`, `DSDAPREF` | `W_CheckNumForName` | Ignored | The last one. |
| `BFGBEX`, `NERVEBEX`, `CHEXDEH` | `W_CheckNumForName2` in the `B_START`...`B_END` namespace | Ignored | The last one; only for the game it belongs to. |

All of them compare at most 8 characters and look only in the global namespace (except the built-in patches).
The words inside the text lumps follow rules of their own:

| Lump | Keywords | Rule |
| --- | --- | --- |
| `DEHACKED` | Block headers, `INCLUDE` | Prefix of the line, case ignored (`strncasecmp` over the keyword's length). |
| `DEHACKED` | Keys of the DEH blocks, flag names | Whole, case ignored; case-sensitive in the Boom DEH parser mode (`deh_strcasecmp`). |
| `DEHACKED` | `[CODEPTR]` mnemonics, `[STRINGS]` keys, cheat names | Whole, case ignored (`stricmp`), in every mode. |
| `DEHACKED` | `[HELPER]` `type`; `[SPRITES]`, `[SOUNDS]`, `[MUSIC]` keys | Prefix, case ignored: the first 4 characters for `type` and sprites, 6 for sounds and music (`strncasecmp`). |
| `UMAPINFO`, `GAMEINFO` | Keys, `map`, `clear` | Whole, case ignored. |
| `MAPINFO`, `ANIMDEFS` | Commands | Whole, case ignored (`strcasecmp`). |
| `OPTIONS` | Keys | Whole, case-sensitive (`strncmp`). |
| `COMPLVL` | The word | Whole lump, case ignored. |
| `DSDAPREF` | Keys | Whole, case ignored (`strcasecmp`). |
| `DSDAHUD` | Game, variant, components, alignments | Case-sensitive; whole words, except that the game word at the start of a definition is matched by `sscanf` and need not be followed by a blank ([dsdahud.md](dsdahud.md#quirks)). |

"Last" means the one in the WAD loaded last (`W_HashLumps` puts the newest lump first in each hash chain).
The load order is: the IWAD, the engine WAD, autoloaded WADs, the `-file` WADs, then the WADs autoloaded for them; see [the WAD page](../README.md).

## Tokenizers

Two tokenizers serve the text lumps:

| Tokenizer | File | Used by | Rules on |
| --- | --- | --- | --- |
| `Scanner` | `scanner.cpp` | `UMAPINFO`, `GAMEINFO` | [umapinfo.md](umapinfo.md#tokens-scanner) |
| `SC_*` (Hexen's) | `sc_man.cpp` | `MAPINFO`, `ANIMDEFS` | [animdefs.md](animdefs.md#tokens-sc_mancpp) |

`DEHACKED`, `OPTIONS`, `COMPLVL`, `DSDAPREF` and `DSDAHUD` have parsers of their own, described on their pages.

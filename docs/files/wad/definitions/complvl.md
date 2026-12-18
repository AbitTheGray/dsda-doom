# `COMPLVL`

A text lump with which a WAD names the compatibility level (complevel) it is meant for.
The lump holds a single word and nothing else.

## Read by

| Function | File | What it does |
| --- | --- | --- |
| `dsda_WadCompatibilityLevel` | `dsda/settings.cpp` | Reads the last `COMPLVL` lump (`W_CheckNumForName`) and logs `Detected COMPLVL lump: N`. It reads it again only when the number of loaded WAD files has changed. |
| `dsda_ComplvlStrToNum` | `dsda/settings.cpp` | Turns the word into a number. |
| `dsda_CompatibilityLevel` | `dsda/settings.cpp` | Decides the complevel; called by `G_ReloadDefaults` (`g_game.cpp`) and when a demo is read. |

## Name and lookup

- The lump is found by its name, `COMPLVL`, in the global namespace, with `W_CheckNumForName`: case ignored, at most 8 characters compared.
- Only the last `COMPLVL` lump loaded is read; earlier ones are ignored, even when the last one holds an unknown word.
- The word is compared ignoring case (`strncasecmp`), and the lump's length must equal the word's length exactly.

## Content

The whole lump is compared with each word, ignoring case; its length must equal the word's length.

| Word | Complevel | `CompLevel` |
| --- | --- | --- |
| `vanilla` | 4 for Final Doom (Plutonia, TNT), 2 for other Doom II games, 3 for everything else | `Finaldoom`, `Doom219`, `Ultdoom` |
| `boom` | 9 | `Boom202` |
| `mbf` | 11 | `Mbf` |
| `mbf21` | 21 | `Mbf21` |

Anything else gives -1: the log says `Detected COMPLVL lump: -1` and the lump is ignored.

## Which complevel wins

`dsda_CompatibilityLevel` decides in this order:

1. Heretic and Hexen: always complevel 0 (`Doom12`).
2. If the current `map_format` is the ZDoom-style one (`map_format.zdoom`: the last level loaded was a Doom-in-Hexen or UDMF `dsda`/`zdoom` level): 21. See [Doom-in-Hexen maps](#doom-in-hexen-maps): this does not apply at start-up, and at a new game it applies only if such a level was loaded before.
3. `-complevel` on the command line (a number or one of the words above); an unknown value stops the game.
4. The `COMPLVL` lump, except during demo playback.
5. Otherwise unspecified: `G_ReloadDefaults` uses the `default_compatibility_level` setting (0 to 21, default 21).

### Doom-in-Hexen maps

The complevel is **not** forced to 21 for the first Doom-in-Hexen map:

- At start-up `map_format` is not the ZDoom-style one: the global starts zeroed, and `D_DoomMainSetup` later sets the game's binary format (`dsda_ApplyBinaryMapFormat`). So when `G_ReloadDefaults` chooses the complevel at start-up, step 2 does not apply; steps 3 to 5 decide.
- When a Doom map with a `BEHAVIOR` lump is loaded, `dsda_ApplyZDoomMapFormat` (`dsda/map_format.cpp`) stops the game unless the complevel is already 21: `You must use complevel 21 when playing doom-in-hexen format maps.`
- Step 2 only takes effect when the complevel is chosen again after such a level was loaded (a new game, `G_ReloadDefaults`; reading a demo, `G_GetOriginalDoomCompatLevel`).
  As step 2 comes before `-complevel` and `COMPLVL`, a new game started after a ZDoom-style level gets complevel 21 even when its own first level is in the Doom format (from the code; not checked at runtime).
- A UDMF level in the `dsda` or `zdoom` namespace is not checked when it is loaded (`dsda_ApplyUDMF`). Recording a demo on any ZDoom-style level below complevel 21 stops the game (`dsda_ApplyDSDADemoFormat`: `You must use complevel 21 when recording in advanced formats.`).

So a WAD of Doom-in-Hexen maps works without a `COMPLVL` lump as long as the player keeps the default setting (21) and gives no other `-complevel`.
A `COMPLVL` lump holding `mbf21` makes it independent of the player's `default_compatibility_level`; `-complevel` still overrides it.

The complevel decides which engine behaviour the game emulates (the `comp[]` switches set in `G_Compatibility`, `g_game.cpp`), and with it which DeHackEd, `OPTIONS` and map features apply.

## Limits and validation

- Write the word alone, with no line break and no trailing blank: the lump must be exactly 3, 4, 5 or 7 bytes long.
- A trailing line break, blank or anything else after the word makes the length differ, so `mbf21` followed by a newline is not recognised.
- The lump's bytes are compared up to the word's length only; they need not be NUL-terminated.

## Checked against

Code only: there is no `COMPLVL` lump in the repository.

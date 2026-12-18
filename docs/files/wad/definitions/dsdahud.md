# `DSDAHUD` and the `-hud` file

The layout of the extended HUD: which components are shown where, for each game and each HUD variant.
The same text comes from `DSDAHUD` lumps and from a file given with `-hud`.
The components, alignments and arguments are described in [hud.md](../../../hud.md); this page adds how the text is read and which definition wins.
The engine WAD (`dsda-doom.wad`) carries the default layout (source: `prboom2/data/lumps/dsdahud.lmp`).

## Read by

| Function | File | What it does |
| --- | --- | --- |
| `dsda_InitExHud` | `dsda/exhud.cpp` | Called when the view size changes (`R_ExecuteSetViewSize`, `r_main.cpp`) and at every level start (`HU_Start`, `hu_stuff.cpp`). Loads the layouts the first time the HUD is not hidden, then picks the active one. |
| `dsda_LoadHUDConfig` | `dsda/exhud.cpp` | Collects the text and parses it, once per run (`DO_ONCE`). |
| `dsda_ParseHUDConfigs`, `dsda_ParseHUDConfig` | `dsda/exhud.cpp` | Find the definitions for the current game and read their lines. |

The layouts are not read while the HUD is hidden (`-nodraw`, or full screen with the HUD turned off); they are read the first time it is shown.
They are never read again during the run.

## Name and lookup

| Source | How it is found |
| --- | --- |
| `-hud <file>` | The path as given, opened directly (`M_ReadFileToString`): no search in the game's directories and no default extension. A file that cannot be read is ignored without a message. |
| `DSDAHUD` lumps | By name, in the global namespace, with `W_FindNumFromName`: case ignored, at most 8 characters compared. Every lump of that name is read, not only the last one. |

Inside the text, every word is compared case-sensitively: the game names (`doom`, `heretic`, `hexen`), the variants (`ex`, `off`, `full`, `map`), the component names, `add_offset` and the alignments.

## Sources and which one wins

`dsda_LoadHUDConfig` joins all sources into one text, in this order:

1. The `-hud` file, if given (`M_ReadFileToString`).
2. Every `DSDAHUD` lump, the **last loaded first** (`W_FindNumFromName` walks the lump list from the newest), each after a line break.

For each game and variant, the **first** definition in that text is used and later ones are skipped (`dsda_hud_container_t::loaded`).
So the `-hud` file beats every lump, a PWAD's lump beats the IWAD's and the engine WAD's, and the engine's default fills in every variant nobody else defined.
This is per game and variant: a PWAD that defines only `doom ex` keeps the engine's `doom off`, `doom full` and `doom map`.
A `DSDAHUD` lump does not replace the engine's lump as a whole: for each game and variant it defines, its definition replaces the older layout of that variant completely (no component of the older one is kept); for the variants it leaves out, the older sources still apply.

## Parsing

- The text is split into lines at CR and LF (`dsda_SplitString`); empty lines disappear.
- A definition starts with a line read as `GAME %s` (`sscanf`), where `GAME` is `doom`, `heretic` or `hexen` for the game being played, and the word is `ex`, `off`, `full` or `map`. Definitions for other games, and definitions with another word, are skipped without a message.
- Lines outside a definition for the current game are ignored, whatever they hold.
- The definition's lines follow, up to the next line whose first word is `doom`, `heretic` or `hexen`.
- Inside a definition, lines starting with `#`, `/` or `!` are comments.
- Every other line is `command arguments`, read with `sscanf("%63s %63[^\n\r]")`: a word and the rest of the line. A line with only one word, or only blanks, stops the game (`Invalid hud definition`). This test comes before the test for the next definition, so inside a definition a line `doom` without a variant word stops the game too.
- `command` is a component name (the `name` of each entry in `components_template`) or `add_offset`; anything else stops the game (`Invalid hud component`).
- A component's arguments are `x y alignment` and up to 6 integers (`%d %d %15s %d %d %d %d %d %d`); fewer than 3 or an unknown alignment stop the game.
  The integers are read until the first one that is missing or not a number; the rest of the line is then ignored. Missing ones are 0, and the component is told how many were given (see [Omitted arguments](#omitted-arguments)).
- `add_offset y alignment`: not allowed in the `map` variant (the game stops).
- Words are compared case-sensitively.

### Omitted arguments

The integers after the alignment start as 0 (`component_args`), and the init function of each component (`dsda_Init...HC`, `dsda/hud_components/`) gets their count.
Only these components read them; every other component takes no arguments and ignores any given:

| Component | Arguments, in order | When left out |
| --- | --- | --- |
| `ammo_text` | show the ammo names | 1: names shown. |
| `composite_time` | show the `time` label | 1: label shown. |
| `keys` | horizontal | 0: vertical. |
| `map_totals` | kills, items, secrets, hide totals | 0 each. If kills, items and secrets are all 0, all three are shown. |
| `message` | centred | 0: not centred. |
| `minimap` | width, height, scale | 0 each. A scale below 64 becomes 1024; width and height have no other default. |
| `secret_message` | centred | 1: centred. |
| `speed_text` | show the `SPEED` label | 1: label shown. |
| `stat_totals` | kills, items, secrets, vertical, show the `K`/`I`/`S` labels, hide totals | 0, 0, 0, 0, 1 (labels shown), 0. If kills, items and secrets are all 0, all three are shown. |
| `weapon_text` | grid, show the labels | 0 (no grid), 1 (labels shown). |

"Shown when left out" applies only when the argument is missing; written as 0 it turns the feature off.

### Games and variants

- Each game reads only its own definitions: `doom` for every game that is not Heretic or Hexen (Chex Quest and the other Doom-engine games included), `heretic`, `hexen` (`dsda_ParseHUDConfigs`).
- The parser has no list of components per game or per variant: every name in `components_template` is accepted in every game and every variant, and the game stops only for an unknown name. A component shows its own game's data (for example `big_armor` and `keys` use Heretic's or Hexen's pictures there). `big_artifact` draws nothing in Doom, where the player has no inventory (`DrawArtifact` draws only an inventory slot whose type is above 0; from the code).
- The engine's default layouts use the same components in all three games, except `big_artifact`, which only the Heretic and Hexen layouts use.
- The only per-variant rule of the parser is `add_offset`, which `map` refuses (`allow_offset`).
- The `strict` components (`tracker`, `render_stats`, `coordinate_display`, `line_display`, `command_display`, `map_coordinates`) are not drawn in strict mode, in any variant.
- `level_splits` is drawn only on the intermission screen (`not_level`, `intermission`); `command_display` is drawn there too.
- The `off_by_default` components (`render_stats`, `fps`, `coordinate_display`, `line_display`, `command_display`, `minimap`) start off. Their settings turn them on and off only in the active `ex`, `off` or `full` layout (`dsda_BasicRefresh`, `dsda_ToggleRenderStats` and the other `dsda_RefreshExHud...` functions), never in `map`: placed in `map` they are never drawn.
- `map_coordinates`, `map_totals`, `map_time` and `map_title` are turned on and off by their settings only in the `map` layout (`dsda_BasicMapRefresh`); placed in another variant they are always drawn.

### Which variant is drawn

The variant shown is `full` when the status bar is hidden, otherwise `ex` or `off` by the extended HUD setting (`dsda_UpdateActiveHUD`); `map` is drawn instead while the automap is shown with the status bar (`automap_stbar`).
A variant without a definition shows no extended HUD.

## Writing a definition

- Start with `doom ex` (or `heretic`, `hexen`, with `off`, `full` or `map`), in lower case, on a line of its own.
- Put one component per line: `name x y alignment` and the component's arguments ([hud.md](../../../hud.md) lists them).
- Do not leave blank-only lines (spaces or tabs) inside a definition; empty lines are fine.
- Define each variant you want to change completely: the first definition of a variant replaces the engine's whole layout for it, not single components.

## Limits

| Item | Limit |
| --- | --- |
| Command word | 63 characters |
| Arguments | 63 characters (the rest of the line is cut) |
| Alignment word | 15 characters |
| Component arguments after the alignment | 6 (more are ignored) |

## Quirks

- The variant is read with `%s` into a buffer of 5 bytes (`hud_variant[5]`) with no width, so a word longer than 4 characters after `doom`, `heretic` or `hexen` (for example `doom fullscreen`) writes past the buffer.
- A line that is just `doom` (or `heretic`, `hexen`) makes `sscanf` return `EOF`, which the `if` takes as a match; the variant buffer is then not set.
- The game word is matched as a prefix with optional blanks after it (`sscanf` treats the blank in `doom %s` as "any number of blanks, or none"), so `doomex` is read as `doom ex`, and `doom ex anything` as `doom ex`.
- `dsda_SplitString` sizes its result by counting LF only, but splits at CR too; a text with CR-only line ends has more lines than slots.

## Checked against

The engine WAD's `DSDAHUD` (`dsda-doom.wad`, equal to `prboom2/data/lumps/dsdahud.lmp`) follows these rules: 12 definitions (`ex`, `off`, `full`, `map` for each of the three games), every command a known component or `add_offset` (none under `map`), every alignment known, at most 6 arguments, no argument text over 63 characters.

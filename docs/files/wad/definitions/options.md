# `OPTIONS`

A text lump with which a WAD sets MBF game options (monster behaviour, `comp_*` compatibility switches) and automap colours.
The game options apply only at complevels with MBF features (11 and up); the automap colours apply always.

## Read by

| Function | File | What it does |
| --- | --- | --- |
| `dsda_ParseOptionsLump` | `dsda/options.cpp` | Reads the last `OPTIONS` lump (`W_CheckNumForName`), once at start-up after `W_Init` (`D_DoomMainSetup`). Game options are kept aside; automap colours are set at once. Logs each accepted line as `dsda_LumpOptions: key = value`. |
| `dsda_Options`, `dsda_MBFOptions` | `dsda/options.cpp` | Give `G_ReloadDefaults` the options for the current complevel, with the lump's values on top. |
| `G_ReloadDefaults`, `G_Compatibility` | `g_game.cpp` | Copy the options into the game variables and `comp[]` at every new game. |

## Name and lookup

- The lump is found by its name, `OPTIONS`, in the global namespace, with `W_CheckNumForName`: case ignored, at most 8 characters compared.
- Only the last `OPTIONS` lump loaded is read; earlier ones are ignored.
- Keys are compared case-sensitively and in full (`strncmp` over 80 characters): `Comp_Pursuit` is not `comp_pursuit` and is ignored.

## Syntax

```
# comment
monsters_remember 0
comp_pursuit 1
mapcolor_back 0
```

- The lump is read line by line (`dsda_ReadOption`); a line is at most 79 characters, and a longer one is read as several lines.
- A line starting with `#` is a comment.
- Otherwise the line is read with `sscanf("%79s %d")`: a key, blanks, and a decimal integer. Leading blanks are allowed; text after the number is ignored.
- A line that does not give both a key and a number is ignored without a message.
- Keys are compared case-sensitively and in full (`strncmp`); an unknown key is ignored without a message.
- If a key appears twice, the later value wins.

## Keys

The keys are the table `option_list` in `dsda/options.cpp`.

### Game options

Each value is clamped to its range (`BETWEEN`).
The defaults are the ones used when the lump does not set the key: `default_mbf_options` at complevel 11, `default_latest_options` above it.

| Key | Sets | Range | Default at complevel 11 (MBF) | Default at complevel 12 and up | Meaning |
| --- | --- | --- | --- | --- | --- |
| `weapon_recoil` | `weapon_recoil` | 0 to 1 | 0 | 0 | Firing pushes the player back (`P_ForwardThrust` in the weapon actions, `p_pspr.cpp`). |
| `monsters_remember` | `monsters_remember` | 0 to 1 | 1 | 1 | A monster whose target dies goes back to its previous enemy (`lastenemy`, `p_enemy.cpp`). |
| `monster_infighting` | `monster_infighting` | 0 to 1 | 1 | 1 | Monsters attack monsters ("monster<=>monster attacks", `doomstat.cpp`). |
| `monster_backing` | `monster_backing` | 0 to 1 | 0 | 0 | Monsters may strafe or retreat (`doomstat.cpp`). |
| `monster_avoid_hazards` | `monster_avoid_hazards` | 0 to 1 | 1 | 1 | Monsters avoid hazards such as crushing ceilings (`doomstat.cpp`). |
| `monkeys` | `monkeys` | 0 to 1 | 0 | 0 | Changes the 24-unit drop-off test for monsters in `P_TryMove` (`p_map.cpp`) to compare their own floor and drop-off with the new ones. No code comment. |
| `monster_friction` | `monster_friction` | 0 to 1 | 1 | 1 | Monsters are affected by friction (`doomstat.cpp`). |
| `help_friends` | `help_friends` | 0 to 1 | 0 | 0 | Monsters help friends (`doomstat.cpp`). |
| `player_helpers` | `player_helpers` | 0 to 3 | 0 | 0 | Number of MBF helper dogs (`dogs`); 0 in a net game. |
| `friend_distance` | `friend_distance` | 0 to 999 | 128 | 128 | Distance friends tend to keep from players (`distfriend`, `doomstat.cpp`), in map units. |
| `dog_jumping` | `dog_jumping` | 0 to 1 | 1 | 1 | Helper dogs (and friends of the `[HELPER]` type) may jump down ledges up to 128 units high towards a target (`P_SmartMove`, `p_enemy.cpp`). |
| `comp_telefrag` | `comp_telefrag` | 0 to 1 | 0 | 0 | Code comment: "monsters used to telefrag only on MAP30, now they do it for spawners only". |
| `comp_dropoff` | `comp_dropoff` | 0 to 1 | 0 | 0 | Code comment: "MBF encourages things to drop off of overhangs". |
| `comp_vile` | `comp_vile` | 0 to 1 | 0 | 0 | Code comment: "original Doom archville bugs like ghosts". |
| `comp_pain` | `comp_pain` | 0 to 1 | 0 | 0 | Code comment: "original Doom limits Pain Elementals from spawning too many skulls". |
| `comp_skull` | `comp_skull` | 0 to 1 | 0 | 0 | Code comment: "original Doom let skulls be spit through walls by Pain Elementals". |
| `comp_blazing` | `comp_blazing` | 0 to 1 | 0 | 0 | Code comment: "original Doom duplicated blazing door sound". |
| `comp_doorlight` | `comp_doorlight` | 0 to 1 | 0 | 0 | Code comment: "MBF made door lighting changes more gradual". |
| `comp_model` | `comp_model` | 0 to 1 | 0 | 0 | Code comment: "improvements to the game physics". |
| `comp_god` | `comp_god` | 0 to 1 | 0 | 0 | Code comment: "fixes to God mode". |
| `comp_falloff` | `comp_falloff` | 0 to 1 | 0 | 0 | Code comment: "MBF encourages things to drop off of overhangs". |
| `comp_floors` | `comp_floors` | 0 to 1 | 0 | 0 | Code comment: "fixes for moving floors bugs". |
| `comp_skymap` | `comp_skymap` | 0 to 1 | 0 | 0 | No comment in `G_Compatibility`. 1: the sky is always drawn with the full-bright colour map, so invulnerability and the other fixed colour maps do not change it (`R_DoDrawPlane`, `r_plane.cpp`); in OpenGL, Boom colour maps are not applied to the sky either (`gl_texture.cpp`). 0: the sky follows the fixed colour map. A comment in `r_plane.cpp` says Boom fixed this and MBF added the switch. |
| `comp_pursuit` | `comp_pursuit` | 0 to 1 | 0 | 1 | Code comment: "MBF AI change, limited pursuit?". |
| `comp_doorstuck` | `comp_doorstuck` | 0 to 1 | 0 | 0 | Code comment: "monsters stuck in doors fix". |
| `comp_staylift` | `comp_staylift` | 0 to 1 | 0 | 0 | Code comment: "MBF AI change, monsters try to stay on lifts". |
| `comp_zombie` | `comp_zombie` | 0 to 1 | 1 | 1 | Code comment: "prevent dead players triggering stuff". |
| `comp_stairs` | `comp_stairs` | 0 to 1 | 0 | 0 | Code comment: "see p_floor.c". In `EV_BuildStairs` (`p_floor.cpp`), 1 selects Doom's stair building: a step's height is added before the test for a floor that is already moving, so a skipped step still raises the following ones; and after one staircase the search for the next tagged sector goes on from the last sector of that staircase, so tagged sectors numbered below it start no staircase. At complevels 11 to 13 that second part emulates MBF's version, which can miss further staircases. At complevel 11 the first part applies whatever the switch. |
| `comp_infcheat` | `comp_infcheat` | 0 to 1 | 0 | 0 | Code comment: "FIXME". Copied into `comp[]` (`CompOption::InfCheat`) but read by no code, so it has no effect. |
| `comp_zerotags` | `comp_zerotags` | 0 to 1 | 0 | 0 | Code comment: "allow zero tags in wads". |
| `comp_respawn` | `comp_respawn` | 0 to 1 | 0 | 0 | Code comment: "objects which aren't on the map at game start respawn at (0,0)". |
| `comp_respawnfix` | `comp_respawn` | 0 to 1 | 0 | 0 | Same switch as `comp_respawn`. Code comment: "objects which aren't on the map at game start respawn at (0,0)". |
| `comp_soul` | `comp_soul` | 0 to 1 | 0 | 0 | Code comment: "enables lost souls bouncing (see P_ZMovement)". |
| `comp_ledgeblock` | `comp_ledgeblock` | 0 to 1 | 0 | 1 | Code comment: "ground monsters are blocked by ledges". |
| `comp_friendlyspawn` | `comp_friendlyspawn` | 0 to 1 | 0 | 1 | Code comment: "A_Spawn new mobj inherits friendliness". |
| `comp_voodooscroller` | `comp_voodooscroller` | 0 to 1 | 0 | 0 | Code comment: "Voodoo dolls on slow scrollers move too slowly". |
| `comp_reservedlineflag` | `comp_reservedlineflag` | 0 to 1 | 0 | 1 | Code comment: "LineFlag::Reserved clears extended flags". |

- `comp_respawnfix` is another name for `comp_respawn`.
- The non-`comp_` keys set the MBF variables of the same name in `G_ReloadDefaults` (`player_helpers` sets `dogs`, and is 0 in a net game; `friend_distance` sets `distfriend`).
- The `comp_*` keys are MBF's compatibility switches: 1 selects the old (compatible) behaviour, 0 the changed one. The Meaning column quotes the comment of each switch in the `levels` table of `G_Compatibility` (`g_game.cpp`); some comments describe the old behaviour, some the change.
  After the lump's values are copied, `G_Compatibility` forces every switch that the current complevel does not make optional yet.
  For example `comp_skymap` and `comp_infcheat` are forced to 1 below complevel 11, and `comp_stairs` below complevel 9.
  At complevel 11 that includes `comp_respawn`, `comp_soul`, `comp_ledgeblock`, `comp_friendlyspawn`, `comp_voodooscroller` and `comp_reservedlineflag`, so setting them has no effect there.

Below complevel 11 the lump's game options are not used at all: vanilla complevels use `default_vanilla_options`, Boom complevels `default_boom_options` (`dsda_Options`).
During demo playback the options come from the demo instead (not described here).

### Automap colours

`mapcolor_back`, `mapcolor_grid`, `mapcolor_wall`, `mapcolor_fchg`, `mapcolor_cchg`, `mapcolor_clsd`, `mapcolor_rkey`, `mapcolor_bkey`, `mapcolor_ykey`, `mapcolor_rdor`, `mapcolor_bdor`, `mapcolor_ydor`, `mapcolor_tele`, `mapcolor_secr`, `mapcolor_revsecr`, `mapcolor_tagfinder`, `mapcolor_exit`, `mapcolor_exitsecr`, `mapcolor_unsn`, `mapcolor_flat`, `mapcolor_sprt`, `mapcolor_item`, `mapcolor_enemy`, `mapcolor_frnd`, `mapcolor_hair`, `mapcolor_sngl`, `mapcolor_me`, `mapcolor_pickup`.

Each sets the setting of the same name (palette index) through `dsda_UpdateIntConfig` without saving it, so it lasts for this session and is not written to the configuration file.
The setting's own limits apply: 0 to 255, and -1 gives the setting's default (`dsda_ConstrainIntConfig`).
The settings themselves are described in [config.md](../../config.md).

`mapcolor_pickup` (default 112) is the automap colour of things that can be picked up but are neither countable items nor monsters: things with the `SPECIAL` flag that are not friends, not counted as kills and not `COUNTITEM` (`AM_drawThings`, `am_map.cpp`; those others use `mapcolor_frnd`, `mapcolor_enemy` and `mapcolor_item`). Things are drawn this way only when `dsda_RevealAutomap` is 2 (the `iddt` cheat entered twice; never in strict mode), and not in OpenGL with the icon thing appearance (`map_things_appearance`), which draws pictures instead. In the menu it is "pickup sprite".

## Limits and validation

| Case | Result |
| --- | --- |
| Value out of range (game options) | Clamped. |
| Value out of range (colours) | Clamped to 0..255; -1 is the default. |
| Unknown key, missing value | Ignored, no message. |
| Line longer than 79 characters | Read as several lines. |

## Quirks

- A NUL byte in the lump makes `dsda_ReadOption` stop without moving on while still reporting more data, so the loop in `dsda_ParseOptionsLump` does not end.
- The log line shows the value as written, before clamping.

## Checked against

Code only: there is no `OPTIONS` lump in the repository.

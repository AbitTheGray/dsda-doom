# Configuration file (`dsda-doom.cfg`)

The configuration file holds the player's settings: options, and the key, mouse and game controller bindings.
It is a text file with one setting per line, a name and a value.
The game reads it once at startup and writes it again, whole, when it quits.

## Read by / written by

| Function | File | Role |
| --- | --- | --- |
| `M_LoadDefaults` | `m_misc.cpp` | Sets the defaults, finds the file, reads it, then applies `-update`, `-assign` and `-game_speed`. Called at startup by `main` (`SDL/i_main.cpp`). |
| `M_SaveDefaults` | `m_misc.cpp` | Writes the file. Called by `I_Quit` (`SDL/i_main.cpp`) and after a `-timedemo`. |
| `M_ForgetCurrentConfig`, `M_RememberCurrentConfig` | `m_misc.cpp` | Console commands `config.forget` and `config.remember`: while "forgotten", `M_SaveDefaults` writes nothing. |
| `dsda_InitConfig`, `dsda_ReadConfig`, `dsda_WriteConfig` | `dsda/configuration.cpp` | Defaults, reading and writing of one option. |
| `cfg_defs` | `m_misc.cpp` | Which options are written, in which order, with which section headings. |
| `dsda_config` | `dsda/configuration.cpp` | Every option: name, type, range, default, strict-mode value. |
| `input_defs` | `m_misc.cpp` | Every binding: name and default key, mouse button and controller button. |

## File name and location

| Case | File |
| --- | --- |
| `-config <file>` | That file, as given. |
| Otherwise | `dsda-doom.cfg` in the configuration directory (`I_ConfigDir`, `SDL/i_system.cpp`). |

The configuration directory is:

| Platform | Directory |
| --- | --- |
| Windows | The directory of the executable (`I_ExeDir`). |
| Amiga | `PROGDIR:`. |
| Others | `.dsda-doom` in the home directory (`I_GetHomeDir`) if it exists. Otherwise `Library/Application Support/dsda-doom` in the home directory on macOS, and `$XDG_DATA_HOME/dsda-doom` elsewhere (`.local/share/dsda-doom` in the home directory when `XDG_DATA_HOME` is not set). The directory is created if needed. |

If the file cannot be opened, the defaults are used. If it cannot be written, nothing is reported.

The `-config` path is used as given (relative to the current working directory): it is not searched for and gets no default extension.
The same file name is used for writing when the game quits.

## Name and lookup of keys

- An option name is compared with the names in `dsda_config` with `strcmp` (`dsda_ConfigIDByName`): whole and case-sensitive. `Autorun` is not `autorun` and is ignored.
- A binding name is compared with the names in `input_defs` the same way (`strcmp`, in `M_LoadDefaults`).
- Each option has one entry; there are no aliases.

## Syntax

The file is read line by line (`fgets`, at most 32000 bytes per line).

| Part | Rule |
| --- | --- |
| Name | The first word of the line (`sscanf` `%79s`): up to 79 characters, up to the first white space. |
| Value | The rest of the line after the white space that follows the name, up to the end of the line. |
| Comments | A line whose name does not start with a letter or a digit is skipped. The game writes comments as `# ...`. |
| Empty lines, lines with a name only | Skipped. |
| Sections | None. The `# ...` headings that the game writes are comments. |

The value is read as:

| Value starts with | Read as |
| --- | --- |
| `"` | A string: the first and the last character of the value are removed (the last is meant to be the closing `"`). There are no escapes. |
| `0x` (lower-case `x`) | A hexadecimal number, read as unsigned 32 bits and stored as a signed `int`, so `0xFFFFFFFF` is -1. |
| Anything else | A number read with `sscanf` `%i`: decimal, `0X...` hexadecimal, or octal with a leading `0`. Text after the number is ignored. |

A binding (a name from `input_defs`) has its own value syntax, described below.

Example (shortened; the game pads the names to one width, but any white space works):

```
# Doom config file
# Format:
# variable   value

# System settings
process_priority                     0

# Misc settings
vanilla_keymap                       0
...
snd_midiplayer                       "fluidsynth"
...
input_forward                        119 2 -1 | 119 2 -1 | 119 2 -1
```

## Writing

`M_SaveDefaults` writes, in this order:

1. Three comment lines: `# Doom config file`, `# Format:`, `# variable   value`.
2. For each entry of `cfg_defs`: a heading as an empty line and `# <heading>`, or an option as `<name> <value>`. Numbers are written in decimal (`%i`), strings in double quotes (`"%s"`). The name is padded with spaces to the length of the longest option name (or of the longest binding name, if that is longer and under 80 characters).
3. An empty line, then one line per binding (`input_defs` order).

The value written is the option's persistent value: changes made with `-assign` or the console's `assign` are not saved, while `-update` and `update` are.
The file is rewritten from the tables, so comments, unknown names and the order of the old file are not kept.

## Validation

| Case | Behaviour |
| --- | --- |
| Unknown name | The line is ignored, without a message. |
| String value for a number option, or number for a string option | The line is ignored; the option keeps its value. |
| Number that cannot be read | The option is set to 0 (then limited to its range, below). |
| Number above the option's range | The upper limit is used. |
| Number below the range | The default if the number is -1, otherwise the lower limit (`dsda_ConstrainIntConfig`). Where the range itself starts at -1 (`max_player_corpse`, `mus_portmidi_reverb_level`, `mus_portmidi_chorus_level`), -1 is kept and has the meaning given in the table. |
| Odd number for an option that must be even (`ConfigFlag::Even`) | The default. |
| The same name twice | The later line wins. |

The ranges and defaults are in `dsda_config`; the [tables below](#options) list them.
Strict mode (`dsda_strict_mode` while a demo is recorded) does not change the file: some options then read as a fixed value or within a smaller range (`dsda_IntConfig`), shown in the "Strict mode" column.

`-assign key=value` and `-update key=value` (`dsda_ParseConfigArg`) are stricter than the file: an unknown name, a missing `=` or a number with trailing text stops the game with a fatal error.

## Bindings

Each name in `input_defs` (`input_forward`, ...) holds one binding for each of the `DsdaInputProfileCount` (3) input profiles; `input_profile` selects the profile in use.
The value is one group per profile, separated by `|`:

```
<keys> <mouse button> <controller button> | <keys> <mouse button> <controller button> | ...
```

| Part | Format | Meaning |
| --- | --- | --- |
| Keys | Decimal numbers separated by `,` (no spaces), or `0` for none | [Key codes](#key-codes). Codes outside 1 to 511 and repeated codes are ignored; reading the list stops at the first part that is not a number. |
| Mouse button | Decimal number | A [mouse button number](#mouse-buttons), 0 to 7 (`MaxMouseButtons` is 8), -1 for none. Other values are ignored. |
| Controller button | Decimal number | A [controller button code](#controller-buttons), 0 to 22 (`MaxJoyButtons` is 23), -1 for none. Other values are ignored. |

Reading (`M_LoadDefaults`): for each group, `sscanf` `%79s %d %d` must read all three parts, or reading stops and the remaining profiles keep their defaults.
A group that is read replaces that profile's binding: the keys, mouse button and controller button are cleared first.
Before the file is read, every profile gets the default binding from `input_defs`.

The game writes each list in the order the keys were bound, numbers in decimal (`%i`); it reads them with `%d`, so a writer must use decimal too (no `0x`).

### Key codes

A key code is the `KeyCode` (`doomdef.hpp`) the game makes from an SDL key event (`I_TranslateKey`, `SDL/i_video.cpp`):

- The keys that `I_TranslateKey` lists (Tab, Enter, Escape, Backspace, the arrows, F1 to F12, the editing keys, the keypad, Shift, Ctrl, Alt, Caps Lock, Print Screen, Scroll Lock, Pause) get their code below. Left and right Shift, Ctrl and Alt share one code each.
- Any other key keeps its SDL key symbol (`SDL_Keycode`, the `default` case) as its code. For the printable ASCII keys that is their character, in lower case (`w` is 119); the codes 33 to 126 below are SDL's symbols, so which key gives them depends on the keyboard layout. Codes of 512 and above are dropped, both when bound (`dsda_InputAddSpecificKey`) and when pressed (`dsda_InputTrackKeyDown`), so such keys cannot be used. A symbol below 512 that is not in the table is kept as it is and may equal one of the codes below.
- With `vanilla_keymap` 1 the key's position is used instead (`VanillaTranslateKey`): a key gets the code of the key in that place on a US keyboard; keys with no such place fall back to the SDL key symbol.
- The mouse wheel gives key codes, not mouse buttons: each step is a press and a release of `MouseWheelUp`, `MouseWheelDown`, `MouseWheelLeft` or `MouseWheelRight`.

Generated from `KeyCode` and `M_GetKeyString` (`m_menu.cpp`), sorted by code.
"Menu shows" is the text of the key in the binding menus (letters are drawn in upper case; `JUNK` is what the menu shows for a code it has no name for).
`AsciiCount` (128) and `Count` (512) are bounds, not keys.

| Key (`KeyCode`) | Code | Menu shows | Note |
| --- | --- | --- | --- |
| `None` | 0 | `NONE` | No key. Written as the whole key list `0`; never stored in a list. |
| `Tab` | 9 | `TAB` |  |
| `Enter` | 13 | `ENTR` |  |
| `Escape` | 27 | `ESC` |  |
| `Space` | 32 | `SPAC` |  |
| `Exclamation` | 33 | `!` |  |
| `Quote` | 34 | `"` |  |
| `Hash` | 35 | `#` |  |
| `Dollar` | 36 | `$` |  |
| `Percent` | 37 | `%` |  |
| `Ampersand` | 38 | `&` |  |
| `Apostrophe` | 39 | `'` |  |
| `LeftParen` | 40 | `(` |  |
| `RightParen` | 41 | `)` |  |
| `Asterisk` | 42 | `*` |  |
| `Plus` | 43 | `+` |  |
| `Comma` | 44 | `<` |  |
| `Minus` | 45 | `-` |  |
| `Period` | 46 | `>` |  |
| `Slash` | 47 | `/` |  |
| `Digit0` | 48 | `0` |  |
| `Digit1` | 49 | `1` |  |
| `Digit2` | 50 | `2` |  |
| `Digit3` | 51 | `3` |  |
| `Digit4` | 52 | `4` |  |
| `Digit5` | 53 | `5` |  |
| `Digit6` | 54 | `6` |  |
| `Digit7` | 55 | `7` |  |
| `Digit8` | 56 | `8` |  |
| `Digit9` | 57 | `9` |  |
| `Colon` | 58 | `:` |  |
| `Semicolon` | 59 | `;` |  |
| `Less` | 60 | `<` |  |
| `Equals` | 61 | `+` |  |
| `Greater` | 62 | `>` |  |
| `Question` | 63 | `?` |  |
| `At` | 64 | `@` |  |
| `LeftBracket` | 91 | `[` |  |
| `Backslash` | 92 | `\` |  |
| `RightBracket` | 93 | `]` |  |
| `Caret` | 94 | `^` |  |
| `Underscore` | 95 | `_` |  |
| `Grave` | 96 | `` ` `` |  |
| `A` | 97 | `a` |  |
| `B` | 98 | `b` |  |
| `C` | 99 | `c` |  |
| `D` | 100 | `d` |  |
| `E` | 101 | `e` |  |
| `F` | 102 | `f` |  |
| `G` | 103 | `g` |  |
| `H` | 104 | `h` |  |
| `I` | 105 | `i` |  |
| `J` | 106 | `j` |  |
| `K` | 107 | `k` |  |
| `L` | 108 | `l` |  |
| `M` | 109 | `m` |  |
| `N` | 110 | `n` |  |
| `O` | 111 | `o` |  |
| `P` | 112 | `p` |  |
| `Q` | 113 | `q` |  |
| `R` | 114 | `r` |  |
| `S` | 115 | `s` |  |
| `T` | 116 | `t` |  |
| `U` | 117 | `u` |  |
| `V` | 118 | `v` |  |
| `W` | 119 | `w` |  |
| `X` | 120 | `x` |  |
| `Y` | 121 | `y` |  |
| `Z` | 122 | `z` |  |
| `LeftBrace` | 123 | `{` |  |
| `Pipe` | 124 | `\|` |  |
| `RightBrace` | 125 | `}` |  |
| `Tilde` | 126 | `~` |  |
| `Backspace` | 127 | `BACK` | Also the ASCII code of Delete, but the Delete key gives `Delete`. |
| `Ctrl` | 157 | `CTRL` | Left and right key. |
| `LeftArrow` | 172 | `LARR` |  |
| `UpArrow` | 173 | `UARR` |  |
| `RightArrow` | 174 | `RARR` |  |
| `DownArrow` | 175 | `DARR` |  |
| `Shift` | 182 | `SHFT` | Left and right key. |
| `Alt` | 184 | `ALT` | Left and right key; with `vanilla_keymap` also the GUI (Windows/Command) keys. |
| `CapsLock` | 186 | `CAPS` |  |
| `F1` | 187 | `F1` |  |
| `F2` | 188 | `F2` |  |
| `F3` | 189 | `F3` |  |
| `F4` | 190 | `F4` |  |
| `F5` | 191 | `F5` |  |
| `F6` | 192 | `F6` |  |
| `F7` | 193 | `F7` |  |
| `F8` | 194 | `F8` |  |
| `F9` | 195 | `F9` |  |
| `F10` | 196 | `F10` |  |
| `NumLock` | 197 | `JUNK` | Only with `vanilla_keymap` 1: `I_TranslateKey` does not list Num Lock, so it otherwise keeps its SDL key symbol. |
| `ScrollLock` | 198 | `SCRL` |  |
| `Home` | 199 | `HOME` |  |
| `Delete` | 200 | `DEL` |  |
| `PageUp` | 201 | `PGUP` |  |
| `End` | 207 | `END` |  |
| `PageDown` | 209 | `PGDN` |  |
| `Insert` | 210 | `INST` |  |
| `F11` | 215 | `F11` |  |
| `F12` | 216 | `F12` |  |
| `Mouse1` | 224 | `JUNK` | Never produced: mouse buttons use the mouse button number. |
| `Mouse2` | 225 | `JUNK` | Never produced: mouse buttons use the mouse button number. |
| `Mouse3` | 226 | `JUNK` | Never produced: mouse buttons use the mouse button number. |
| `MouseWheelUp` | 235 | `MWUP` | A wheel step: a press and release of this key. |
| `MouseWheelDown` | 236 | `MWDN` | A wheel step: a press and release of this key. |
| `MouseWheelLeft` | 237 | `MWLT` | A wheel step: a press and release of this key. |
| `MouseWheelRight` | 238 | `MWRT` | A wheel step: a press and release of this key. |
| `PrintScreen` | 254 | `PRSC` |  |
| `Pause` | 255 | `PAUS` |  |
| `KeypadEnter` | 269 | `PADE` | `0x100 + Enter`. |
| `KeypadMultiply` | 298 | `PAD*` |  |
| `KeypadPlus` | 299 | `PAD+` |  |
| `KeypadMinus` | 301 | `PAD-` |  |
| `KeypadPeriod` | 302 | `PAD.` |  |
| `KeypadDivide` | 303 | `PAD/` |  |
| `Keypad0` | 304 | `PAD0` |  |
| `Keypad1` | 305 | `PAD1` |  |
| `Keypad2` | 306 | `PAD2` |  |
| `Keypad3` | 307 | `PAD3` |  |
| `Keypad4` | 308 | `PAD4` |  |
| `Keypad5` | 309 | `PAD5` |  |
| `Keypad6` | 310 | `PAD6` |  |
| `Keypad7` | 311 | `PAD7` |  |
| `Keypad8` | 312 | `PAD8` |  |
| `Keypad9` | 313 | `PAD9` |  |

### Mouse buttons

The mouse button number is a bit of the mouse state that `I_SDLtoDoomMouseState` (`SDL/i_video.cpp`) builds from SDL's buttons; the menu shows it as `MB` and the number plus one.

| Number | SDL button (`SDL_BUTTON(n)`) | Menu shows |
| --- | --- | --- |
| 0 | 1 (left) | `MB1` |
| 1 | 3 (right) | `MB2` |
| 2 | 2 (middle) | `MB3` |
| 3 | 6 | `MB4` |
| 4 | 7 | `MB5` |
| 5 | 4 | `MB6` |
| 6 | 5 | `MB7` |
| 7 | 8 | `MB8` |

The wheel is not a mouse button (see [Key codes](#key-codes)).
The key codes `Mouse1` to `Mouse3` are never produced.

### Controller buttons

The controller button code is the `GameControllerButton` (`dsda/game_controller.hpp`), which has SDL's `SDL_GameControllerButton` numbers for 0 to 20 (`dsda_PollGameControllerButtons`).
The two triggers, which are axes in SDL, are added as buttons 21 and 22.
The sticks have no code: the left stick always moves and the right stick always looks (swapped by `swap_analogs`), so they cannot be bound.
Only one controller is used, chosen by `use_game_controller`.

| Code | `GameControllerButton` | Menu shows | Note |
| --- | --- | --- | --- |
| 0 | `A` | `pad a` |  |
| 1 | `B` | `pad b` |  |
| 2 | `X` | `pad x` |  |
| 3 | `Y` | `pad y` |  |
| 4 | `Back` | `pad back` |  |
| 5 | `Guide` | `pad guide` |  |
| 6 | `Start` | `pad start` |  |
| 7 | `Leftstick` | `lstick` |  |
| 8 | `Rightstick` | `rstick` |  |
| 9 | `Leftshoulder` | `pad l` |  |
| 10 | `Rightshoulder` | `pad r` |  |
| 11 | `DpadUp` | `dpad u` |  |
| 12 | `DpadDown` | `dpad d` |  |
| 13 | `DpadLeft` | `dpad l` |  |
| 14 | `DpadRight` | `dpad r` |  |
| 15 | `Misc1` | `misc 1` |  |
| 16 | `Paddle1` | `paddle 1` |  |
| 17 | `Paddle2` | `paddle 2` |  |
| 18 | `Paddle3` | `paddle 3` |  |
| 19 | `Paddle4` | `paddle 4` |  |
| 20 | `Touchpad` | `touchpad` |  |
| 21 | `Triggerleft` | `pad lt` | The left trigger axis past `left_trigger_deadzone`. |
| 22 | `Triggerright` | `pad rt` | The right trigger axis past `right_trigger_deadzone`. |

## Variants

The file and its options are the same for Doom, Heretic and Hexen.
Options and bindings for one game only (for example `input_hexen_arti_*`) are stored by all of them.

## Options

25 options are read but never written (they are in `dsda_config` but not in `cfg_defs`).
A line for one of them in the file is read at startup like any other, but it is gone after the game writes the file:

| Key | Type | Range | Default | Strict mode | Meaning |
| --- | --- | --- | --- | --- | --- |
| `game_speed` | int | 3 to 10000 | 100 | fixed to 100 | Game speed in percent of normal (`dsda/time.cpp`). `-game_speed` sets it after the file is read; `input_speed_up`, `input_speed_down` and `input_speed_default` change it. |
| `dsda_strict_mode` | int | 0 to 1 | 1 |  | Strict mode while a demo is recorded (`dsda_StrictMode`). `input_strict_mode` toggles it. Commented out in `cfg_defs` as "Do not persist". |
| `mapcolor_pickup` | int | 0 to 255 | 112 |  | Automap colour of things that can be picked up but do not count as items (`MobjFlag::Special`). |
| `dsda_pistol_start` | int | 0 to 1 | 0 |  | Pistol start on each level, outside demo recording and playback (`dsda_ResetGameModifiers`). Set to 1 at startup by `-pistolstart` or `dsda_always_pistol_start`. |
| `dsda_respawn_monsters` | int | 0 to 1 | 0 |  | Respawning monsters outside demos (`respawnparm`); set to 1 at startup by `-respawn`. In a demo `-respawn` is used instead. |
| `dsda_fast_monsters` | int | 0 to 1 | 0 |  | Fast monsters outside demos (`fastparm`); set to 1 by `-fast`. |
| `dsda_no_monsters` | int | 0 to 1 | 0 |  | No monsters outside demos (`nomonsters`); set to 1 by `-nomonsters`. |
| `dsda_coop_spawns` | int | 0 to 1 | 0 |  | Co-op things in single player outside demos (`coop_spawns`); set to 1 by `-coop_spawns`. |
| `dsda_skill_spawn_filter` | int | 0 to 2 | 1 |  | "Thing Spawns". The custom skill: which things appear; 0 those of skill 1, 1 of skill 3, 2 of skill 4. This and the following `dsda_skill_` options are the custom skill of the skill menu (`dsda_UpdateCustomSkill`); they take effect when a game is started from its page. |
| `dsda_skill_coop_spawns` | int | 0 to 1 | 0 |  | "Multiplayer Spawns". The custom skill: also the multiplayer things. |
| `dsda_skill_ammo_factor` | int | 0 to 4 | 1 |  | "Ammo Pickups %". The custom skill: ammo from pickups; 0 half, 1 default, 2 one and a half times, 3 double, 4 four times. |
| `dsda_skill_damage_factor` | int | 0 to 4 | 1 |  | "Damage to Player". The custom skill; values as `dsda_skill_ammo_factor`. |
| `dsda_skill_armor_factor` | int | 0 to 4 | 1 |  | "Armor Pickups %". The custom skill; values as `dsda_skill_ammo_factor`. |
| `dsda_skill_health_factor` | int | 0 to 4 | 1 |  | "Health Pickups %". The custom skill; values as `dsda_skill_ammo_factor`. |
| `dsda_skill_monster_health_factor` | int | 0 to 4 | 1 |  | "Monster Health". The custom skill; values as `dsda_skill_ammo_factor`. |
| `dsda_skill_friend_health_factor` | int | 0 to 4 | 1 |  | "Friend Health". The custom skill; values as `dsda_skill_ammo_factor`. |
| `dsda_skill_respawn_monsters` | int | 0 to 1 | 0 |  | "Respawn Monsters". The custom skill: monsters come back after `dsda_skill_respawn_time`. |
| `dsda_skill_respawn_time` | int | 1 to 32 | 12 |  | "Respawn Time". The custom skill: seconds until a dead monster can come back. |
| `dsda_skill_no_monsters` | int | 0 to 1 | 0 |  | "No Monsters". The custom skill. |
| `dsda_skill_fast_monsters` | int | 0 to 1 | 0 |  | "Fast Monsters". The custom skill. |
| `dsda_skill_aggressive_monsters` | int | 0 to 1 | 0 |  | "Aggressive Monsters". The custom skill: monsters attack without the delay after they wake up. |
| `dsda_skill_easy_brain` | int | 0 to 1 | 0 |  | "Slow Spawn-Cube Spitter". The custom skill, only Doom: the Icon of Sin shoots only every other cube. |
| `dsda_skill_auto_use_health` | int | 0 to 1 | 0 |  | "Auto Use Health". The custom skill, only Heretic and Hexen: health artifacts are used by themselves when damage would kill the player. |
| `dsda_skill_no_pain` | int | 0 to 1 | 0 |  | "Disable Pain States". The custom skill: monsters do not flinch. |
| `show_alive_monsters` | int | 0 to 2 | 0 | fixed to 0 | OpenGL only: 1 draws living monsters through walls, pulsing; 2 does the same and hides every other thing. `input_showalive` cycles it. |

The tables below were generated from `cfg_defs` (`m_misc.cpp`) and `dsda_config` (`dsda/configuration.cpp`) by a script; the code is the reference if they differ.
They follow the order and headings of the written file.
"Meaning" starts with the text of the option in the settings menus (`m_menu.cpp`), in quotes; for a choice it also lists the value of each entry, and for a few options the toggle key's message is given instead. What follows says what the value does, from the code that reads it (the function named is where to look).
An option with no menu entry has no quoted text: its meaning was derived from the code that reads `ConfigId::<Name>` with `dsda_IntConfig` or `dsda_StringConfig`, or through the variable bound to it in `dsda_config` (the function named is where to look).
Ranges and defaults that the code writes as a name are given as the number (computed with Clang on x86-64 Linux, in a build without SDL2_image) and the name.
"Strict mode" is the value or range used while strict mode is on.

### System settings

| Key | Type | Range | Default | Strict mode | Meaning |
| --- | --- | --- | --- | --- | --- |
| `process_priority` | int | 0 to 2 | 0 |  | Windows only (`I_SetProcessPriority`): priority class of the process, 0 unchanged, 1 high, 2 realtime. Ignored elsewhere. |

### Misc settings

| Key | Type | Range | Default | Strict mode | Meaning |
| --- | --- | --- | --- | --- | --- |
| `vanilla_keymap` | int | 0 to 1 | 0 |  | 1: keys are read by their position on a US keyboard (the SDL scancode, as vanilla Doom did; `VanillaTranslateKey`) instead of by the symbol the layout gives them. The key codes are the same. |
| `menu_background` | int | 0 to 2 | 1 |  | "Menu Background"; 0 Off, 1 Dark, 2 Texture. Background of the menu screens: 0 none, 1 darkens the screen behind the options and setup menus (`fadeBG`), 2 draws a flat behind the menu screens that have one (`M_DrawBackground`). |
| `max_player_corpse` | int | -1 to 2147483647 (`INT_MAX`) | 32 | fixed to 32 | How many player corpses stay on the map (`A_AddPlayerCorpse`); when one more dies, the oldest is removed. 0 removes each corpse at once, -1 keeps all of them. Read at the start of each level. |
| `flashing_hom` | int | 0 to 1 | 0 |  | Fill the view with flashing red before drawing it, so that holes in the map ("hall of mirrors") show. The `tnthom` cheat toggles it. |
| `demo_smoothturns` | int | 0 to 1 | 0 |  | "Smooth Playback". During demo playback (not while recording), the view turns by the average of the last `demo_smoothturnsfactor` tics' turning instead of by each tic's turn (`R_SmoothPlaying_Add`). Only the view is smoothed; the game is not changed. |
| `demo_smoothturnsfactor` | int | 1 to 16 (`SMOOTH_PLAYING_MAXFACTOR`) | 6 |  | "Smooth Playback Factor". Number of tics averaged by `demo_smoothturns`. |
| `screenshot_dir` | string |  | `""` |  | Directory for screenshots when `-shotdir` is not given. Empty or not writable: the configuration directory on Windows, the current directory elsewhere. |
| `startup_delay_ms` | int | 0 to 1000 | 0 |  | Milliseconds to wait before the main loop starts (`D_DoomLoop`). |
| `show_endoom` | int | 0 to 2 | 0 |  | "Endoom Screen"; 0 Off, 1 On, 2 Smart. ENDOOM text screen at exit (`dsda_CacheEndoom`): the `ENDBOOM` or else `ENDOOM` lump in Doom, `ENDTEXT` in Heretic, never in Hexen, and not when `-record`, `-recordfromto`, `-playdemo`, `-timedemo` or `-fastdemo` is given. 0 never; 1 always; 2 not when the lump comes from the IWAD while a PWAD has maps. |
| `export_endoom` | int | 0 to 1 | 0 |  | Where the ENDOOM screen is shown at exit (`dsda_DumpEndoom`): 0 in a window, 1 as coloured text on the terminal (the log). |
| `ansi_endoom` | int | 0 to 2 | 0 |  | Characters of the terminal ENDOOM (`export_endoom` 1; `dsda_TerminalEndoom`): 2 converts them from code page 437 to UTF-8; 0 and 1 both write the raw code page 437 bytes, because the code only tests for 2. Colours are ANSI escape codes either way. |
| `quit_sounds` | int | 0 to 1 | 0 |  | Play one of eight quit sounds, picked by `gametic`, after the quit prompt is confirmed (not in a net game or with `-nosfx`). |
| `announce_map` | int | 0 to 1 | 0 |  | "Announce Map On Entry". At the start of each new map, show its title, with "by" and the author when the map has one (`HU_AnnounceMap`), as an alert that shows even with `show_messages` 0. |

### Game settings

| Key | Type | Range | Default | Strict mode | Meaning |
| --- | --- | --- | --- | --- | --- |
| `default_compatibility_level` | int | 0 to 21 (`CompLevel::Mbf21`) | 21 (`CompLevel::Mbf21`) |  | "Default compatibility level". The complevel of a new game when there is no `-complevel`, no `COMPLVL` lump (outside demo playback), and the map is not in the ZDoom format (always 21) or Heretic or Hexen (always 0) (`G_ReloadDefaults`, `dsda_CompatibilityLevel`). Demos use their own. Numbers and names in [Compatibility levels](#compatibility-levels). |
| `default_skill` | int | 1 to 5 | 4 |  | "Default skill level"; 1 ITYTD, 2 HNTR, 3 HMP, 4 UV, 5 NM. Skill of a new game started from the command line without `-skill`, and the skill first selected in the new game menu. The value is the menu position, 1 to 5; the game uses it minus 1. |
| `weapon_attack_alignment` | int | 0 to 3 | 0 | fixed to 0 | "Weapon Attack Alignment"; 0 OFF, 1 HORIZONTAL, 2 CENTERED, 3 BOBBING. Weapon sprite while firing (`R_DrawPSprite`): 0 drawn where the attack frames put it; 1 centred horizontally; 2 centred horizontally and vertically (not while raising or lowering); 3 keeps bobbing as when walking. Not used with `dsda_weaponbob_pct` 0. |
| `sts_colored_numbers` | int | 0 to 1 | 0 |  | "Colored Numbers". Doom status bar (and the HUD's status-bar digits): draw health and the ready ammo in colours by amount (bands set by `hud_health_*` and `hud_ammo_*`) and armour by its type, instead of the plain red digits. |
| `sts_pct_always_gray` | int | 0 to 1 | 0 |  | "Gray %". Draw the `%` signs of the Doom status bar in grey, whatever the colour of the number. |
| `sts_traditional_keys` | int | 0 to 1 | 0 |  | "Single Key Display". Doom status bar, when the player has both the keycard and the skull key of one colour: 1 shows only the skull key, 0 a combined icon of both (`ST_updateWidgets`). |
| `sts_solid_bg_color` | int | 0 to 1 | 0 |  | "Solid Color Background". When the status bar is narrower than the screen (wide screens), fill the space beside it with one colour taken from the status bar graphic (`R_FillBackColor`) instead of the tiled flat. |
| `show_messages` | int | 0 to 1 | 1 |  | "Show Messages". Show game messages (pickups, toggles and the like; `dsda_AddMessage`, `dsda_AddPlayerMessage`). Alerts and messages that cannot be turned off still show. |
| `autorun` | int | 0 to 1 | 1 |  | "Auto Run (toggle key)". Always run; holding `input_speed` then walks (`G_BuildTiccmd`). Also doubles the automap pan and zoom speed. |
| `deh_apply_cheats` | int | 0 to 1 | 1 |  | Apply the cheat code changes of DeHackEd files (never with `-nocheats`). |
| `movement_strafe50` | int | 0 to 1 | 0 | fixed to 0 | "Permanent Strafe50". Strafe as fast as running forward (SR50) whenever strafing, as with the strafe-on-turn trick of vanilla Doom (`G_SetSpeed`, `G_BuildTiccmd`). |
| `movement_strafe50onturns` | int | 0 to 1 | 0 | fixed to 0 | "Strafe50 On Turns". With `movement_strafe50` 1: 0 limits the sideways speed to the normal running strafe while turning without the strafe key; 1 keeps full SR50 then too. |
| `movement_shorttics` | int | 0 to 1 | 0 |  | Turn with the coarse angles of a demo without long tics while not recording, as `-shorttics` does. |

#### Compatibility levels

The values of `default_compatibility_level`, from the `CompLevel` enum (`doomtype.hpp`), with the name the game prints (`comp_lev_str`, `g_game.cpp`) and the text of the menu choice (`gen_compstrings`, `m_menu.cpp`).
Every value from 0 to 21 is accepted; a number outside the range is limited as in [Validation](#validation).
18 to 20 are unused places: they have no name, the menu shows `~`, and no code treats them apart (the game compares levels by number, so they act between 17 and 21).
Recording a demo at 10, 12 or 18 to 20 stops the game with a fatal error ("compatibility level unrecognised", `G_BeginRecording`).
`-complevel` also accepts -1, for 21, and some names (`dsda_CompatibilityLevel`); the file takes numbers only.

| Value | `CompLevel` | Name (`comp_lev_str`) | Menu text |
| --- | --- | --- | --- |
| 0 | `Doom12` | Doom v1.2 | Doom v1.2 |
| 1 | `Doom1666` | Doom v1.666 | Doom v1.666 |
| 2 | `Doom219` | Doom/Doom2 v1.9 | Doom/2 v1.9 |
| 3 | `Ultdoom` | Ultimate Doom/Doom95 | Ultimate Doom |
| 4 | `Finaldoom` | Final Doom | Final Doom |
| 5 | `Dosdoom` | early DosDoom | DosDoom |
| 6 | `Tasdoom` | TASDoom | TASDoom |
| 7 | `BoomCompatibility` | "boom compatibility" | Boom's vanilla |
| 8 | `Boom201` | boom v2.01 | Boom v2.01 |
| 9 | `Boom202` | boom v2.02 | Boom |
| 10 | `Lxdoom1` | lxdoom v1.3.2+ | LxDoom |
| 11 | `Mbf` | MBF | MBF |
| 12 | `Prboom1` | PrBoom 2.03beta | PrBoom 2.03b |
| 13 | `Prboom2` | PrBoom v2.1.0-2.1.1 | PrBoom 2.1.x |
| 14 | `Prboom3` | PrBoom v2.1.2-v2.2.6 | PrBoom 2.2.x |
| 15 | `Prboom4` | PrBoom v2.3.x | PrBoom 2.3.x |
| 16 | `Prboom5` | PrBoom 2.4.0 | PrBoom 2.4.0 |
| 17 | `Prboom6` | Current PrBoom | Latest PrBoom+ |
| 18 | `Placeholder18` | (empty) | ~ |
| 19 | `Placeholder19` | (empty) | ~ |
| 20 | `Placeholder20` | (empty) | ~ |
| 21 | `Mbf21` | MBF21 | MBF21 |

### Sound settings

| Key | Type | Range | Default | Strict mode | Meaning |
| --- | --- | --- | --- | --- | --- |
| `pitched_sounds` | int | 0 to 1 | 0 |  | "Enable v1.1 Pitch Effects". Give each sound effect a random change of pitch, as Doom v1.1 did (`I_StartSound`, `S_StartSoundAtVolume`). The `tntpitch` cheat toggles it. |
| `full_sounds` | int | 0 to 1 | 0 |  | "Disable Sound Cutoffs". Sounds are not cut off when their thing is removed, and monster sight sounds are not interrupted by the monster's next sound (`S_UnlinkSound`). |
| `snd_samplerate` | int | 11025 to 48000 | 44100 |  | Sound output rate in Hz. Read once, when sound starts. |
| `snd_samplecount` | int | 0 to 8192 | 0 |  | Sound buffer size in samples at 11025 Hz, scaled to `snd_samplerate`. Below 32 (so the default 0): the largest power of two not above `snd_samplerate / 35`. Read once. |
| `sfx_volume` | int | 0 to 15 | 8 |  | "SFX Volume". Sound effect volume, 0 (silent) to 15 (loudest). |
| `music_volume` | int | 0 to 15 | 8 |  | "Music Volume". Music volume, 0 (silent) to 15 (loudest); SDL_mixer music gets 8 times the value (`I_ResetMusicVolume`). |
| `mus_pause_opt` | int | 0 to 2 | 1 |  | Music while the game is paused: 0 stops it (the song restarts on resume), 1 pauses it, 2 lets it play. |
| `snd_channels` | int | 1 to 32 (`MaxSoundChannels`) | 32 |  | "Number of Sound Channels". Most sound effects that play at once. When all are busy, a new sound takes the channel of a sound with a lower score (priority and volume) or is not played (`S_getChannel`). |
| `snd_midiplayer` | string |  | `"fluidsynth"` |  | "Preferred MIDI player". `fluidsynth`, `opl` or `portmidi` (case-insensitive) is tried first for MIDI music; another value keeps the built-in order. |
| `snd_mididev` | string |  | `""` |  | PortMidi output device: the last device whose `<interface>:<name>` (cut to 63 bytes) contains this text, case-sensitive (`strstr`, in `pm_init`). Empty or no match: the default output device. |
| `snd_soundfont` | string |  | `""` |  | SoundFont file for FluidSynth, found like other files, with `.sf2` added when needed (`I_FindFile2`). Empty or failing to load: the `SNDFONT` lump. Not used when a WAD other than `dsda-doom.wad` has a `SNDFONT` lump. |
| `snd_device` | string |  | `"Default"` |  | "Audio Output Device". The name of the sound device to use, ignoring case; the names come from SDL when the game starts, so a device plugged in later needs a restart. `Default`, or a name that does not exist (the setting is then back to `Default` for the session), uses the system's default device, and so does a device that cannot be opened (`I_OpenAudioDevice`). |
| `mus_fluidsynth_chorus` | int | 0 to 1 | 0 |  | FluidSynth chorus on (`synth.chorus.active`). |
| `mus_fluidsynth_reverb` | int | 0 to 1 | 0 |  | FluidSynth reverb on (`synth.reverb.active`). |
| `mus_fluidsynth_gain` | int | 0 to 1000 | 50 |  | FluidSynth `synth.gain`, in hundredths (50 is 0.5). |
| `mus_fluidsynth_chorus_depth` | int | 0 to 10000 | 500 |  | FluidSynth `synth.chorus.depth`, in hundredths; only with `mus_fluidsynth_chorus` 1. |
| `mus_fluidsynth_chorus_level` | int | 0 to 1000 | 35 |  | FluidSynth `synth.chorus.level`, in hundredths; only with `mus_fluidsynth_chorus` 1. |
| `mus_fluidsynth_reverb_damp` | int | 0 to 1000 | 40 |  | FluidSynth `synth.reverb.damp`, in hundredths; only with `mus_fluidsynth_reverb` 1. |
| `mus_fluidsynth_reverb_level` | int | 0 to 1000 | 15 |  | FluidSynth `synth.reverb.level`, in hundredths; only with `mus_fluidsynth_reverb` 1. |
| `mus_fluidsynth_reverb_width` | int | 0 to 10000 | 400 |  | FluidSynth `synth.reverb.width`, in hundredths; only with `mus_fluidsynth_reverb` 1. |
| `mus_fluidsynth_reverb_room_size` | int | 0 to 1000 | 60 |  | FluidSynth `synth.reverb.room-size`, in hundredths; only with `mus_fluidsynth_reverb` 1. |
| `mus_opl_gain` | int | 0 to 1000 | 50 |  | Not used: no code reads it. |
| `mus_opl_opl3mode` | int | 0 to 1 | 1 |  | OPL music player: 1 uses OPL3 mode, with twice the voices and stereo panning (`I_OPL_InitMusic`, `OPL_Init`); 0 the OPL2 voices only. |
| `mus_portmidi_reset_type` | string |  | `"gm"` |  | Reset sent to the PortMidi device before playing (`init_reset_buffer`): `gs`, `gm`, `gm2` or `xg` (case-insensitive) send that SysEx reset; any other value (such as `none`) sends controller resets instead. |
| `mus_portmidi_reset_delay` | int | 0 to 2000 | 0 |  | Milliseconds to wait after a reset before the first event of a song, for slow hardware synthesisers. |
| `mus_portmidi_filter_sysex` | int | 0 to 1 | 1 |  | 1: SysEx messages in songs are not sent to the device. |
| `mus_portmidi_reverb_level` | int | -1 to 127 | -1 |  | Reverb send (controller 91) set on every channel at each reset, 0 to 127. -1: not sent after a SysEx reset; with no SysEx reset type, 40 is sent. |
| `mus_portmidi_chorus_level` | int | -1 to 127 | -1 |  | Chorus send (controller 93) set on every channel at each reset, 0 to 127. -1: not sent after a SysEx reset; with no SysEx reset type, 0 is sent. |

### Video settings

| Key | Type | Range | Default | Strict mode | Meaning |
| --- | --- | --- | --- | --- | --- |
| `videomode` | string |  | `"Software"` |  | "Video mode"; one of `Software`, `OpenGL`. `OpenGL` or `gl` (case-insensitive) selects the OpenGL renderer; any other text the software renderer (`I_GetModeFromString`). `-vidmode` overrides it. |
| `screen_resolution` | string |  | `"640x480"` |  | "Screen Resolution". `<width>x<height>` (`sscanf` `%dx%d`): the size of the game screen in pixels (`I_GetScreenResolution`). Unreadable: 640x480. `-width`, `-height` and `-geometry` override it for the session. |
| `custom_resolution` | string |  | `""` |  | One more entry for the menu's resolution list, `<width>x<height>` such as `1280x800` (`sscanf` `%4dx%4d`, so up to four digits each; `I_AppendCustomResolution`). Empty or unreadable: none. |
| `use_fullscreen` | int | 0 to 1 | 0 |  | "Fullscreen Video mode". Start in full screen instead of a window; `-fullscreen` and `-window` override it. |
| `exclusive_fullscreen` | int | 0 to 1 | 0 |  | "Exclusive Fullscreen". Software mode only: full screen changes the display's video mode (`SDL_WINDOW_FULLSCREEN`) instead of covering the desktop at its own resolution. |
| `render_vsync` | int | 0 to 1 | 0 |  | "Vertical Sync". Wait for the display's vertical refresh before showing a frame. Off during `-timedemo` and `-fastdemo`. |
| `uncapped_framerate` | int | 0 to 1 | 1 |  | "Uncapped FPS". Draw as many frames as possible, moving things smoothly between tics, instead of one frame per tic (35 per second; `movement_smooth`). Off with `-timedemo`, which runs one frame per tic. |
| `boom_translucent_sprites` | int | 0 to 2 | 1 | limited to 0 to 1 | "Translucent Sprites"; 0 Off, 1 Default, 2 w/ Vanilla. Translucency of the fireballs, plasma, BFG shots, puffs, teleport and item fog, and the invisibility, invulnerability and mega spheres (`deh_changeCompTranslucency`), unless a DeHackEd patch set their flags: 0 never; 1 at complevel 7 and above (unless `comp_translucency`); 2 also at complevels 0 to 6. Doom only. |
| `translucent_ghosts` | int | 0 to 1 | 0 | fixed to 0 | "Translucent Ghosts". Draw "ghost" monsters (resurrected from a crushed corpse, with no height or radius) translucent. |
| `screenblocks` | int | 10 to 11 | 10 |  | View size: 10 the view above the status bar, 11 the full screen (then `hud_displayed` chooses the HUD). The view size keys (`input_zoomin`, `input_zoomout`) change it. |
| `usegamma` | int | 0 to 4 | 0 |  | Gamma correction: the row of the `GAMMATBL` lump used, 0 (none) to 4. `input_gamma` cycles it. |
| `dsda_fps_limit` | int | 0 to 1000 | 0 |  | "FPS Limit". Most frames per second while the window has focus; 0: no limit (`dsda_LimitFPS`). Only with `uncapped_framerate` 1, and not with `-timedemo` or `-fastdemo`. |
| `dsda_background_fps_limit` | int | 0 to 1000 | 35 |  | "Background FPS Limit". Most frames per second while the window does not have focus, also with `uncapped_framerate` 0; 0: no limit. |
| `sdl_video_window_pos` | string |  | `""` |  | Window position, `<x>,<y>` in pixels (`sscanf` `%d,%d`). Empty or unreadable: centred on display `sdl_video_display_index`. |
| `sdl_video_display_index` | int | 0 to 10 | 0 |  | Display the window is centred on, counted from 0 as SDL numbers them. |
| `palette_ondamage` | int | 0 to 1 | 1 | fixed to 1 | "Change Palette On Pain". Doom: tint the screen red when hurt (`ST_doPaletteStuff`). |
| `palette_onbonus` | int | 0 to 1 | 1 | fixed to 1 | "Change Palette On Bonus". Doom: tint the screen gold when picking something up. |
| `palette_onpowers` | int | 0 to 1 | 1 | fixed to 1 | "Change Palette On Powers". Doom: the berserk red tint, the radiation suit green tint, and the inverted colours of invulnerability (`ST_doPaletteStuff`, `P_PlayerThink`). |
| `render_wipescreen` | int | 0 to 1 | 1 | fixed to 1 | "Wipe Screen Effect". Melt ("wipe") from one screen to the next, for example at the start of a level. In Heretic and Hexen strict mode does not force it on. |
| `render_screen_multiply` | int | 1 to 5 | 1 |  | The window is this many times the resolution. |
| `integer_scaling` | int | 0 to 1 | 0 |  | Software mode only: scale the image to the window by whole numbers only (`SDL_RenderSetIntegerScale`). |
| `render_aspect` | int | 0 to 4 | 0 |  | "Aspect Ratio"; 0 auto, 1 16:9, 2 16:10, 3 4:3, 4 5:4. Display aspect ratio the image is drawn for (`SetRatio`): 0 from the resolution (pixels are taken as square, or 5:6 at 320x200 and 640x400 or with `aspect_ratio_correction` 0); otherwise the ratio named, whatever the resolution. |
| `render_doom_lightmaps` | int | 0 to 1 | 0 |  | 1: 16 light levels, as vanilla Doom, instead of 32 (`LIGHTLEVELS`). |
| `fake_contrast_mode` | int | 0 (`FakeContrastMode::Off`) to 2 (`FakeContrastMode::Smooth`) | 1 (`FakeContrastMode::On`) |  | "Fake Contrast"; 0 Off, 1 Normal, 2 Smooth. Not in Hexen: walls running east-west are drawn 16 light units darker and walls running north-south 16 lighter (`R_AddContrast`), unless the sidedef turns it off. 0 none; 1 those two directions only; 2 also walls at other angles, in between by their angle. |
| `render_stretch_hud` | int | 0 (`PatchStretch::NotAdjusted`) to 2 (`PatchStretch::FitToWidth`) | 1 (`PatchStretch::DoomFormat`) |  | "Appearance"; 0 Not Adjusted, 1 Doom Format, 2 Fit to Width. How the menu, status bar and HUD graphics (made for 320x200) are fitted to the screen (`InitStretchParam`): 0 scaled by whole numbers (`render_patches_scalex`, `render_patches_scaley`) and centred; 1 stretched to the 4:3 area of the screen; 2 stretched to the full screen width. Below 320x200, 2 is used. |
| `render_patches_scalex` | int | 0 to 16 | 0 |  | Upper limit of the horizontal scale of the menu and status bar graphics; 0: the largest whole number that fits (`dsda_EvaluatePatchScale`). |
| `render_patches_scaley` | int | 0 to 16 | 0 |  | Upper limit of the vertical scale of the menu and status bar graphics; 0: the largest whole number that fits. |
| `render_stretchsky` | int | 0 to 1 | 1 |  | With free look, stretch skies 128 to 199 pixels tall so that their top shows when looking up (`R_InitSkyMap`). |
| `render_linearsky` | int | 0 to 1 | 0 |  | "Linear Sky Scrolling". Software renderer: choose the sky column in even steps across the screen (`linearskyangle`) instead of by the angle of each column, so the sky is not stretched at the edges. |
| `aspect_ratio_correction` | int | 0 to 1 | 1 |  | At the 320x200 and 640x400 resolutions, make the window 6/5 as tall, so that pixels have the shape of the original 4:3 screen. 0 also makes the renderer take the pixels of every resolution as 5:6 (`SetRatio`), which `render_aspect` 0 uses. |
| `allow_freelook` | int | 0 to 1 | 0 |  | "Enable Free Look". Mouse look: vertical mouse motion (and the right stick's) changes the view pitch, by `mouse_sensitivity_mlook`, instead of moving (`G_Responder`). The pitch is only sent where free aim is allowed (`dsda_FreeAim`, `G_BuildTiccmd`): outside demos, or in demos recorded with `-dsdademo`; elsewhere the vertical motion moves the player as without free look. A level's `UMAPINFO` can require or forbid it (`freeaim`). `input_mlook` toggles it. |
| `extra_level_brightness` | int | 0 to 4 | 0 | fixed to 0 | Light levels added to the whole view (`extralight`), 0 to 4. |

### OpenGL settings

| Key | Type | Range | Default | Strict mode | Meaning |
| --- | --- | --- | --- | --- | --- |
| `gl_render_multisampling` | int | 0 to 8, even | 0 |  | OpenGL anti-aliasing: number of samples, 0 (off), 2, 4, 6 or 8. |
| `gl_render_fov` | int | 20 to 160 | 90 |  | OpenGL horizontal field of view, in degrees. |
| `gl_skymode` | int | 0 (`SkyType::Auto`) to 3 (`SkyType::Count - 1`) | 0 (`SkyType::Auto`) |  | OpenGL sky (`SkyType`): 0 `Auto` (sky dome with free look, standard without), 1 `None`, 2 `Standard`, 3 `Skydome`. |
| `gl_health_bar` | int | 0 to 1 | 0 | fixed to 0 | "OpenGL Show Health Bars". OpenGL: draw a health bar above monsters (`gld_AddHealthBar`). |
| `gl_usevbo` | int | 0 to 1 | 1 |  | Use OpenGL vertex buffer objects when the driver has them. |
| `gl_fade_mode` | int | 0 to 2 | 0 |  | "OpenGL Light Fade"; 0 Normal, 1 Smooth, 2 TrueColor. OpenGL light fading by distance (`fade_mode` of the main shader, `glsl_PushMainShader`): 0 in bands, like the software colour maps; 1 blended between neighbouring bands; 2 computed per pixel in full colour. |

### Mouse settings

| Key | Type | Range | Default | Strict mode | Meaning |
| --- | --- | --- | --- | --- | --- |
| `use_mouse` | int | 0 to 1 | 1 |  | "Enable Mouse". Read the mouse; `-nomouse` turns it off. |
| `mouse_menu_navigation` | int | 0 to 1 | 1 |  | Use the mouse in the menus (`M_MouseResponder`), which also shows the pointer there. 0: the mouse does nothing in the menus, and in full screen the pointer stays hidden (`MouseShouldBeGrabbed`). The settings menus do not have it; it can only be changed in this file or in the console. |
| `mouse_stutter_correction` | int | 0 to 1 | 1 |  | "Mouse Stutter Correction". Smooth mouse motion between tics: the part of each reading that falls into the next tic, by the time elapsed, is held back and added to the next reading (`CorrectMouseStutter`). |
| `mouse_sensitivity_horiz` | int | 0 to 2147483647 (`INT_MAX`) | 10 |  | "Horizontal Sensitivity". Turning per count of horizontal mouse motion (after `dsda_mouse_acceleration`), in 1/65536 of a full turn; `dsda_fine_sensitivity` adds hundredths. With the strafe key held, the same amount divided by `movement_mousestrafedivisor` moves sideways instead (`G_Responder`, `G_BuildTiccmd`). 0: the mouse does not turn. |
| `dsda_fine_sensitivity` | int | 0 to 99 | 0 |  | Hundredths added to `mouse_sensitivity_horiz`. |
| `mouse_sensitivity_vert` | int | 0 to 2147483647 (`INT_MAX`) | 1 |  | "Vertical Sensitivity". Forward movement per count of vertical mouse motion, divided by 8 (`G_Responder`). Only used with `movement_vertmouse` 1 and `allow_freelook` 0. |
| `dsda_mouse_acceleration` | int | 0 to 2147483647 (`INT_MAX`) | 0 |  | "Acceleration". Each mouse reading is raised to the power 1 + value/100 before the sensitivity is applied (`AccelerateMouse`); 0: no acceleration. |
| `mouse_sensitivity_mlook` | int | 0 to 2147483647 (`INT_MAX`) | 10 |  | "Free Look Sensitivity". With `allow_freelook` 1: change of view pitch per count of vertical mouse motion (after acceleration), in 1/65536 of a full turn. `movement_mouseinvert` reverses it. |
| `mouse_doubleclick_as_use` | int | 0 to 1 | 0 |  | "Dbl-Click As Use". A double click of the mouse button bound to `input_forward` or `input_strafe` presses use (`G_BuildTiccmd`). |
| `mouse_carrytics` | int | 0 to 1 | 1 |  | "Carry Fractional Tics". When turning is rounded to whole steps of 256 (recording a demo without `-longtics`, or `movement_shorttics` 1), carry the part lost to rounding over to the next tic instead of dropping it (`G_BuildTiccmd`). |
| `movement_vertmouse` | int | 0 to 1 | 0 |  | "Vertical Mouse Movement". Vertical mouse movement moves forward and backward (by `mouse_sensitivity_vert`) when free look is off. `input_novert` toggles it for the session only. |
| `movement_mousestrafedivisor` | int | 1 to 2147483647 (`INT_MAX`) | 4 |  | "Mouse Strafe Divisor". With the strafe key held, horizontal mouse motion (already multiplied by the sensitivity) is divided by this to give sideways movement, rounded to even numbers (`G_BuildTiccmd`). |
| `movement_mouseinvert` | int | 0 to 1 | 0 |  | "Invert Free Look". Reverse the vertical direction of mouse look. |

### Game controller settings

| Key | Type | Range | Default | Strict mode | Meaning |
| --- | --- | --- | --- | --- | --- |
| `use_game_controller` | int | 0 to 2 | 0 |  | "Enable Controller". 0 off; 1 or 2 opens that joystick (SDL index 0 or 1, `dsda_InitGameController`). The menu's Yes sets 1. |
| `left_analog_deadzone` | int | 0 to 16384 | 6556 |  | "Left Analog Deadzone". Raw stick travel ignored around the centre, for both axes of the left stick; SDL reports -32768 to 32767, so 16384 is half way. Travel past the dead zone is scaled to start from 0 (`dsda_AxisValue`). With 0 the stick at rest reads 1 raw unit off centre, because the code subtracts the dead zone minus 1. |
| `right_analog_deadzone` | int | 0 to 16384 | 6556 |  | "Right Analog Deadzone". As `left_analog_deadzone`, for the right stick. |
| `left_trigger_deadzone` | int | 0 to 16384 | 6556 |  | "Left Trigger Deadzone". Raw trigger travel (0 to 32767) at which the left trigger counts as pressed (`pad lt`, `dsda_AxisValue`). 0: the trigger reads as pressed even at rest. |
| `right_trigger_deadzone` | int | 0 to 16384 | 6556 |  | "Right Trigger Deadzone". As `left_trigger_deadzone`, for the right trigger (`pad rt`). |
| `left_analog_sensitivity_x` | int | 0 to 16384 | 100 |  | "Left Horizontal Sensitivity". Value of the left stick's horizontal axis at full travel; it scales linearly from the dead zone (`dsda_AxisValue`). For movement it is sideways speed in the units of a ticcmd (running strafe is 40), limited to the current walk or run speed (`G_ConvertAnalogMotion`); with `swap_analogs` 1 it is turning as for the right stick. |
| `left_analog_sensitivity_y` | int | 0 to 16384 | 100 |  | "Left Vertical Sensitivity". As `left_analog_sensitivity_x`, for forward movement (running forward is 50). |
| `right_analog_sensitivity_x` | int | 0 to 16384 | 1536 |  | "Right Horizontal Sensitivity". Value of the right stick's horizontal axis at full travel: turning per tic in 1/65536 of a full turn, after `analog_look_acceleration` (`G_Responder`). |
| `right_analog_sensitivity_y` | int | 0 to 16384 | 768 |  | "Right Vertical Sensitivity". As `right_analog_sensitivity_x`, for the change of view pitch per tic; only with `allow_freelook` 1. |
| `analog_look_acceleration` | int | 0 to 2147483647 (`INT_MAX`) | 0 |  | "Acceleration". The look stick's value is raised to the power 1 + value/100 (`AccelerateAnalog`); 0: none. |
| `swap_analogs` | int | 0 to 1 | 0 |  | "Swap Analogs". The left stick looks and the right stick moves. |
| `invert_analog_look` | int | 0 to 1 | 0 |  | "Invert Free Look". Reverse the vertical direction of stick look. |

### Automap settings

| Key | Type | Range | Default | Strict mode | Meaning |
| --- | --- | --- | --- | --- | --- |
| `mapcolor_back` | int | 0 to 255 | 247 |  | "background". Background of the automap when it is not drawn over the view. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_grid` | int | 0 to 255 | 104 |  | "grid lines". Grid lines (`automap_grid`), and locked doors in the dark phase of `map_blinking_locks`. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_wall` | int | 0 to 255 | 23 |  | "normal 1s wall". One-sided walls, and two-sided lines marked secret. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_fchg` | int | 0 to 255 | 55 |  | "line at floor height change". Two-sided lines where the floor height changes. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_cchg` | int | 0 to 255 | 215 |  | "line at ceiling height change". Two-sided lines where the ceiling height changes, and locked doors whose own colour is 0. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_clsd` | int | 0 to 255 | 208 |  | "line at sector with floor = ceiling". Two-sided lines next to a closed sector (floor at ceiling height), and locked doors of no key colour; 0: not marked. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_rkey` | int | 0 to 255 | 175 |  | "red key". Red keys, drawn as a cross where the automap shows things. If all three key colours are 0, keys are drawn as other things. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_bkey` | int | 0 to 255 | 204 |  | "blue key". Blue keys; as `mapcolor_rkey`. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_ykey` | int | 0 to 255 | 231 |  | "yellow key". Yellow keys; as `mapcolor_rkey`. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_rdor` | int | 0 to 255 | 175 |  | "red door". Doors that need the red key; 0: `mapcolor_cchg`. If all three door colours are 0, locked doors are not marked. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_bdor` | int | 0 to 255 | 204 |  | "blue door". Doors that need the blue key; as `mapcolor_rdor`. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_ydor` | int | 0 to 255 | 231 |  | "yellow door". Doors that need the yellow key; as `mapcolor_rdor`. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_tele` | int | 0 to 255 | 119 |  | "teleporter line". Two-sided teleporter lines; 0: not marked. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_secr` | int | 0 to 255 | 252 |  | "secret sector boundary". Lines of secret sectors not yet found (with `map_secret_after` 0); 0: not marked. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_revsecr` | int | 0 to 255 | 112 |  | "revealed secret sector boundary". Lines of secret sectors already found; 0: not marked. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_tagfinder` | int | 0 to 255 | 252 |  | "tag finder line". Lines drawn from the highlighted line to the sectors that share its tag (`input_map_highlight_by_tag`, after `iddt`; `AM_DrawConnections`). Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_exit` | int | 0 to 255 | 0 |  | "exit line". Exit lines and death-exit sectors (also secret exits while `mapcolor_exitsecr` is 0); 0: not marked. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_exitsecr` | int | 0 to 255 | 0 |  | "alt secret exit line". Secret exit lines; 0: drawn as exits. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_unsn` | int | 0 to 255 | 104 |  | "computer map unseen line". Lines known only from the computer area map, not yet seen. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_flat` | int | 0 to 255 | 88 |  | "line w/no floor/ceiling changes". Two-sided lines with no height change, drawn only after `iddt`; 0 also hides them on the computer area map. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_sprt` | int | 0 to 255 | 88 |  | "general sprite". Things not covered by the other thing colours, shown after the second `iddt` (`AM_drawThings`). Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_item` | int | 0 to 255 | 231 |  | "countable item sprite". Items that count for the item total. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_hair` | int | 0 to 255 | 208 |  | "crosshair". Cross in the centre of the automap. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_sngl` | int | 0 to 255 | 208 |  | "single player arrow". The player's arrow in single player. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_me` | int | 0 to 255 | 112 |  | "your colour in multiplayer". Your arrow in multiplayer; when it differs from the colour the game has for you, it is sent to the other players (`G_ChangedPlayerColour`, from `G_Ticker`), not during demo playback. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_enemy` | int | 0 to 255 | 177 |  | "countable enemy sprite". Living monsters that count for the kill total. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_frnd` | int | 0 to 255 | 112 |  | "friends". Friendly monsters. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_trail_1` | int | 0 to 255 | 80 |  | "player trail 1". Every other point of the player trail (`map_trail`). Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `mapcolor_trail_2` | int | 0 to 255 | 100 |  | "player trail 2". The other points of the player trail. Palette index (0 to 255); see [Automap colours](#automap-colours). |
| `map_blinking_locks` | int | 0 to 1 | 0 |  | "Locked doors blink". Locked doors switch to the grid colour every 16 tics (`AM_drawWalls`). |
| `map_secret_after` | int | 0 to 1 | 0 |  | "Show Secrets only after entering". Do not mark secret sectors until they are found. |
| `map_coordinates` | int | 0 to 1 | 1 | fixed to 0 | "Player Coordinates". Show the player's coordinates on the automap (an extended HUD component; `dsda_MapCoordinates`). |
| `map_totals` | int | 0 to 1 | 1 |  | "Stat Totals". Show kills, items and secrets on the automap. |
| `map_time` | int | 0 to 1 | 1 |  | "Level / Total Time". Show the level time and total time on the automap. |
| `map_title` | int | 0 to 1 | 1 |  | "Level Title". Show the map title on the automap. |
| `map_trail` | int | 0 to 1 | 0 | fixed to 0 | "Player Trail". Record the player's path and draw it on the automap after `iddt` (`AM_drawPlayerTrail`), in `mapcolor_trail_1` and `mapcolor_trail_2`. |
| `map_trail_collisions` | int | 0 to 1 | 0 | fixed to 0 | "Include Collisions". Add a trail point for every move the player tries, also those blocked by a wall (`P_TryMove`); 0: only moves that are made. |
| `map_trail_size` | int | 0 to 350 | 105 | fixed to 0 | "Player Trail Size". Most points the trail keeps; the oldest are replaced. Do not use 0 with `map_trail` 1: the code divides by it (`AM_updatePlayerTrail`). |
| `map_traces` | int | 0 to 1 | 0 |  | "Show Line Traces". After the second `iddt`, draw the lines traced through the map by attacks, aiming and use (`P_PathTraverse`, `AM_drawLineTraces`). |
| `automap_overlay` | int | 0 to 2 | 0 |  | Automap drawn over the game view: 0 off, 1 on, 2 on a darkened view. `input_map_overlay` cycles it. |
| `automap_rotate` | int | 0 to 1 | 0 |  | The automap turns with the player. `input_map_rotate` toggles it. |
| `automap_follow` | int | 0 to 1 | 1 |  | The automap follows the player. `input_map_follow` toggles it. |
| `automap_grid` | int | 0 to 1 | 0 |  | Draw the automap grid. `input_map_grid` toggles it. |
| `map_grid_size` | int | 8 to 256 | 128 |  | "Grid cell size 8..256, -1 for auto". In map units. The label is wrong: there is no automatic size. -1 is below the range, so it is read as the default 128 (see [Validation](#validation)); the game never writes -1. |
| `map_pan_speed` | int | 1 to 32 | 16 |  | "Pan speed (1..32)". Automap panning per tic, in screen pixels; doubled when running (`input_speed` or `autorun`). |
| `map_scroll_speed` | int | 1 to 32 | 32 |  | "Zoom speed (1..32)". Automap zoom per tic: the scale changes by a factor of 1 + value/200; doubled when running. |
| `map_wheel_zoom` | int | 0 to 1 | 1 |  | "Use mouse wheel for zooming". The mouse wheel zooms the automap. |
| `map_use_multisampling` | int | 0 to 1 | 0 |  | Draw automap lines anti-aliased (`V_DrawLineWu`); not in Heretic or Hexen. |
| `map_textured` | int | 0 to 1 | 1 | fixed to 0 | "Enable textured display". OpenGL: draw the floors with their flats on the automap (`AM_drawSubsectors`). |
| `map_textured_trans` | int | 0 to 100 | 100 | fixed to 0 | "Textured automap". Opacity of the textured floors in percent (100 opaque) on the full automap. |
| `map_textured_overlay_trans` | int | 0 to 100 | 66 | fixed to 0 | "Textured automap on overlay". Opacity of the textured floors in percent when the automap is drawn over the view. |
| `map_lines_overlay_trans` | int | 0 to 100 | 100 |  | "Lines on overlay". OpenGL: opacity of the automap lines in percent with `automap_overlay` 1 (`gld_DrawLine_f`); 0 hides them. |
| `map_things_appearance` | int | 0 to `MapThingsAppearance::Count - 1`: 0 to 3 in builds with SDL2_image (`HAVE_LIBSDL2_IMAGE`), 0 to 2 without | `MapThingsAppearance::Count - 1`, hitboxes: 3 with SDL2_image, 2 without |  | "Things appearance". With SDL2_image: 0 classic, 1 scaled, 2 icons, 3 hitboxes. Without it the icons are left out of the enum: 0 classic, 1 scaled, 2 hitboxes, so a 3 in the file reads as 2, and a 2 written by a build with SDL2_image means hitboxes here. |

#### Automap colours

The `mapcolor_*` options are indices into the game palette (`PLAYPAL`), 0 to 255; the code gives the number no other meaning except where a row says what 0 does.
Only Doom uses them: Heretic and Hexen draw the automap in fixed colours (`AM_SetColors`).
A line drawn in colour 247 is drawn in 0 instead (`AM_drawMline`); the -1 that the code takes as "not drawn" cannot be set from the file, whose range starts at 0.
A WAD's `OPTIONS` lump can set all of them except `mapcolor_trail_1` and `mapcolor_trail_2` for the session, without changing the file (`dsda_ParseOptionsLump`).

### Heads-up display settings

| Key | Type | Range | Default | Strict mode | Meaning |
| --- | --- | --- | --- | --- | --- |
| `hud_health_red` | int | 0 to 200 | 25 |  | "Health Low/Ok". Health below this is drawn in the bad colour (red) on the status bar (`ST_HealthColor`); the HUD components use at or below. |
| `hud_health_yellow` | int | 0 to 200 | 50 |  | "Health Ok/Good". Health below this (HUD: at or below) and not in the red band is drawn in the warning colour (gold). |
| `hud_health_green` | int | 0 to 200 | 100 |  | "Health Good/Extra". Health up to this is drawn in the good colour (green); above it, in the super colour (blue). |
| `hud_ammo_red` | int | 0 to 100 | 25 |  | "Ammo Low/Ok". Ready ammo below this percentage of its maximum is drawn in the bad colour (red). On the status bar full ammo is drawn in the full colour (blue). |
| `hud_ammo_yellow` | int | 0 to 100 | 50 |  | "Ammo Ok/Good". Ready ammo below this percentage (and not in the red band) is drawn in the warning colour (gold); more, in green. |
| `hud_displayed` | int | 0 to 1 | 0 |  | In the full-screen view (`screenblocks` 11), show the HUD. The view size keys toggle it. |
| `hudadd_secretarea` | int | 0 to 1 | 1 |  | "Report Revealed Secrets". When the player enters a secret, show the "secret found" message for 2 seconds with a sound (`P_PlayerCollectSecret`). |
| `hudadd_demoprogressbar` | int | 0 to 1 | 1 |  | "Playback Progress Bar". During demo playback, draw a thin bar at the bottom of the screen showing how far the demo has played. |
| `hudadd_crosshair` | int | 0 to 7 (`HudCrosshairCount - 1`) | 0 |  | "Enable Crosshair"; 0 none, 1 cross, 2 angle, 3 dot, 4 small, 5 slim, 6 tiny, 7 big. Lumps `CROSS1` to `CROSS7`; 0 draws none. |
| `hudadd_crosshair_scale` | int | 0 to 1 | 0 |  | "Scale Crosshair". Scale the crosshair like the other menu and status bar graphics (`render_stretch_hud`) instead of drawing it at one screen pixel per pixel. |
| `hudadd_crosshair_color` | int | 0 to 14 (`ColorRange::HudLimit` - 1) | 3 |  | "Default Color". 0 Default, 1 Brick, 2 Tan, 3 Gray, 4 Green, 5 Brown, 6 Gold, 7 Red, 8 Blue, 9 Orange, 10 Yellow, 11 Lightblue, 12 Black, 13 Purple, 14 White (`ColorRange`). Colour of the crosshair when neither `hudadd_crosshair_health` nor a target changes it. |
| `hudadd_crosshair_health` | int | 0 to 1 | 0 |  | "Change Color By Player Health". Colour the crosshair by the player's health, in the bands of `hud_health_*`. |
| `hudadd_crosshair_target` | int | 0 to 1 | 0 | fixed to 0 | "Change Color On Target". Colour the crosshair `hudadd_crosshair_target_color` when it points at a shootable thing within 1024 units (`HU_Target`; rocket launcher, plasma gun and BFG also look a little to each side), not counting partly invisible ones. |
| `hudadd_crosshair_target_color` | int | 0 to 14 (`ColorRange::HudLimit` - 1) | 9 | fixed to 9 | "Target Color". Colours as `hudadd_crosshair_color`. Used with `hudadd_crosshair_target` 1. |
| `hudadd_crosshair_lock_target` | int | 0 to 1 | 0 | fixed to 0 | "Lock Crosshair On Target". Move the crosshair onto the target found as for `hudadd_crosshair_target` (`SetCrosshairTarget`). |

### DSDA-Doom settings

| Key | Type | Range | Default | Strict mode | Meaning |
| --- | --- | --- | --- | --- | --- |
| `dsda_cycle_ghost_colors` | int | 0 to 1 | 0 |  | "Cycle Ghost Colors". Draw the ghosts of `-import_ghost` files in four colours in turn, instead of all in one. |
| `dsda_auto_key_frame_interval` | int | 1 to 600 | 1 | fixed to 1 | "Rewind Interval (s)". Seconds of game time between automatic key frames, the points that `input_rewind` goes back to (`dsda_UpdateAutoKeyFrames`). In build mode, 1. |
| `dsda_auto_key_frame_depth` | int | 0 to 600 | 60 | fixed to 0 | "Rewind Depth". How many automatic key frames are kept; 0 turns rewind off. In build mode at least 60. |
| `dsda_auto_key_frame_timeout` | int | 0 to 25 | 10 | fixed to 0 | "Rewind Timeout (ms)". Milliseconds a key frame may take to store; after two slow ones in a row rewind is turned off ("Slow key framing"). 0: no limit, as in build mode. |
| `dsda_config_auto_save` | int | 0 to 1 | 0 | fixed to 0 | "Autosave On Level Start". Save to the auto-save slot at the start of each new map, outside demo playback and recording (`dsda_UpdateAutoSaves`). |
| `dsda_exhud` | int | 0 to 1 | 0 |  | "Use Extended Hud". With the status bar shown (`screenblocks` 10), draw the extended HUD above it (`dsda_UpdateActiveHUD`). In the full-screen view the full-screen HUD is used whatever this is. `input_exhud` toggles it. |
| `ex_text_scale_x` | int | 0 to 4000 | 0 |  | "Ex Hud Scale %". Scale of the extended HUD text, in percent: 100 is one screen pixel per HUD pixel. 0: 320 HUD pixels fill the 4:3 area of the screen (`EvaluateExTextScale`). |
| `ex_text_ratio_y` | int | 0 to 200 | 0 |  | "Ex Hud Ratio %". Height of the extended HUD text relative to its width scale, in percent; 0 is the same as 100. |
| `dsda_free_text` | string |  | `""` |  | Text of the free-text HUD component: `\n` starts a new line, `\c<n>` (one or two digits) switches to text colour *n* (the `hudadd_crosshair_color` numbers). Set by the console commands `free_text.update` and `free_text.clear`. |
| `dsda_wipe_at_full_speed` | int | 0 to 1 | 1 | fixed to 0 | "Wipe At Full Speed". When `game_speed` is not 100, run the screen wipe at normal speed (`D_Wipe`). |
| `dsda_show_demo_attempts` | int | 0 to 1 | 1 |  | "Show Demo Attempts". While recording, show "Attempt n / total" each time a new attempt starts (`dsda_DisplayNotifications`). |
| `dsda_hide_horns` | int | 0 to 1 | 0 |  | "Hide Status Bar Horns". Heretic and Hexen: do not draw the pieces that stick up above the status bar (`LTFCTOP` and `RTFCTOP`, Hexen's `H2TOP`; `DrawCommonBar`). |
| `dsda_hide_weapon` | int | 0 to 1 | 0 | fixed to 0 | "Hide Weapon". Do not draw the player's weapon. |
| `dsda_organized_saves` | int | 0 to 1 | 1 |  | "Organize My Save Files". Without `-save`, keep save games in the data directory's folder for the IWAD and PWADs loaded (`dsda_SaveDir`) instead of the base save directory. |
| `dsda_command_display` | int | 0 to 1 | 0 | fixed to 0 | "Show Command Display". Show the last ticcmds (the input of each tic) on the HUD. Always on in build mode. `input_command_display` toggles it. |
| `dsda_command_history_size` | int | 1 to 20 | 10 | fixed to 0 | "Command History". How many ticcmds the command display lists. Strict mode reads 0, below the range. |
| `dsda_hide_empty_commands` | int | 0 to 1 | 1 | fixed to 0 | "Hide Empty Commands". Leave tics with no input out of the command display. |
| `dsda_coordinate_display` | int | 0 to 1 | 0 | fixed to 0 | "Show Coordinate Display". Show the player's position, speed and nearby line on the HUD, and report missed ledges. `input_coordinate_display` toggles it. |
| `dsda_show_fps` | int | 0 to 1 | 0 |  | "Show FPS". Show the frame rate on the HUD. `input_fps` toggles it. |
| `dsda_show_minimap` | int | 0 to 1 | 0 | fixed to 0 | "Show Minimap". Show a small automap on the HUD. |
| `dsda_show_level_splits` | int | 0 to 1 | 1 |  | "Precise Intermission Time". Show the level and total time to the tic on the intermission screen. |
| `dsda_skip_quit_prompt` | int | 0 to 1 | 0 |  | "Skip Quit Prompt". Quit without asking. Skip mode also skips the question. |
| `dsda_show_split_data` | int | 0 to 1 | 1 |  | "Show Split Data". On the intermission screen, also show the difference from the best stored split, when splits are tracked (recording, or playback with `-track_playback`). |
| `dsda_player_name` | string |  | `"Anonymous"` |  | "Text File Author". Written as the `Author:` line of the text file from `-export_text_file` (`dsda_ExportTextFile`). |
| `dsda_quickstart_cache_tics` | int | 0 to 35 | 0 |  | "Quickstart Cache Tics". When a new attempt starts while recording, the mouse turning of the last this many tics is applied in the first tic, so a turn made just before the restart is kept (`dsda_ApplyQuickstartMouseCache`). 0: off. |
| `dsda_death_use_action` | int | 0 to 2 | 0 |  | "Death Use Action"; 0 default, 1 nothing, 2 reload. Use while dead, outside demos and when the skill does not respawn the player (`dsda_DeathUse`): 0 respawns as usual (in single player the level restarts); 1 does nothing; 2 loads the last save, if there is one. |
| `dsda_mute_sfx` | int | 0 to 1 | 0 |  | "SFX (toggle key)". Mute sound effects. `input_mute_sfx` toggles it. |
| `dsda_mute_music` | int | 0 to 1 | 0 |  | "Music (toggle key)". Mute music. `input_mute_music` toggles it. |
| `dsda_mute_unfocused_window` | int | 0 to 1 | 0 |  | "Mute When Out of Focus". Mute sound and music while the window does not have focus, except while capturing video. |
| `dsda_cheat_codes` | int | 0 to 1 | 1 | fixed to 0 | "Enable Cheat Code Entry". Accept cheat codes typed in the game (`M_CheatResponder`). `input_cheat_codes` toggles it. |
| `dsda_allow_jumping` | int | 0 to 1 | 0 |  | "Allow Jumping". The jump key works outside demos and in demos recorded with `-dsdademo`, except in Hexen, which has its own jump (`dsda_AllowJumping`, `G_BuildTiccmd`). Also lets the player steer a little in the air (`dsda_LegacyAirControl`). A level's `UMAPINFO` can require or forbid it (`jumping`). |
| `dsda_always_pistol_start` | int | 0 to 1 | 0 |  | "Always Pistol Start". Sets `dsda_pistol_start` at startup and keeps it set; turning `dsda_pistol_start` off turns this off too. Not used in demos. |
| `dsda_parallel_sfx_limit` | int | 0 to 32 | 0 |  | "Parallel Same-Sound Limit". Most starts of the same sound effect within `dsda_parallel_sfx_window` tics; more are not played (`dsda_BlockSFX`). 0: no limit. |
| `dsda_parallel_sfx_window` | int | 1 to 32 | 1 |  | "Parallel Same-Sound Window". Length in tics of the window counted by `dsda_parallel_sfx_limit`. |
| `dsda_movement_toggle_sfx` | int | 0 to 1 | 0 |  | "SFX For Movement Toggles". Play a sound when the auto run, free look or vertical mouse toggle keys are pressed (`M_HandleToggles`). |
| `dsda_switch_when_ammo_runs_out` | int | 0 to 1 | 1 |  | "Boom Weapon Auto Switch". At complevel 7 and above, when the weapon runs out of ammo while attacking (`G_BuildTiccmd`): 1 switches once to the best weapon by `weapon_choice_*`; 0 only switches on tics where fire is held and no other weapon change is pending. |
| `dsda_switch_weapon_on_pickup` | int | 0 to 1 | 1 | fixed to 1 | "Auto Switch Weapon on Pickup". Switch to a weapon when picking it up, and to a better weapon when picking up the ammo it needs (`P_AutoSwitchWeapon`). Only outside demos and net games; there the switch always happens. |
| `dsda_viewbob_pct` | int | 0 to 4 | 4 |  | "View Bobbing"; 0 Off, 1 25%, 2 50%, 3 75%, 4 100%. Up-and-down bobbing of the view while walking, in quarters of the normal amount (`P_CalcHeight`). |
| `dsda_weaponbob_pct` | int | 0 to 4 | 4 |  | "Weapon Bobbing"; 0 Off, 1 25%, 2 50%, 3 75%, 4 100%. Bobbing of the weapon sprite, in quarters of the normal amount; 0 holds the weapon still in the centre (`R_DrawPSprite`). |
| `dsda_fix_viewbob_floor_jolt` | int | 0 to 1 | 1 |  | "Fix Shallow Floor View Bob Jolt". Doom: keep the view bobbing for a few tics after leaving the floor, so small steps down do not jolt the view (`P_CalcHeight`). |
| `dsda_quake_intensity` | int | 0 to 100 | 100 |  | "Quake Intensity". Strength of earthquake view shaking (Hexen quakes and map quake effects), in percent; 0 none (`R_InterpolateView`). |
| `dsda_organize_failed_demos` | int | 0 to 1 | 0 |  | "Organize Failed Demos". Demos of runs that did not finish the level or movie are written to the `failed_demos` folder of the data directory (`dsda_UseFailedDemoName`). |
| `dsda_demo_end_quit` | int | 0 to 1 | 1 |  | Quit when a demo given on the command line ends, and after `-timedemo` (`G_CheckDemoStatus`); 0 stops the playback and lets the program run on. |
| `playback_mouse_controls` | int | 0 to 1 | 1 |  | "Playback Mouse Controls". During demo playback, show the mouse pointer while it moves, and a progress bar along the bottom of the screen; fire on the bar jumps to that point of the demo. |

### Scripts

| Key | Type | Range | Default | Strict mode | Meaning |
| --- | --- | --- | --- | --- | --- |
| `dsda_script_0` | string |  | `""` |  | Console commands separated by `;`, run by `input_script_0` (see [console-script.md](console-script.md#script-settings)). |
| `dsda_script_1` | string |  | `""` |  | Console commands separated by `;`, run by `input_script_1` (see [console-script.md](console-script.md#script-settings)). |
| `dsda_script_2` | string |  | `""` |  | Console commands separated by `;`, run by `input_script_2` (see [console-script.md](console-script.md#script-settings)). |
| `dsda_script_3` | string |  | `""` |  | Console commands separated by `;`, run by `input_script_3` (see [console-script.md](console-script.md#script-settings)). |
| `dsda_script_4` | string |  | `""` |  | Console commands separated by `;`, run by `input_script_4` (see [console-script.md](console-script.md#script-settings)). |
| `dsda_script_5` | string |  | `""` |  | Console commands separated by `;`, run by `input_script_5` (see [console-script.md](console-script.md#script-settings)). |
| `dsda_script_6` | string |  | `""` |  | Console commands separated by `;`, run by `input_script_6` (see [console-script.md](console-script.md#script-settings)). |
| `dsda_script_7` | string |  | `""` |  | Console commands separated by `;`, run by `input_script_7` (see [console-script.md](console-script.md#script-settings)). |
| `dsda_script_8` | string |  | `""` |  | Console commands separated by `;`, run by `input_script_8` (see [console-script.md](console-script.md#script-settings)). |
| `dsda_script_9` | string |  | `""` |  | Console commands separated by `;`, run by `input_script_9` (see [console-script.md](console-script.md#script-settings)). |

### Video capture encoding settings

| Key | Type | Range | Default | Strict mode | Meaning |
| --- | --- | --- | --- | --- | --- |
| `cap_soundcommand` | string |  | `"ffmpeg -f s16le -ar %s -ac 2 -i - -c:a libopus -y temp_a.nut"` |  | Command that encodes the sound of a `-viddump` capture, reading raw 16-bit stereo samples on standard input. In the three commands `%w` and `%h` are the video size, `%s` the sound rate, `%r` `cap_fps`, `%f` the `-viddump` file name and `%%` a `%`. |
| `cap_videocommand` | string |  | `"ffmpeg -f rawvideo -pix_fmt rgb24 -r %r -s %wx%h -i - -c:v libx264 -y temp_v.nut"` |  | Command that encodes the video, reading raw RGB frames on standard input; placeholders as above. |
| `cap_muxcommand` | string |  | `"ffmpeg -i temp_v.nut -i temp_a.nut -r %r -c copy -y %f"` |  | Command that joins sound and video when the capture ends; placeholders as above. |
| `cap_tempfile1` | string |  | `"temp_a.nut"` |  | File deleted after joining, with `cap_remove_tempfiles` 1 (the output of the sound command). |
| `cap_tempfile2` | string |  | `"temp_v.nut"` |  | File deleted after joining, with `cap_remove_tempfiles` 1 (the output of the video command). |
| `cap_remove_tempfiles` | int | 0 to 1 | 1 |  | Delete `cap_tempfile1` and `cap_tempfile2` after joining. |
| `cap_wipescreen` | int | 0 to 1 | 0 |  | Capture screen wipes too. |
| `cap_fps` | int | 16 to 300 | 60 |  | Frame rate of the capture. |

### Overrun settings

| Key | Type | Range | Default | Strict mode | Meaning |
| --- | --- | --- | --- | --- | --- |
| `overrun_spechit_warn` | int | 0 to 1 | 0 |  | "WARN ON SPECHITS OVERFLOW". Show a warning once when the spechit list overflows (more than 8 special lines crossed in one move) at complevels 0 to 6 (`SpechitOverrun`). |
| `overrun_spechit_emulate` | int | 0 to 1 | 1 |  | "TRY TO EMULATE IT". Emulate what vanilla Doom does when the spechit list overflows, so old demos keep in sync. |
| `overrun_reject_warn` | int | 0 to 1 | 0 |  | "WARN ON REJECT OVERFLOW". Show a warning once when a map's REJECT lump is too short, at complevels 0 to 6 (`RejectOverrun`). |
| `overrun_reject_emulate` | int | 0 to 1 | 1 |  | "TRY TO EMULATE IT". Fill the missing part of a short REJECT lump as vanilla Doom's memory would. |
| `overrun_intercept_warn` | int | 0 to 1 | 0 |  | "WARN ON INTERCEPTS OVERFLOW". Show a warning once when the intercepts list overflows (more than 128 crossings in one trace), at complevels 0 to 6 (`InterceptsOverrun`). |
| `overrun_intercept_emulate` | int | 0 to 1 | 1 |  | "TRY TO EMULATE IT". Emulate what vanilla Doom does when the intercepts list overflows. |
| `overrun_playeringame_warn` | int | 0 to 1 | 0 |  | "WARN ON PLAYERINGAME OVERFLOW". Show a warning once when a map has a player start of type 0 (`PlayeringameOverrun`). |
| `overrun_playeringame_emulate` | int | 0 to 1 | 1 |  | "TRY TO EMULATE IT". A player start of type 0 spawns no player (`P_SpawnPlayer`). |
| `overrun_donut_warn` | int | 0 to 1 | 0 |  | Warn when the donut overrun happens (`DonutOverrun`, `g_overflow.cpp`), like the other `*_warn` options. |
| `overrun_donut_emulate` | int | 0 to 1 | 0 |  | Emulate the donut overrun, like the other `*_emulate` options. |
| `overrun_missedbackside_warn` | int | 0 to 1 | 0 |  | Warn when a line misses its back side (`MissedBackSideOverrun`). |
| `overrun_missedbackside_emulate` | int | 0 to 1 | 0 |  | Emulate the missing back side overrun. |

The overruns are detected at complevels 0 to 6 only, except the playeringame one, which is checked at every level; the spechit, reject and intercepts ones not in Hexen.
A `*_warn` option shows its warning once per session (`ShowOverflowWarning`).
While a demo plays, a `-set overrun_..._emulate = n` in the demo's footer takes the place of the `*_emulate` option (`EMULATE`, `dsda/exdemo.cpp`).

### Mapping error compatibility settings

| Key | Type | Range | Default | Strict mode | Meaning |
| --- | --- | --- | --- | --- | --- |
| `comperr_passuse` | int | 0 to 1 | 0 |  | "USE PASSES THRU ALL SPECIAL LINES". At complevel 7 and above, using a special line also reaches the lines behind it, as if every line had the pass-use flag. Outside demos only (`comperr`). |
| `comperr_hangsolid` | int | 0 to 1 | 0 |  | "WALK UNDER SOLID HANGING BODIES". Things may pass under a solid hanging thing when they fit under it (`PIT_CheckThing`). Outside demos only. |
| `comperr_blockmap` | int | 0 to 1 | 0 |  | "FIX CLIPPING IN LARGE LEVELS". Trace attacks and sight with 64-bit block coordinates, so that blockmap lookups work in very large maps (`P_PathTraverse`). Outside demos only. |

### Weapon preferences

| Key | Type | Range | Default | Strict mode | Meaning |
| --- | --- | --- | --- | --- | --- |
| `weapon_choice_1` | int | 0 to 9 | 6 |  | "1ST CHOICE WEAPON". Weapon number (see [Weapon numbers](#weapon-numbers)) in this place of the preference order. |
| `weapon_choice_2` | int | 0 to 9 | 9 |  | "2nd CHOICE WEAPON". Weapon number (see [Weapon numbers](#weapon-numbers)) in this place of the preference order. |
| `weapon_choice_3` | int | 0 to 9 | 4 |  | "3rd CHOICE WEAPON". Weapon number (see [Weapon numbers](#weapon-numbers)) in this place of the preference order. |
| `weapon_choice_4` | int | 0 to 9 | 3 |  | "4th CHOICE WEAPON". Weapon number (see [Weapon numbers](#weapon-numbers)) in this place of the preference order. |
| `weapon_choice_5` | int | 0 to 9 | 2 |  | "5th CHOICE WEAPON". Weapon number (see [Weapon numbers](#weapon-numbers)) in this place of the preference order. |
| `weapon_choice_6` | int | 0 to 9 | 8 |  | "6th CHOICE WEAPON". Weapon number (see [Weapon numbers](#weapon-numbers)) in this place of the preference order. |
| `weapon_choice_7` | int | 0 to 9 | 5 |  | "7th CHOICE WEAPON". Weapon number (see [Weapon numbers](#weapon-numbers)) in this place of the preference order. |
| `weapon_choice_8` | int | 0 to 9 | 7 |  | "8th CHOICE WEAPON". Weapon number (see [Weapon numbers](#weapon-numbers)) in this place of the preference order. |
| `weapon_choice_9` | int | 0 to 9 | 1 |  | "9th CHOICE WEAPON". Weapon number (see [Weapon numbers](#weapon-numbers)) in this place of the preference order. |

#### Weapon numbers

`weapon_choice_1` to `weapon_choice_9` list weapons by the number of their key in Doom II, most wanted first (`weapon_preferences`, `p_pspr.cpp`).
A tenth place after them is always 0.
The game walks this list (`P_SwitchWeapon`) when the weapon runs out of ammo at complevel 7 and above (see `dsda_switch_when_ammo_runs_out`), and when `input_toggleweapon` is pressed (not in Hexen): it takes the first weapon in the list that the player can use, other than the current one.
At complevels 0 to 6 a built-in list with the default order is used instead, so these options change nothing there; Heretic and Hexen always run at complevel 0.
At complevel 21 a weapon is usable when owned with the ammo of one shot (`P_SwitchWeaponMBF21`); the conditions below are for the other levels.
At complevel 7 and above, the order also decides whether the `1` key gives the chainsaw or the fist and whether `3` gives the super shotgun or the shotgun (`P_WeaponPreferred`, which looks at the first eight places only).

| Number | Weapon | Taken when |
| --- | --- | --- |
| 0 | Fist | Always. |
| 1 | Fist | The player has berserk; skipped otherwise. |
| 2 | Pistol | The player has bullets. |
| 3 | Shotgun | Owned, with shells. |
| 4 | Chaingun | Owned, with bullets. |
| 5 | Rocket launcher | Owned, with rockets. |
| 6 | Plasma gun | Owned, with cells; not in shareware Doom. |
| 7 | BFG 9000 | Owned, with 40 cells (41 at complevels 0 to 6); not in shareware Doom. |
| 8 | Chainsaw | Owned. |
| 9 | Super shotgun | Owned, with 2 shells (3 at complevels 0 to 6); Doom II only. |

### Input settings

| Key | Type | Range | Default | Strict mode | Meaning |
| --- | --- | --- | --- | --- | --- |
| `input_profile` | int | 0 to 2 (`DsdaInputProfileCount - 1`) | 0 |  | "INPUT PROFILE". The profile whose bindings are in use (see [Bindings](#bindings)) |

## Bindings list

Generated from `input_defs` (`m_misc.cpp`), in the order of the written file.
The default applies to all three profiles.
The default key is shown as its `KeyCode` name (`W` is written as 119), the controller button as its `GameControllerButton` name.
Empty cells mean none (written as `0` for keys, `-1` for buttons).
"Menu label" is the text of the binding in the key binding menus (`m_menu.cpp`); a few bindings have no menu entry and are given by the message of their toggle.

| Key | Default key | Default mouse button | Default controller button | Menu label |
| --- | --- | --- | --- | --- |
| `input_forward` | `W` | 2 |  | "FORWARD" |
| `input_backward` | `S` |  |  | "BACKWARD" |
| `input_turnleft` | `E` |  |  | "TURN LEFT" |
| `input_turnright` | `Q` |  |  | "TURN RIGHT" |
| `input_speed` |  |  |  | "RUN" |
| `input_strafeleft` | `A` |  |  | "STRAFE LEFT" |
| `input_straferight` | `D` |  |  | "STRAFE RIGHT" |
| `input_strafe` |  | 1 | `Leftshoulder` | "STRAFE" |
| `input_autorun` | `CapsLock` |  | `Leftstick` | "AUTORUN" |
| `input_reverse` | `Slash` |  | `Rightstick` | "180 TURN" |
| `input_use` | `Space` |  | `A` | "USE" |
| `input_flyup` | `Period` |  | `DpadUp` | "FLY UP" |
| `input_flydown` | `Comma` |  | `DpadDown` | "FLY DOWN" |
| `input_flycenter` |  |  |  | "FLY CENTER" |
| `input_mlook` | `Backslash` |  |  | "FREE LOOK" |
| `input_novert` |  |  |  | "VERTMOUSE" |
| `input_weapon1` | `Digit1` |  |  | "FIST" |
| `input_weapon2` | `Digit2` |  |  | "PISTOL" |
| `input_weapon3` | `Digit3` |  |  | "SHOTGUN" |
| `input_weapon4` | `Digit4` |  |  | "CHAINGUN" |
| `input_weapon5` | `Digit5` |  |  | "ROCKET" |
| `input_weapon6` | `Digit6` |  |  | "PLASMA" |
| `input_weapon7` | `Digit7` |  |  | "BFG" |
| `input_weapon8` | `Digit8` |  |  | "CHAINSAW" |
| `input_weapon9` | `Digit9` |  |  | "SSG" |
| `input_nextweapon` |  |  | `Y` | "NEXT" |
| `input_prevweapon` |  |  | `X` | "PREVIOUS" |
| `input_toggleweapon` | `Digit0` |  |  | "BEST" |
| `input_fire` | `Ctrl` | 0 | `Triggerright` | "FIRE" |
| `input_help` | `F1` |  |  | "HELP" |
| `input_pause` | `Pause` |  |  | "PAUSE" |
| `input_map` | `Tab` |  | `Triggerleft` | "TOGGLE AUTOMAP" |
| `input_soundvolume` | `F4` |  |  | "VOLUME" |
| `input_hud` | `F5` |  |  | "HUD" |
| `input_messages` | `F8` |  |  | "Messages" |
| `input_gamma` | `F11` |  |  | "GAMMA FIX" |
| `input_spy` | `F12` |  |  | "SPY" |
| `input_zoomin` | `Equals` |  |  | "LARGER VIEW" |
| `input_zoomout` | `Minus` |  |  | "SMALLER VIEW" |
| `input_screenshot` | `Asterisk` |  |  | "SCREENSHOT" |
| `input_savegame` | `F2` |  |  | "SAVE" |
| `input_loadgame` | `F3` |  |  | "LOAD" |
| `input_quicksave` | `F6` |  |  | "QUICKSAVE" |
| `input_quickload` | `F9` |  |  | "QUICKLOAD" |
| `input_level_table` |  |  |  | "LEVEL TABLE" |
| `input_endgame` | `F7` |  |  | "END GAME" |
| `input_quit` | `F10` |  |  | "QUIT" |
| `input_map_follow` | `F` |  |  | "FOLLOW" |
| `input_map_zoomin` | `Equals` |  |  | "ZOOM IN" |
| `input_map_zoomout` | `Minus` |  |  | "ZOOM OUT" |
| `input_map_up` | `UpArrow` |  |  | "SHIFT UP" |
| `input_map_down` | `DownArrow` |  |  | "SHIFT DOWN" |
| `input_map_left` | `LeftArrow` |  |  | "SHIFT LEFT" |
| `input_map_right` | `RightArrow` |  |  | "SHIFT RIGHT" |
| `input_map_mark` | `M` |  |  | "MARK PLACE" |
| `input_map_clear` | `C` |  |  | "CLEAR MARKS" |
| `input_map_gobig` | `Digit0` |  |  | "FULL/ZOOM" |
| `input_map_grid` | `G` |  |  | "GRID" |
| `input_map_rotate` | `R` |  |  | "ROTATE" |
| `input_map_overlay` | `O` |  |  | "OVERLAY" |
| `input_map_textured` |  |  |  | "TEXTURED" |
| `input_map_highlight_by_tag` | `H` |  |  | "HIGHLIGHT BY TAG" |
| `input_repeat_message` |  |  |  | "REPEAT MESSAGE" |
| `input_speed_up` |  |  |  | "SPEED UP" |
| `input_speed_down` |  |  |  | "SPEED DOWN" |
| `input_speed_default` |  |  |  | "RESET TO DEFAULT" |
| `input_demo_skip` | `Insert` |  |  | "START/STOP SKIPPING" |
| `input_demo_endlevel` | `End` |  |  | "END LEVEL" |
| `input_walkcamera` | `Keypad0` |  |  | "CAMERA MODE" |
| `input_join_demo` |  |  |  | "JOIN" |
| `input_restart` | `Home` |  |  | "Restart Map/Demo" |
| `input_nextlevel` | `PageDown` |  |  | "Next Level" |
| `input_prevlevel` | `PageUp` |  |  | "Previous Level" |
| `input_showalive` |  |  |  | "Show Alive Monsters" |
| `input_menu_down` | `DownArrow` |  | `DpadDown` | "NEXT ITEM" |
| `input_menu_up` | `UpArrow` |  | `DpadUp` | "PREV ITEM" |
| `input_menu_left` | `LeftArrow` |  | `DpadLeft` | "LEFT" |
| `input_menu_right` | `RightArrow` |  | `DpadRight` | "RIGHT" |
| `input_menu_backspace` | `Backspace` |  | `B` | "BACKSPACE" |
| `input_menu_enter` | `Enter` |  | `A` | "SELECT ITEM" |
| `input_menu_escape` | `Escape` |  | `Start` | "EXIT" |
| `input_menu_clear` | `Delete` |  | `Back` | "CLEAR" |
| `input_iddqd` |  |  |  | "God Mode" |
| `input_idkfa` |  |  |  | "Ammo & Keys" |
| `input_idfa` |  |  |  | "Ammo" |
| `input_idclip` |  |  |  | "No Clipping" |
| `input_idbeholdh` |  |  |  | "Health" |
| `input_idbeholdm` |  |  |  | "Armor" |
| `input_idbeholdv` |  |  |  | "Invulnerability" |
| `input_idbeholds` |  |  |  | "Berserk" |
| `input_idbeholdi` |  |  |  | "Partial Invisibility" |
| `input_idbeholdr` |  |  |  | "Radiation Suit" |
| `input_idbeholda` |  |  |  | "Computer Area Map" |
| `input_idbeholdl` |  |  |  | "Light Amplification" |
| `input_idmypos` |  |  |  | "Show Position" |
| `input_idrate` |  |  |  | "Render Stats" |
| `input_iddt` |  |  |  | "Reveal Map" |
| `input_ponce` |  |  |  | "Reset Health" |
| `input_shazam` |  |  |  | "Tome of Power" |
| `input_chicken` |  |  |  | "Chicken" |
| `input_lookup` |  |  |  | "LOOK UP" |
| `input_lookdown` |  |  |  | "LOOK DOWN" |
| `input_lookcenter` |  |  |  | "LOOK CENTER" |
| `input_use_artifact` | `Shift` |  | `Rightshoulder` | "USE ARTIFACT" |
| `input_arti_tome` |  |  |  | "USE TOME OF POWER" |
| `input_arti_quartz` |  |  |  | "USE QUARTZ FLASK" |
| `input_arti_urn` |  |  |  | "USE MYSTIC URN" |
| `input_arti_bomb` |  |  |  | "USE TIMEBOMB" |
| `input_arti_ring` |  |  |  | "USE RING OF INVINCIBILITY" / "USE ICON OF THE DEFENDER" |
| `input_arti_chaosdevice` |  |  |  | "USE CHAOS DEVICE" |
| `input_arti_shadowsphere` |  |  |  | "USE SHADOWSPHERE" |
| `input_arti_wings` |  |  |  | "USE WINGS OF WRATH" |
| `input_arti_torch` |  |  |  | "USE TORCH" |
| `input_arti_morph` |  |  |  | "USE MORPH OVUM" / "USE PORKALATOR" |
| `input_invleft` | `MouseWheelDown` |  | `DpadLeft` | "INVENTORY LEFT" |
| `input_invright` | `MouseWheelUp` |  | `DpadRight` | "INVENTORY RIGHT" |
| `input_store_quick_key_frame` |  |  |  | "Store Quick Key Frame" |
| `input_restore_quick_key_frame` |  |  |  | "Restore Quick Key Frame" |
| `input_rewind` |  |  |  | "Rewind" |
| `input_cycle_profile` |  |  |  | "Cycle Input Profile" |
| `input_cycle_palette` |  |  |  | "Cycle Palette" |
| `input_command_display` |  |  |  | "Command Display" |
| `input_strict_mode` |  |  |  | "Strict Mode" |
| `input_console` |  |  |  | "CONSOLE" |
| `input_coordinate_display` |  |  |  | "Coordinate Display" |
| `input_fps` |  |  |  | "FPS" |
| `input_avj` |  |  |  | "Fake Archvile Jump" |
| `input_exhud` |  |  |  | "Extended HUD" |
| `input_mute_sfx` |  |  |  | "SFX" |
| `input_mute_music` |  |  |  | "Music" |
| `input_cheat_codes` |  |  |  | "Cheat Code Entry" |
| `input_notarget` |  |  |  | "No Target" |
| `input_freeze` |  |  |  | "Freeze" |
| `input_build` |  |  |  | "Toggle Build Mode" |
| `input_build_advance_frame` | `RightArrow` |  |  | "Advance Frame" |
| `input_build_reverse_frame` | `LeftArrow` |  |  | "Reverse Frame" |
| `input_build_reset_command` | `Delete` |  |  | "Reset Command" |
| `input_build_source` | `Shift` |  |  | "Toggle Source" |
| `input_build_forward` | `W` |  |  | "Forward" |
| `input_build_backward` | `S` |  |  | "Backward" |
| `input_build_fine_forward` | `T` |  |  | "Fine Forward" |
| `input_build_fine_backward` | `G` |  |  | "Fine Backward" |
| `input_build_turn_left` | `Q` |  |  | "Turn Left" |
| `input_build_turn_right` | `E` |  |  | "Turn Right" |
| `input_build_strafe_left` | `A` |  |  | "Strafe Left" |
| `input_build_strafe_right` | `D` |  |  | "Strafe Right" |
| `input_build_fine_strafe_left` | `F` |  |  | "Fine Strafe Left" |
| `input_build_fine_strafe_right` | `H` |  |  | "Fine Strafe Right" |
| `input_build_use` | `Space` |  |  | "Use" |
| `input_build_fire` | `Ctrl` |  |  | "Fire" |
| `input_build_weapon1` | `Digit1` |  |  | "Fist" |
| `input_build_weapon2` | `Digit2` |  |  | "Pistol" |
| `input_build_weapon3` | `Digit3` |  |  | "Shotgun" |
| `input_build_weapon4` | `Digit4` |  |  | "Chaingun" |
| `input_build_weapon5` | `Digit5` |  |  | "Rocket" |
| `input_build_weapon6` | `Digit6` |  |  | "Plasma" |
| `input_build_weapon7` | `Digit7` |  |  | "BFG" |
| `input_build_weapon8` | `Digit8` |  |  | "Chainsaw" |
| `input_build_weapon9` | `Digit9` |  |  | "SSG" |
| `input_jump` | `Alt` |  | `B` | "JUMP" |
| `input_hexen_arti_incant` |  |  |  | "USE MYSTIC AMBIT INCANT" |
| `input_hexen_arti_summon` |  |  |  | "USE DARK SERVANT" |
| `input_hexen_arti_disk` |  |  |  | "USE DISC OF REPULSION" |
| `input_hexen_arti_flechette` |  |  |  | "USE FLECHETTE" |
| `input_hexen_arti_banishment` |  |  |  | "USE BANISHMENT DEVICE" |
| `input_hexen_arti_boots` |  |  |  | "USE BOOTS OF SPEED" |
| `input_hexen_arti_krater` |  |  |  | "USE KRATER OF MIGHT" |
| `input_hexen_arti_bracers` |  |  |  | "USE DRAGONSKIN BRACERS" |
| `input_script_0` |  |  |  | "Script 0" |
| `input_script_1` |  |  |  | "Script 1" |
| `input_script_2` |  |  |  | "Script 2" |
| `input_script_3` |  |  |  | "Script 3" |
| `input_script_4` |  |  |  | "Script 4" |
| `input_script_5` |  |  |  | "Script 5" |
| `input_script_6` |  |  |  | "Script 6" |
| `input_script_7` |  |  |  | "Script 7" |
| `input_script_8` |  |  |  | "Script 8" |
| `input_script_9` |  |  |  | "Script 9" |

## Quirks

- A string value loses its last character whatever it is: a value with spaces after the closing quote, or a file with Windows line endings read where `fgets` keeps the `\r`, keeps the closing `"` in the string.
- `%i` reads a value with a leading `0` as octal: `010` is 8, and `08` is 0.
- A number that cannot be read sets the option to 0, not to its default; only -1 means "default".
- Options missing from `cfg_defs` are read but dropped the next time the file is written (see [Options](#options)).
- `mus_opl_gain` is stored and written, but no code reads it.
- `ansi_endoom` 0 and 1 give the same output: the code only checks for 2 (`OutputFormat::Utf8`).
- The menu label of `map_grid_size` promises "-1 for auto", but there is no automatic grid size: -1 becomes the default 128.
- The range and meaning of `map_things_appearance` depend on whether the build has SDL2_image, so the same file can mean icons in one build and hitboxes in another.
- Option values are read with `%i` (octal and hexadecimal accepted), binding numbers with `%d` (decimal only).

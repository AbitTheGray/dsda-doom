# `UMAPINFO`

A text lump of per-level settings for Doom and Heretic: level names and authors, the next levels, music, sky, intermission and finale pictures and texts, par times, episode menu entries and boss actions.
The parser (`umapinfo.cpp`) is the UMAPINFO reference parser by Christoph Oelckers, adapted; `dsda/mapinfo/u.cpp` applies the result.
Hexen does not read it; it has [`MAPINFO`](mapinfo.md).

## Read by

| Function | File | What it does |
| --- | --- | --- |
| `dsda_ULoadMapInfo` | `dsda/mapinfo/u.cpp` | Parses every `UMAPINFO` lump, once at start-up (`dsda_LoadMapInfo`). Skipped in Hexen and with `-nomapinfo`. |
| `ParseUMapInfo`, `ParseMapEntry`, `ParseStandardProperty` | `umapinfo.cpp` | The parser; fills the `MapEntry` list `Maps`. |
| `Scanner` | `scanner.cpp` | The tokenizer (below). |
| `dsda_UUpdateMapInfo`, `dsda_UPrepareIntermission`, `dsda_UStartFinale`, `dsda_UBossAction`, ... | `dsda/mapinfo/u.cpp` | Use the entries during play. A level without an entry falls back to the built-in rules (`dsda/mapinfo/legacy.cpp`). |

All `UMAPINFO` lumps are read, in WAD load order (`W_ListNumFromName`).
An entry for a level replaces the whole earlier entry for that level (it is not merged key by key).
Any syntax error stops the game; the message gives `line:column`.

## Name and lookup

- The lumps are found by their name, `UMAPINFO`, in the global namespace, with `W_ListNumFromName`: case ignored, at most 8 characters compared.
- Every `UMAPINFO` lump is read, oldest first (IWAD, engine WAD, autoloads, `-file` WADs). A later entry for the same level replaces the earlier entry as a whole; the levels are compared with `strcmp` on the names as the scanner lowercased them, so `E1M1` and `e1m1` are the same level.
- During play, `dsda_UUpdateMapInfo` finds the entry of the current level by comparing its lump name (`ExMy` or `MAPxx`) with `stricmp`.
- `map` and the keys are identifiers, compared ignoring case (`MustGetIdentifier`, `stricmp`); so are the words `clear`, `true` and `false`.
- Values that name lumps (`music`, `levelpic`, `exitpic`, ...) are stored in upper case and looked up later by the code that uses them, with the usual case-insensitive lump lookup.
- `-nomapinfo` turns the lump off; Hexen never reads it.

## Tokens (`Scanner`)

| Token | Form |
| --- | --- |
| Identifier | Starts with a letter, `_` or `$`; goes on with letters, digits, `_`, `/` and `\`. Lowercased by the scanner (`tolower`), before anything else looks at it. |
| Boolean | An identifier that is `true` or `false` after lowercasing, so `TRUE` and `False` work too. The numbers `1` and `0` are not booleans: a boolean key with a number stops the game. |
| String | `"..."` with C escapes (`\n`, `\t`, `\"`, `\\`, `\x41`, octal `\101`, ...; `Scanner::Unescape`). |
| Integer | Decimal; a leading `0` makes it octal, `0x` hex. A `-` or `+` before it is a separate token that `MustGetInteger` accepts. |
| Float | With a `.` or an exponent. |
| Other | Any other character is a token of its own (`=`, `{`, `}`, `,`). |

Blanks, line ends and `//` and `/* */` comments separate tokens.

## Syntax

```
map E1M1
{
    levelname = "The Hangar"
    next = "E1M2"
    music = "D_E1M1"
    partime = 30
    intertext = "First line",
                "second line"
    bossaction = BaronOfHell, 23, 666
}
```

- The lump is a list of map entries and nothing else. `ParseUMapInfo` reads entries until no token is left, and each must start with the identifier `map` (any case, `MustGetIdentifier`). Any other token at the top level (a key, a string, a `}` too many) stops the game: `Expected 'map' but got ... instead.`
- `map` is followed by the level's name as an identifier (not a string), which must be a valid level name for the game (below).
- Then `{`, any number of `key = value` lines, and `}`.
- Keys are identifiers, compared case-insensitively.
- A lump name value is a string of at most 8 characters (longer stops the game), stored uppercased.

### Level names

`G_ValidateMapName` (`g_game.cpp`) decides, for the level after `map` and for `next` and `nextsecret`.
It uppercases the name (at most 8 characters), reads the numbers with `sscanf` and prints them back; the name is valid only when the result is the same text:

| Game | Form | Printed back as | Valid | Not valid |
| --- | --- | --- | --- | --- |
| Doom II, Final Doom (`GameMode::Commercial`) | `MAP` and a number | `MAP%02d` | `MAP01`, `MAP00`, `MAP99`, `MAP100`, `MAP12345` | `MAP1`, `MAP001`, `E1M1` |
| Every other game (Doom 1, Chex Quest, Heretic) | `E`, a number, `M`, a number | `E%dM%d` | `E1M1`, `E1M10`, `E0M0`, `E10M1` | `E01M1`, `E1M01`, `MAP01` |

- There is no range check, in the parser or after it: any number that prints back the same is accepted, up to the 8-character limit, and the parser does not check that the map lump exists. During play the entry of the current level is found by printing its episode and map the same way (`VANILLA_MAP_LUMP_NAME`, `dsda_UMapEntry`), so an entry is used whenever the game reaches a level with those numbers; whether it can is decided elsewhere.
- Case is ignored (`e1m1` is `E1M1`); the scanner lowercases the name after `map` anyway.
- A name longer than 8 characters is not valid.
- In a string (`next`, `nextsecret`) a sign is possible, and `E-1M1` or `MAP-1` print back the same, so they pass; an identifier cannot hold a `-`.

## Keys

| Key | Value | Meaning |
| --- | --- | --- |
| `levelname` | string | Level name, on the automap and the intermission. |
| `label` | string, or `clear` | Text before the name in the automap title (default: the level name after `map`, as the scanner lowercased it); `clear` shows the name alone. |
| `author` | string | Author, shown with the name. |
| `next` | lump name | Level after a normal exit. Must be a valid level name. |
| `nextsecret` | lump name | Level after a secret exit. Must be a valid level name. |
| `levelpic` | lump name | Picture shown instead of the name on the intermission. |
| `skytexture` | lump name | Sky texture. |
| `music` | lump name | Level music (ignored if the lump does not exist). |
| `exitpic` | lump name | Intermission background after the level. |
| `enterpic` | lump name | Intermission background before the next level. |
| `partime` | integer | Par time in seconds (stored in tics, × 35). 0 uses the built-in par time. |
| `nointermission` | boolean | Skip the intermission when the level ends the game. |
| `intertext` | strings separated by `,`, or `clear` | Text screen after the level; the strings are joined with line breaks. `clear` removes the default text. |
| `intertextsecret` | as `intertext` | Text screen after a secret exit. |
| `interbackdrop` | lump name | Background of the text screen: a flat, or a picture if a lump of that name exists outside the flats (default `FLOOR4_8`). |
| `intermusic` | lump name | Music of the text screen. |
| `endpic` | lump name | End the game after this level, showing this picture. |
| `endcast` | boolean | End the game with the cast call (`true`), or not (`false`). Not in Heretic and Hexen. |
| `endbunny` | boolean | End the game with the scrolling bunny picture. Not in Heretic and Hexen. |
| `enddemon` | boolean | Heretic's name for `endbunny` (the demon scroll). Heretic only. |
| `endgame` | boolean | End the game the way the game normally ends this episode (`true`), or not (`false`). |
| `endpalette` | lump name | Palette for the end picture. |
| `episode` | lump name, then optional string and key string, separated by `,`; or `clear` | Adds an episode to the new game menu that starts at this level: the picture, a text used instead, and the shortcut key (the first character of the string, lowercased). `clear` removes all episodes, including the game's own. Example: `episode = "M_EPI1", "Knee-Deep in the Dead", "k"`. All three parts are quoted strings; the key string may be longer, only its first character is used. |
| `bossaction` | thing name, special, tag; or `clear` | When all things of that type are dead, run the line special with the tag. Several may be given. `clear` turns off the level's built-in boss action. |
| `jumping` | `disallow`, `allow` or `require` | Whether the player can jump, see [below](#jumping-freeaim-and-crouching). |
| `freeaim` | `disallow`, `allow` or `require` | Whether the player can look and aim up and down with free look. |
| `crouching` | `disallow`, `allow` or `require` | Read, but the game has no crouching. `require` prints a warning. |
| `DSDADoom_SpecialAction` | thing name, action name, then up to 5 integers, separated by `,` | As `bossaction`, for a ZDoom line special with all its arguments, see [below](#dsdadoom_specialaction). |
| `DSDADoom_ExplodeIn3D` | boolean | Explosions measure the distance to a thing up and down too. Without it only the distance to the sides counts, as in the original game (`PIT_RadiusAttack`). |
| `DSDADoom_VerticalExplosionThrust` | boolean | Explosions also push things up and down (`PIT_RadiusAttack`). |

`endpic`, `endcast`, `endbunny`, `enddemon` and `endgame` replace each other: the last one wins.

### Defaults set by the parser

When an entry has neither `next` nor an ending, `ParseUMapInfo` adds the game's own ending for the levels that end an episode, and otherwise sets `next` to the following level:

| Game | Level | Default |
| --- | --- | --- |
| Doom | `MAP30` | cast call |
| Doom | `E1M8` | end picture `CREDIT` (Ultimate Doom without a PWAD `HELP2`) or `HELP2` |
| Doom | `E2M8` | end picture `VICTORY2` |
| Doom | `E3M8` | bunny scroll |
| Doom | `E4M8` | end picture `ENDPIC` |
| Chex Quest | `E1M5` | end picture `CREDIT` |
| Heretic | `E1M8` | end picture `ORDER` (shareware) or `CREDIT` |
| Heretic | `E2M8` | end picture `E2END` with palette `E2PAL` |
| Heretic | `E3M8` | demon scroll |
| Heretic | `E4M8`, `E5M8` | end picture `CREDIT` |
| any | any other | `next` = the same episode, the next map number |

### `bossaction`

The thing name is looked up with `dsda_ActorNameToType`, ignoring case, in the table `actor_names_doom` or, in Heretic, `actor_names_heretic` (`dsda/name.cpp`); an unknown name stops the game.
The valid names, with the thing type each gives, are listed in [umapinfo-actors.md](umapinfo-actors.md).
The form is `bossaction = Name, special, tag`, separated by `,`.
As the name is an identifier, it may only hold letters, digits, `_`, `/` and `\`.
A special with tag 0 is accepted only for the specials that need no tag: 11, 51, 52 (exits), 124 (Doom) or 105 (Heretic), and 515 (Heretic); other tag-0 boss actions are dropped without a message.

### `DSDADoom_SpecialAction`

The form is `DSDADoom_SpecialAction = "Thing", "Action", arg1, arg2, arg3, arg4, arg5`.
The names may be quoted or not; missing arguments are 0.
The thing names are those of `bossaction`. The action names are those of ZDoom's line specials, such as `Floor_LowerByValue` (`dsda_ActionNameToNumber`, `dsda/name.cpp`), ignoring case.
An entry with an unknown thing or action name is dropped without a message, unlike an unknown name in `bossaction`.

It is added to the same list as `bossaction`, so the two can be mixed, they run in the order given, and `bossaction = clear` removes both.
The special runs (`P_ExecuteZDoomLineSpecial`) in every map format, without a line: one that needs its own line does nothing (a door, floor or ceiling with tag 0).

### `jumping`, `freeaim` and `crouching`

| Value | Meaning |
| --- | --- |
| not given, `allow` | The player's setting decides (`dsda_allow_jumping`, `allow_freelook`). |
| `disallow` | Never. |
| `require` | Always, whatever the setting. |

In demos, jumping and free aim are off whatever the map says, except in demos recorded with `-dsdademo` (`dsda_AllowMovement`, `dsda/excmd.cpp`).

## Variants

| Game | Difference |
| --- | --- |
| Doom | All keys except `enddemon`, which is read as an unknown key (ignored). |
| Heretic | `endcast` and `endbunny` are read as unknown keys (ignored); `enddemon` works; Heretic's endings above. |
| Hexen | `UMAPINFO` is not read. |

## Limits and validation

| Case | Result |
| --- | --- |
| Syntax error, wrong value type | Game stops (`Log::Fatal` with `line:column`). |
| A top-level token other than `map` | Game stops (`Expected 'map' ...`). |
| Invalid level name after `map`, in `next` or `nextsecret` | Game stops. |
| A boolean key with a number (`1`, `0`) | Game stops: only `true` and `false` (any case) are booleans. |
| Lump name longer than 8 characters | Game stops. |
| Unknown thing name in `bossaction` | Game stops. |
| Unknown thing or action name in `DSDADoom_SpecialAction` | The entry is dropped without a message. |
| More than 5 arguments in `DSDADoom_SpecialAction` | Game stops. |
| Another word than `disallow`, `allow` or `require` in `jumping`, `freeaim` or `crouching` | Game stops. |
| Unknown key | Its value is skipped: one or more values separated by `,`, each an identifier, string, number (with sign) or boolean. Other tokens stop the game. |

## Quirks

- The level name after `map` must be an identifier, so it cannot be quoted, while `next` and `nextsecret` must be quoted strings.
- Integers with a leading `0` are octal (`partime = 010` is 8 seconds), and an `8` or `9` ends such a number: `partime = 090` reads `0`, then `90` where the next key should be, and the game stops.

## Checked against

Code only: there is no `UMAPINFO` lump in the repository.

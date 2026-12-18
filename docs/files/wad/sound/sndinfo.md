# SNDINFO

`SNDINFO` is a text lump that names sounds.
It has two unrelated readers: in Hexen it gives the lump name of every sound and the music of every map; in Doom and Heretic it defines named sounds and ambient sounds.
The user-level description of the Doom/Heretic form is in [SNDINFO](../../../sndinfo.md); this page adds how both forms are parsed.
Where the code differs from that page: the `volume` of `$ambient` is required (the page can be read as if 1.0 were a default), `surround` is accepted as a synonym of `world`, and the `=` of a sound definition is optional.

**Read by:** `dsda_LoadSndInfo` in `dsda/sndinfo.cpp`, called once at startup (`D_DoomMainSetup` in `d_main.cpp`), before sound starts.
Hexen: `dsda_LoadSndInfo` itself, with the `SC_*` tokenizer (`sc_man.cpp`).
Doom and Heretic: `dsda_LoadAmbientSndInfo`, `dsda_ParseSndInfoLine`, `dsda_ParseAmbient` and `dsda_ResolveAmbientSounds` in `dsda/ambient.cpp`, with `Scanner` (`scanner.cpp`).

## Name and lookup

- Only one `SNDINFO` is read: the last one loaded (global namespace, name case ignored). Lumps of the same name in earlier WADs are not merged, so a PWAD's Hexen `SNDINFO` must name every sound, not only the ones it changes.
- Doom and Heretic look it up with `W_CheckNumForName` (`dsda_LoadAmbientSndInfo`): a missing lump is not an error. Hexen opens it with `SC_OpenLump("sndinfo")`, which uses `W_GetNumForName`: a missing lump is fatal.
- The sound lumps it names are global lumps found by name (first 8 characters, case ignored); see [sound-names.md](sound-names.md).

## Doom and Heretic

### Tokens (`Scanner`)

- Comments: `//` to the end of the line, and `/* ... */`.
- An identifier starts with a letter, `_` or `$` and goes on with letters, digits, `_`, `/` and `\`. Identifiers are converted to lower case.
- A quoted string `"..."` keeps its case, with backslash escapes.
- A number starting with a digit is a number, not an identifier: a lump name that starts with a digit must be quoted. A leading `0` makes an integer octal, `0x` hexadecimal.
- Other characters are single-character tokens.

### Syntax

The parser reads one statement at a time (`dsda_ParseSndInfoLine`):

```
statement    = sound-def | ambient-def | other-command | junk-line
sound-def    = name ["="] lump
ambient-def  = "$ambient" index name [position] mode volume
position     = "point" [attenuation] | "world" | "surround"
mode         = "continuous" | "periodic" seconds | "random" min-seconds max-seconds
other-command = "$" identifier ...rest of line...
```

| Element | Meaning |
| --- | --- |
| `name` | An identifier or string. The name a sound is known by in `$ambient`. Unquoted names are lower case, so unquoted names match without regard to case; a quoted name must match exactly. |
| `lump` | An identifier or string: the sound lump. It must exist when `SNDINFO` is read (`W_LumpNameExists`), or the definition is dropped with the warning `Sound lump "..." does not exist`. |
| `index` | Integer: the ambient sound number used by map things; see [SNDINFO](../../../sndinfo.md#placing-ambient-sounds-in-maps). Any integer is stored. |
| `point [attenuation]` | A positioned sound. The optional number multiplies the distance in the volume curve ([sndcurve.md](sndcurve.md)); default 1.0; a negative value becomes 1. |
| `world`, `surround` | Heard everywhere at the same volume (attenuation 0). `surround` is a synonym of `world`. Leaving the position out means the same. |
| `continuous` | Loops. |
| `periodic seconds` | Plays every `seconds`. |
| `random min max` | Plays after a random wait between `min` and `max` seconds. |
| `volume` | Number, required, clamped to 0.0-1.0. |

Times are stored as tics: `TicRate * seconds` (35 per second), truncated.
The random wait is `min + M_Random() * (max - min) / 255` tics (`dsda_AmbientWaitTime`).
Numbers may be integers or decimals, with an optional sign.

### What happens to the definitions

- Each `sound-def` sets the lump of a name; a later definition of the same name replaces it.
- Each `$ambient` replaces any earlier one with the same index.
- After the whole lump is read, `dsda_ResolveAmbientSounds` gives every defined name a new entry in the sound table (`dsda_NewSFX`), used or not, in the iteration order of a `std::unordered_map`. The sound numbers they get are therefore not in lump order.
- Each ambient sound is then linked to the sound of its name. A name that was never defined gives the warning `Sound "..." does not exist`, and the ambient sound is not spawned.
- Sounds of `continuous` ambient sounds are not faded at their ends when cached ([sound-effect.md](sound-effect.md#fade-in-and-out)).

### Errors

| Case | Result |
| --- | --- |
| A statement that does not start with an identifier or string | The rest of the line is skipped. |
| `$` command other than `$ambient` | The rest of the line is skipped. |
| `name` not followed by a lump (identifier or string) | Warning `Invalid SNDINFO: name "..." expects string sound lump`; the rest of the line is skipped. |
| Unknown sound lump | Warning; the definition is dropped. |
| `$ambient` with a missing or wrong number, name or volume | Fatal: `Scanner` errors call `Log::Fatal`. |
| `$ambient` with an unknown mode word, `periodic 0`, or `random 0 0` | Warning `Ambient sound N has invalid parameters`; the definition is dropped. An unknown mode word is still consumed, and the next number read as the volume. |

## Hexen

### Tokens (`SC_GetString` in `sc_man.cpp`)

- Tokens are separated by bytes of value 32 or less. `ScriptPtr` is a `const char*`, so where `char` is signed, bytes 128-255 count as separators too.
- `;` starts a comment to the end of the line, also straight after a word (`a;b` gives `a`).
- `"..."` is a quoted token, with no escapes. A `"` inside an unquoted word does not end it.
- A token is at most 255 characters; the rest of a longer one is read as more tokens (of a quoted one, one character is lost). The full rules are on the [`ANIMDEFS`](../definitions/animdefs.md#tokens-sc_mancpp) page.

### Syntax

```
statement = "$ARCHIVEPATH" token
          | "$MAP" number lump
          | "$" anything
          | tag lump
```

| Statement | Meaning |
| --- | --- |
| `$ARCHIVEPATH token` | Ignored, with its argument. |
| `$MAP number lump` | The music lump for map `number`. Kept for maps 1-98 only; 0 and other numbers are ignored. The name is kept in a 10-byte buffer (`M_StringCopy`), so at most 9 characters. `number` is read by `strtol` with base 0: `010` is 8, `0x10` is 16. |
| Any other `$` word | Only that word is skipped; the tokens after it are read as statements. |
| `tag lump` | Sets the lump name of the sound whose tag name (`sfxinfo_t::tagname`, e.g. `PlayerFighterNormalDeath`) equals `tag`. A lump token that starts with `?` means `default`. An unknown tag is skipped together with its lump. The lump name is kept as written; the sound lookup later uses its first 8 characters. |

Tags are compared with `strcmp`: case matters.
`$ARCHIVEPATH` and `$MAP` are compared with `strcasecmp`: case is ignored (`$map` works). Quoted, they are recognised too, as the test only looks at the token's text.
After the lump is read, every sound still without a name gets `default`.
`$MAP` lump names are looked up when the map's music starts ([the overview](README.md#music-names)), with `W_GetNumForName`: a missing one is fatal then.

### Errors

| Case | Result |
| --- | --- |
| No `SNDINFO` lump | Fatal (`SC_OpenLump` uses `W_GetNumForName`). |
| `$MAP` without a number, or a token that is not a number | Fatal (`SC_MustGetNumber`, `SC_GetNumber`). |
| A tag or `$ARCHIVEPATH` / `$MAP` at the end of the lump without its arguments | Fatal (`Missing string.`). |

## Variants

- Doom and Heretic: the ambient form above. A Hexen-style `tag lump` line is read as `name lump`: it defines a named sound and changes nothing else.
- Hexen: the Hexen form only. `$ambient` lines are not understood: `$ambient` is skipped as an unknown `$` word and its arguments are read as tag/lump pairs.

## Quirks

- In Hexen, an unknown `$` command skips only itself, not its line (as described above).
- In Hexen, the music lookup sends maps without `$MAP` to lump 0; see [the overview](README.md#hexen-quirks).
- In Doom and Heretic, `point 0` gives attenuation 0, which is the same as `world`.
- In Doom and Heretic, a `;` is not a comment for `Scanner`. At the start of a line it makes the line junk, so it is skipped; inside an `$ambient` line it breaks the statement.

## Checked against

Code only: no `SNDINFO` lump exists in the repository.

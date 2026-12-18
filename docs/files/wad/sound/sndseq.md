# SNDSEQ

`SNDSEQ` is a Hexen text lump of sound sequences: short scripts that play the sounds of moving doors, platforms, floors, ceilings and polyobjects.
Each script has a fixed name that the game knows; a moving sector or polyobject starts the script for its sound type, and stops it when it stops moving.
The lump is read once at startup and compiled into a list of integers per script.

**Read by:** `SN_InitSequenceScript` in `hexen/sn_sonix.cpp`, with the `SC_*` tokenizer (`sc_man.cpp`); run by `SN_UpdateActiveSequences`, `SN_StartSequence` and `SN_StopSequence` in the same file.
It is read only when `map_format.sndseq` is set at that point of startup (`D_DoomMainSetup` in `d_main.cpp`). Of the formats in `dsda/map_format.cpp`, only the Hexen one sets it; the Doom, Heretic and Doom-in-Hexen (`zdoom_map_format`) ones do not.

## Name and lookup

- The lump is opened with `SC_OpenLump("SNDSEQ")`, which uses `W_GetNumForName`: the global namespace, case ignored, the last `SNDSEQ` loaded. Only that one is read, so a PWAD's `SNDSEQ` must hold every script the game needs. A missing lump is fatal.
- Scripts are found by the fixed names in [Script names](#script-names), compared without regard to case.
- Sounds are named by Hexen tag (see [sound-names.md](sound-names.md#hexen)); the lump behind each tag comes from `SNDINFO`.

## Tokens

`SC_GetString` (`sc_man.cpp`), as for Hexen's `SNDINFO` ([sndinfo.md](sndinfo.md#tokens-sc_getstring-in-sc_mancpp)):

- tokens are separated by bytes of value 32 or less (and, where `char` is signed, by bytes 128-255);
- `;` starts a comment to the end of the line, also straight after a word (`delay 8;x` gives `delay` and `8`);
- `"..."` is one token; a `"` inside an unquoted word does not end it;
- a token is at most 255 characters; the rest of a longer one is read as more tokens, and of a quoted one one character is lost (full rules on the [`ANIMDEFS`](../definitions/animdefs.md#tokens-sc_mancpp) page);
- numbers are read with `strtol` base 0 (`010` is 8, `0x10` is 16); anything else is fatal (`SC_GetNumber`).

Keywords and script names are compared without regard to case.

## Syntax

```
lump    = { script | ignored-token }
script  = ":" name { command } "end"
command = "play" sound
        | "playuntildone" sound
        | "playtime" sound tics
        | "playrepeat" sound
        | "delay" tics
        | "delayrand" min-tics max-tics
        | "volume" percent
        | "stopsound" sound
```

`:name` is one token: the colon is written straight before the name.
`sound` is a tag name from the Hexen sound table (`sfxinfo_t::tagname` in `hexen/sounds.cpp`, e.g. `DoorOpen`), compared without regard to case (`GetSoundOffset`); the lump behind it comes from [SNDINFO](sndinfo.md).

### Commands

The keywords are the `SoundSequenceString*` constants; each compiles to the `SoundSeqCmd` values shown.

| Command | Compiled to | At runtime (`SN_UpdateActiveSequences`, once per tic) |
| --- | --- | --- |
| `play sound` | `Play`, sound | Starts the sound, unless the sequence's previous sound is still playing; moves on either way. |
| `playuntildone sound` | `Play`, sound, `WaitUntilDone` | Starts the sound, then waits until it has stopped. |
| `playtime sound tics` | `Play`, sound, `Delay`, tics | Starts the sound, then waits `tics`. |
| `playrepeat sound` | `PlayRepeat`, sound | Starts the sound again whenever it is not playing. Never moves on. |
| `delay tics` | `Delay`, tics | Waits `tics`. |
| `delayrand min max` | `DelayRand`, min, max | Waits `min + M_Random() % (max - min)` tics. See "Limits and validation". |
| `volume percent` | `Volume`, percent | Later sounds play at `127 * percent / 100`. Not clamped. A sequence starts at 127. |
| `stopsound sound` | `StopSound` | The sound played when the sequence is stopped (stored with the script name, not in the list). At runtime the sequence waits here until it is stopped. |
| `end` | `End` | End of the script. At runtime the sequence stops itself (and plays its stop sound, if any). |

`SoundSeqCmd::PlayTime` exists but the parser never produces it.

### Compiled values

Each script is stored as a list of `int32_t` (`SequenceData`): a command number, then its arguments.
The numbers are the values of `enum struct SoundSeqCmd` (`hexen/sn_sonix.cpp`); sound arguments are sound numbers (`SfxId`, the index in `hexen_S_sfx`).

| Value | `SoundSeqCmd` | Integers in the list | Written by | `SN_UpdateActiveSequences` moves on by |
| --- | --- | --- | --- | --- |
| 0 | `None` | | never written | no `case`: never moves on |
| 1 | `Play` | 2 (command, sound) | `play`, `playuntildone`, `playtime` | 2 |
| 2 | `WaitUntilDone` | 1 | `playuntildone` | 1, once the sound has stopped |
| 3 | `PlayTime` | | never written | no `case`: never moves on |
| 4 | `PlayRepeat` | 2 (command, sound) | `playrepeat` | never |
| 5 | `Delay` | 2 (command, tics) | `delay`, `playtime` | 2, then waits `tics` |
| 6 | `DelayRand` | 3 (command, min, max) | `delayrand` | **2**, then waits (see [Quirks](#quirks)) |
| 7 | `Volume` | 2 (command, percent) | `volume` | 2 |
| 8 | `StopSound` | 1 | `stopsound` | never (waits to be stopped) |
| 9 | `End` | 1 | `end` | stops the sequence |
| other | | | | no `case`: never moves on |

## Script names

The names are fixed in `SequenceTranslate` (`hexen/sn_sonix.cpp`), one entry per `SoundSequence` value (`doomdef.hpp`).
Sectors start `SoundSequence::Platform + seqType` (floors, ceilings, platforms) or `DoorStone + seqType` (doors); polyobjects start `DoorStone + seqType`.

| Index | `SoundSequence` | Script name |
| --- | --- | --- |
| 0 | `Platform` | `Platform` |
| 1 | `PlatformHeavy` | `Platform` |
| 2 | `PlatformMetal` | `PlatformMetal` |
| 3 | `PlatformCreak` | `Platform` |
| 4 | `PlatformSilence` | `Silence` |
| 5 | `PlatformLava` | `Lava` |
| 6 | `PlatformWater` | `Water` |
| 7 | `PlatformIce` | `Ice` |
| 8 | `PlatformEarth` | `Earth` |
| 9 | `PlatformMetal2` | `PlatformMetal2` |
| 10 | `DoorStone` | `DoorNormal` |
| 11 | `DoorHeavy` | `DoorHeavy` |
| 12 | `DoorMetal` | `DoorMetal` |
| 13 | `DoorCreak` | `DoorCreak` |
| 14 | `DoorSilence` | `Silence` |
| 15 | `DoorLava` | `Lava` |
| 16 | `DoorWater` | `Water` |
| 17 | `DoorIce` | `Ice` |
| 18 | `DoorEarth` | `Earth` |
| 19 | `DoorMetal2` | `DoorMetal2` |
| 20 | `EsoundWind` | `Wind` |

When a `:name` is read, the parser binds the script to the **first** entry with that name only (the search `break`s).
Entries 1, 3 and 14-18 repeat an earlier name, so no script is ever bound to them: they keep script slot 0, the first script stored from the lump, and no stop sound.
An entry whose name the lump never defines also keeps slot 0.

## Limits and validation

| Constant / case | Value | Result |
| --- | --- | --- |
| `SoundSequenceMaxScripts` | 64 | Script slots. A `:name` when all 64 are filled is fatal (`Number of SS Scripts >= SS_MAX_SCRIPTS`). A second script with the same name takes a new slot, and the name is bound to it: the last script of a name wins. |
| `SoundSequenceTemporaryBufferSize` | 1024 | Bytes of the buffer a script is compiled into, i.e. 256 integers. See the quirk below. |
| `SoundSequenceNameLength` | 32 | Size of the built-in name strings in `SequenceTranslate`. Names in the lump are not limited by it. |
| No `SNDSEQ` lump | | Fatal (`SC_OpenLump` uses `W_GetNumForName`). |
| `:name` inside a script (missing `end`) | | Fatal: `Nested Script Error`. |
| Unknown command inside a known script | | Fatal: `Unknown command.` |
| Unknown sound tag | | Fatal: `Unknown sound name`. |
| Missing argument | | Fatal (`Missing string.`, `Missing integer.`). |
| Tokens outside a script | | Ignored, including `end`. |
| `:name` with an unknown name | | Everything up to the next `:` is ignored, unknown commands included. |
| Script not closed by `end` at the end of the lump | | Not stored, although its entry already points at its slot (from the code: starting it then reads a null script). |

## Quirks

- **Buffer check counts the wrong unit.** `VerifySequencePtr` compares the number of integers written with 1024, which is the buffer size in bytes. A script longer than 256 integers (about 128 `play` commands) writes past the buffer before the check fires. `stopsound` and `end` are not checked at all.
- **`delayrand` advances by 2, not 3.** It compiles to three integers but the runtime skips only two, so after the wait `max` is executed as a command number from [Compiled values](#compiled-values): 9 is `End` and stops the sequence; 1, 2 and 4-8 run as that command, with the integers after `max` as its arguments (for example `delayrand 2 5` then runs `Delay` with the next command number as its tics); 0, 3 (`PlayTime` has no `case`) and any other value match no command, and the sequence never moves on.
- **`delayrand` with equal bounds** divides by zero (`M_Random() % 0`, undefined behaviour).
- **`play` does not wait.** If the previous sound of the sequence is still playing, `play` skips its sound but still moves on.
- **Empty lump.** With no script stored, slot 0 is empty and every sequence starts with a null script (from the code; not checked at runtime).
- **Savegames.** A Hexen savegame stores each running sequence as its `SoundSequence` index and an offset into the compiled list (`SN_GetSequenceOffset`); loading it with a different `SNDSEQ` resumes at the same offset in the new list.
- **Restoring several sequences.** `P_UnArchiveSounds` (`p_saveg.cpp`) starts each saved sequence, which `SN_StartSequence` puts at the head of the list, then calls `SN_ChangeNodeData(i, ...)`, which counts `i` nodes from the head. From the second sequence on, that is always the first one restored: its offset is added again and its delay, volume and sound are overwritten, while the others keep their start state (from the code; not checked at runtime).
- **Uninitialised field.** `SN_StartSequence` does not set `currentSoundID` (`Z_Malloc` does not clear memory), and the first `SN_UpdateActiveSequences` reads it.

## Variants

Hexen only. Doom and Heretic have no sound sequences.

## Checked against

Code only: no `SNDSEQ` lump exists in the repository.

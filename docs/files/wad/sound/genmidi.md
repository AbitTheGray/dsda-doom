# GENMIDI

`GENMIDI` is the instrument bank of the OPL music player: for each General MIDI program, and for each percussion key, the OPL operator settings that make the sound.
The player emulates an OPL chip (`MUSIC/opl3.cpp`) and plays MIDI (and converted MUS) music with these instruments.
Only the OPL player reads it, but it is looked up whenever music starts up; see "Limits and validation".

**Read by:** `LoadInstrumentTable` in `MUSIC/oplplayer.cpp` (called by `I_OPL_InitMusic`); the fields are used by `SetVoiceInstrument`, `LoadOperatorData`, `SetVoiceVolume`, `FrequencyForVoice`, `VoiceKeyOn` and `KeyOnEvent` in the same file.

## Name and lookup

`GENMIDI` is a global lump found with `W_GetNumForName` in `LoadInstrumentTable`: case ignored, the last one loaded wins, and a missing lump is fatal (see [Limits and validation](#limits-and-validation)).
Only that lump is read; banks of earlier WADs are not merged.

## Layout

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 8 | char[8] | `#OPL_II#` (`GENMIDI_HEADER`). |
| 8 | 128 × 36 | `genmidi_instr_t`[128] | Instruments for MIDI programs 0-127 (`main_instrs`). |
| 4616 | 47 × 36 | `genmidi_instr_t`[47] | Percussion instruments for keys 35-81 on MIDI channel 9 (`percussion_instrs`). |
| 6308 | | | Not read. The lumps in the IWADs are 11,908 bytes long, with the instrument names here ([Compatibility](../../../../Compatibility.md#a-genmidi-lump-too-short-for-its-instruments-is-refused)). |

The structures are packed (`#pragma pack(push, 1)`), and their sizes are pinned with `static_assert` in `MUSIC/oplplayer.cpp`.

### Instrument (`genmidi_instr_t`, 36 bytes)

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 2 | uint16 | `flags` (`GenmidiFlag`, read with `LittleShort`). Bit 0 `Fixed`: fixed pitch. Bit 2 `DoubleVoice`: play both voices. Other bits are ignored. |
| 2 | 1 | uint8 | `fine_tuning`: for the second voice only, `fine_tuning / 2 - 64` is added to the frequency index (32 steps per semitone). |
| 3 | 1 | uint8 | `fixed_note`: the note played when `Fixed` is set. |
| 4 | 16 | `genmidi_voice_t` | First voice. |
| 20 | 16 | `genmidi_voice_t` | Second voice: used only with `DoubleVoice`. |

### Voice (`genmidi_voice_t`, 16 bytes)

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 6 | `genmidi_op_t` | Modulator operator. |
| 6 | 1 | uint8 | `feedback`: written to OPL register `C0` + channel, combined with the pan bits. Bit 0 clear: modulated mode (`SetVoiceInstrument`). Bit 0 set: non-modulated mode, in which the volume is set on both operators (`SetVoiceVolume`). |
| 7 | 6 | `genmidi_op_t` | Carrier operator. |
| 13 | 1 | uint8 | Unused. |
| 14 | 2 | int16 | `base_note_offset`: added to the MIDI note, unless the instrument is `Fixed`. |

### Operator (`genmidi_op_t`, 6 bytes)

Each byte is written to an OPL register of the operator (`LoadOperatorData`; register numbers in `MUSIC/opl.hpp`).

| Offset | Size | Type | Field | Written to |
| --- | --- | --- | --- | --- |
| 0 | 1 | uint8 | `tremolo` | Register `20` + operator (`OPL_REGS_TREMOLO`). |
| 1 | 1 | uint8 | `attack` | Register `60` + operator (`OPL_REGS_ATTACK`). |
| 2 | 1 | uint8 | `sustain` | Register `80` + operator (`OPL_REGS_SUSTAIN`). |
| 3 | 1 | uint8 | `waveform` | Register `E0` + operator (`OPL_REGS_WAVEFORM`). |
| 4 | 1 | uint8 | `scale` | Register `40` + operator (`OPL_REGS_LEVEL`), ORed with `level`. Its top two bits (`& 0xC0`) are kept when the volume changes. |
| 5 | 1 | uint8 | `level` | Register `40` + operator, ORed with `scale`. 3F is what the code calls minimum volume; the volume code writes `0x3F - volume`. |

The game copies these bytes to the chip as they are; what each bit does is defined by the OPL chip, not by the game, and is not described here.

## How the bank is used

- A program change on a channel selects `main_instrs[program]`; a channel starts with instrument 0.
- On MIDI channel 9, a note selects `percussion_instrs[key - 35]` and plays note 60 (or `fixed_note`). Keys below 35 or above 81 are ignored.
- The note (after `base_note_offset`) is moved by octaves into 0-95.
- When a voice is loaded, the carrier is set to level 3F, and so is the modulator in non-modulated mode; `SetVoiceVolume` then sets the carrier level from the note and channel volume. In non-modulated mode the modulator gets the larger register value of its own `level` and the carrier's, unless its `level` is 3F.
- The voice priority, used when all voices are taken, is `0x0F - (carrier attack >> 4) + 0x0F - (carrier sustain & 0x0F)`.
- `mus_opl_opl3mode` gives `OPL_NUM_VOICES * 2` voices (18) instead of `OPL_NUM_VOICES` (9, `MUSIC/opl.hpp`).
- The emulated driver version is fixed to `OplDriverVersion::DoomV19` (`opl_drv_ver`): a `DoubleVoice` instrument always uses two voices.

## Variants

The same lump layout serves Doom, Heretic and Hexen. Which `GENMIDI` is used follows the normal lookup (PWAD over IWAD); the engine WAD has none.

## Limits and validation

| Case | Result |
| --- | --- |
| Lump shorter than 6308 bytes | Refused: the OPL player does not start; the other players are unaffected. A deliberate difference from upstream: [Compatibility](../../../../Compatibility.md#a-genmidi-lump-too-short-for-its-instruments-is-refused). |
| First 8 bytes not `#OPL_II#` | Refused, the same way. |
| No `GENMIDI` lump at all | Fatal (`W_GetNumForName`) at sound start, unless music is off: all players are started at once (`I_InitMusic`), whatever `snd_midiplayer` says. |
| Field values | Not checked. |

## Quirks

- MIDI event parameters are not masked to 7 bits (`ReadChannelEvent` in `MUSIC/midifile.cpp`), and `ProgramChangeEvent` does not check the program number. A malformed MIDI with a program byte of 128 or more selects an entry past the 128 main instruments: a percussion instrument, or memory after the bank (from the code; not checked at runtime).

## Checked against

Code only: neither the engine WAD nor `prboom2/data` contains a `GENMIDI`.

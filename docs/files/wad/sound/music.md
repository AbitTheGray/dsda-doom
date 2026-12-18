# Music lumps

A music lump holds one song.
The game recognises the format by asking each music player in turn whether it can load the lump; a MUS lump is first converted to a MIDI file in memory by `mus2mid`.
If no player accepts the lump, it is handed to SDL_mixer.
This page describes MUS fully, the checks the game's own MIDI reader makes, and in one line each the formats it leaves to libraries.

**Read by:** `S_ChangeMusic` and `S_ChangeMusInfoMusic` in `s_sound.cpp`; `I_RegisterSong`, `RegisterSong` and `RegisterSongEx` in `SDL/i_sound.cpp`; `mus2mid` in `mus2mid.cpp`; `MIDI_LoadFile` in `MUSIC/midifile.cpp`; the `registersong` function of each player in `MUSIC/*.cpp`.

## Name and lookup

Music lumps are global lumps, with no markers; the format is told from the contents, never from the name.

| Where the name comes from | Found by | Missing lump |
| --- | --- | --- |
| The game's music table: `D_` + name in Doom, the name as it is in Heretic, `$MAP` in Hexen `SNDINFO` or the table name ([overview](README.md#music-names), [which music a map plays](README.md#which-music-a-map-plays)) | `W_GetNumForName`: first 8 characters, case ignored, the last lump of the name | Fatal when the music starts. A Hexen map without `$MAP` gets lump 0 instead ([Hexen quirks](README.md#hexen-quirks)). |
| UMAPINFO `music` of a map (`dsda_UMapMusic`) | `W_CheckNumForName` | The map's music from the game's table is used. |
| Finale music given by name (`S_ChangeMusicByName` in `f_finale.cpp`) | `W_CheckNumForName` | The music stops, with a warning. |
| `MUSINFO` entries | `W_CheckNumForName` when the map loads | Error logged, entry left empty ([musinfo.md](musinfo.md)). |

A name is cut to 8 characters by the lookup (Doom's `D_` prefix included: the table name can use only 6).

## How a lump is recognised

`RegisterSongEx` (`SDL/i_sound.cpp`):

1. If the lump is longer than 4 bytes and its first 3 bytes are not `MUS`, the players are tried in the order of `music_player_order` (below). The first whose `registersong` accepts the lump plays it.
2. If no player accepted it, or it starts with `MUS`, and it is longer than 4 bytes, it is converted with `mus2mid`. If that fails, the lump is scanned from offset 0 for the bytes `MUS` `1A`, and the conversion is tried once more from the first match. A MIDI result goes back to step 1, this time without step 2.
3. If all this fails, `I_RegisterSong` hands the lump to SDL_mixer (`Mix_LoadMUS_RW`), which detects the format itself. If SDL_mixer fails too, the error `Error loading song` is logged and there is no music.

## Players

`music_player_order` starts as below. `snd_midiplayer` (`fluidsynth`, `opl` or `portmidi`, default `fluidsynth`) moves the chosen MIDI player to the front of the last three (`M_ChangeMIDIPlayer`, called by `M_Init` at startup and again when the setting changes).
All players are started at sound start (`I_InitMusic`); a player whose start failed, or whose library was not built in (its stub `init` returns 0), is skipped.

| Order | Player (`name`) | File | Library | Accepts the lump when |
| --- | --- | --- | --- | --- |
| 1 | `libxmp tracker player` | `MUSIC/xmpplayer.cpp` | libxmp (`HAVE_LIBXMP`) | `xmp_load_module_from_memory` loads it: tracker modules. |
| 2 | `vorbis player` | `MUSIC/vorbisplayer.cpp` | libvorbisfile (`HAVE_LIBVORBISFILE`) | `ov_test_callbacks` and `ov_test_open` succeed: Ogg Vorbis. |
| 3 | `mad mp3 player` | `MUSIC/madplayer.cpp` | libmad (`HAVE_LIBMAD`) | At least 80 % of 20 tries of `mad_header_decode` find a frame header (100 tries when the lump starts with `ID3`), and no error is unrecoverable: MP3. |
| 4 | `fluidsynth midi player` | `MUSIC/flplayer.cpp` | FluidSynth (`HAVE_LIBFLUIDSYNTH`) | `MIDI_LoadFile` reads it (below). It starts only with a SoundFont: see [sndfont.md](sndfont.md). |
| 5 | `opl synth player` | `MUSIC/oplplayer.cpp` | none: an OPL3 emulator (`MUSIC/opl3.cpp`) | The lump is at least 100 bytes and `MIDI_LoadFile` reads it. It starts only with a valid `GENMIDI`: see [genmidi.md](genmidi.md). |
| 6 | `portmidi midi player` | `MUSIC/portmidiplayer.cpp` | PortMidi (`HAVE_LIBPORTMIDI`) | `MIDI_LoadFile` reads it. It plays on a system MIDI device (`snd_mididev`). |
| last | SDL_mixer | `SDL/i_sound.cpp` | SDL2_mixer (required) | `Mix_LoadMUS_RW` loads it. |

libxmp, libvorbisfile, libmad, FluidSynth and PortMidi are optional at build time (`prboom2/cmake/DsdaDependencies.cmake`); SDL2_mixer is required.
The players render into the game's audio stream, except PortMidi, which sends events to a device.

### Ogg Vorbis loop tags

`vorb_registersong` reads two comments (with `ZDOOM_AUDIO_LOOP`, which is defined):

| Comment | Meaning |
| --- | --- |
| `LOOP_START=` | Where a looping song jumps back to. |
| `LOOP_END=` | Where a looping song jumps back from. Missing or 0: the end of the song. |

The value is a sample count or a time `[[hh:]mm:]ss[.fraction]` (`parsetag`); a value it cannot read counts as 0.
If `LOOP_START` is not before `LOOP_END`, `LOOP_START` becomes 0.

## MUS

MUS is converted to a type 0 MIDI file by `mus2mid` (`mus2mid.cpp`; by Ben Ryves, taken from Chocolate Doom according to the comments).
All numbers are little-endian.

### Header (`musheader`)

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | char[4] | `MUS` `1A`. All four bytes are checked. |
| 4 | 2 | uint16 | `scorelength`: not used. |
| 6 | 2 | uint16 | `scorestart`: offset of the first event from the start of the header. |
| 8 | 2 | uint16 | `primarychannels`: not used. |
| 10 | 2 | uint16 | `secondarychannels`: not used. |
| 12 | 2 | uint16 | `instrumentcount`: not used. |

The bytes between offset 14 and `scorestart` (by the field name, the instrument list) are skipped.

### Events

From `scorestart` the lump is a series of groups: one or more events, then a delay.
Each event starts with a descriptor byte:

| Bits | Meaning |
| --- | --- |
| 0-3 | MUS channel 0-15. |
| 4-6 | Event type (below). |
| 7 | Last event of the group: a delay follows it. |

| Type | Data bytes | MIDI output |
| --- | --- | --- |
| 0 Release key | key | Note off (`80`), key & 7F, velocity 0. |
| 1 Press key | key; if key bit 7 is set, a volume byte follows | Note on (`90`), key & 7F, velocity. The volume (& 7F) is kept per channel and used by later notes without one; it starts at 127. |
| 2 Pitch wheel | value 0-255 | Pitch bend (`E0`) of value × 64, as 14 bits. |
| 3 System event | controller 10-14 | Controller (`B0`) with value 0: 10 → 78, 11 → 7B, 12 → 7E, 13 → 7F, 14 → 79 (`controller_map`). Any other number fails the conversion. |
| 4 Change controller | controller, value | Controller 0: program change (`C0`) with value & 7F. Controllers 1-9: controller (`B0`) 1 → 20, 2 → 01, 3 → 07, 4 → 0A, 5 → 0B, 6 → 5B, 7 → 5D, 8 → 40, 9 → 43 (`controller_map`); a value with bit 7 set becomes 7F. A number above 9 fails the conversion. |
| 5, 7 | | Fail the conversion. |
| 6 Score end | none | End of track (`FF 2F 00`). Conversion ends. |

The delay is a variable-length number: 7 bits per byte, most significant first, bit 7 set on every byte but the last.
Delays add up until the next event is written, as its MIDI delta time.

### Channels

MUS channel 15 becomes MIDI channel 9 (percussion).
Every other MUS channel gets the next free MIDI channel in order of first use, skipping 9 (`AllocateMIDIChannel`).
On the first use of a channel the converter writes "all notes off" (controller 7B) on it, before the event itself.

### MIDI output

| Offset | Size | Content |
| --- | --- | --- |
| 0 | 4 | `MThd` |
| 4 | 4 | 6 (big-endian) |
| 8 | 2 | Format 0 |
| 10 | 2 | 1 track |
| 12 | 2 | 70 (0x46) ticks per quarter note |
| 14 | 4 | `MTrk` |
| 18 | 4 | Track length, big-endian, written last |
| 22 | | The events |

No tempo event is written. MIDI players that start from the default tempo (500000 µs per quarter note in `MIDI_spmc`, `MUSIC/midifile.cpp`) play 140 ticks per second.

## MIDI

Standard MIDI files are not described here. `MIDI_LoadFile` (`MUSIC/midifile.cpp`), used by the FluidSynth, OPL and PortMidi players, accepts a file only when:

- it starts with an `MThd` chunk whose size field is 6 (big-endian, as all MIDI numbers);
- the format is 0 or 1 (format 2 is refused), with at least one track;
- each track starts with an `MTrk` chunk header, right after the previous track's last event: events are read up to the End of Track meta event, not by the chunk length, so any other chunk between tracks fails the file;
- every event type is known, and no variable-length number is longer than 4 bytes.

There is no search for a header at another offset, and no RIFF (`RMID`) wrapper support in this reader.

## Variants

The format handling is the same in Doom, Heretic and Hexen. Only the lump names differ; see [the overview](README.md#music-names).

## Limits and validation

| Case | Result |
| --- | --- |
| Lump of 4 bytes or less | Only SDL_mixer is tried. |
| MUS with a bad event type, system event or controller number, or cut short | Conversion fails; the scan for `MUS` `1A` follows. |
| MIDI under 100 bytes | Refused by the OPL player only (`I_OPL_RegisterSong`). |
| No `GENMIDI` lump | Fatal at sound start unless music is off (`nomusicparm`), whatever MIDI player is chosen: the OPL player's start looks it up with `W_GetNumForName`. See [genmidi.md](genmidi.md). |
| Missing music lump in the game's tables | Fatal (`W_GetNumForName` in `dsda_LegacyMusicIndexToLumpNum`). |

## Quirks

- The `MUS` test before the players compares 3 bytes; `mus2mid` compares 4.
- The scan for `MUS` `1A` starts at offset 0. A lump that starts with that signature and fails to convert is converted once more from offset 0, so the scan never looks further.
- The scan's bound is `data + len - sizeof(musheader)`, computed with an unsigned length: for a lump of 5 to 13 bytes it points before the lump (from the code; such a lump does not loop).
- `mus2mid` keeps the per-channel volumes (`channelvelocities`) and the pending delay (`queuedtime`) in static variables that are not reset between conversions. A song whose first note on a channel has no volume byte gets the volume the previous song left on that MIDI channel, not 127. `queuedtime` is cleared whenever an event is written, so only a failed conversion can leave a delay behind for the next one.
- A pitch wheel event cut short at the end of the lump does not fail the conversion (`break`); the next read fails instead.
- The MIDI channel is assigned (and its "all notes off" written) before the event type is checked, so a score end or an invalid event on a new channel still allocates one.
- The comment on `music_players[]` says that order is the detection order; the order actually used is `music_player_order`.

## Checked against

Code only: the repository holds no music lump.

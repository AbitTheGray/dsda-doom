# Sound effect lumps

A sound effect lump holds one sound.
The game reads two kinds: the DMX format (a short header and unsigned 8-bit mono samples), which it plays straight from the lump, and anything else, which it hands to libsndfile and converts to 16-bit mono at the output rate.
All sounds are cached when sound starts, and a short fade is applied to both ends of each.

**Read by:** `I_CacheSounds`, `I_StartSound`, `GetSndData` and the `*DMX*` helpers in `SDL/i_sound.cpp`; `Load_SNDFile` in `SDL/i_sndfile.cpp`; the mixer `I_UpdateSound` in `SDL/i_sound.cpp`.

## Name and lookup

- The lump name comes from the game's sound table (Doom `dspistol`, Heretic `gldhit`), or from `SNDINFO` (Hexen, and named sounds in Doom and Heretic). Every name is listed in [sound-names.md](sound-names.md); see also [the overview](README.md#sound-effect-names).
- `I_GetSfxLumpNum` looks it up with `W_CheckNumForName`: the global namespace, the first 8 characters, case ignored, the last lump of the name wins. There are no markers.
- A missing lump is not an error: the sound is silent.
- The format is told from the contents (below), never from the name.
- All lumps are looked up and cached once, when sound starts (`I_CacheSounds`).

## Which format

| Test (in order) | Format |
| --- | --- |
| Lump of 8 bytes or less | Not played (`I_StartSound` returns before reading it). |
| More than 8 bytes, and the first two bytes are `03 00` (`IsDMXSound`) | DMX. |
| Anything else | Handed to libsndfile (`Load_SNDFile`). |

A lump that starts with `03 00` but fails the DMX length check below is not played. It is not tried with libsndfile.

## DMX layout

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 2 | uint16 | Format: must be 3 (`IsDMXSound` checks the bytes `03 00`). |
| 2 | 2 | uint16 | Sample rate in Hz (`GetDMXSampleRate`). |
| 4 | 4 | uint32 | Number of sample bytes, padding included (`GetDMXLength`). |
| 8 | 16 | uint8[16] | Lead padding: skipped, never played. |
| 24 | length - 32 | uint8[] | The samples played: unsigned 8-bit mono, 128 is silence. |
| 8 + length - 16 | 16 | uint8[16] | Trailing padding: skipped, never played. |
| 8 + length | | | Anything after this is ignored. |

The game does not check that the 16 bytes at each end are padding: it always drops them.
The mixer reads the samples straight from the lump (`I_StartSound` sets `cinfo.data` past the header and lead padding), 8 bits per sample, at the rate from the header.
It steps through them at `rate / output rate` per output sample (or by the pitch table when pitched sounds are on) and interpolates linearly between neighbours.

## Other formats (libsndfile)

`Load_SNDFile` opens the lump from memory with `sf_open_virtual`.
libsndfile is a required library (`prboom2/cmake/DsdaDependencies.cmake`).
Whatever it can open is accepted; the game itself checks only that there is at least one frame and one channel.

- Samples are read as 16-bit integers (`sf_readf_short`), except for the subformats PCM 24, PCM 32, float, double, Vorbis, Opus, ALAC and (with libsndfile 1.1.0 or newer, `HAVE_SNDFILE_MPEG`) MPEG layers I-III, which are read as 32-bit float.
- `GetSndData` converts the result to signed 16-bit mono at the output rate (`snd_samplerate`) with SDL (`ConvertAudioFormat`) when it has more than one channel, a different rate, or float samples.
- The converted sound is kept in a hash table by sound number (`snd_data_hash`), so each lump is converted once.

The standard formats themselves are not described here.

## Fade in and out

`I_CacheSounds` fades the first and last 1 ms of every sound (`SoundFadeMicroseconds`, `FadeInOutMono8`, `FadeInOutMono16`): `rate / 1000` samples at each end, scaled linearly from 0.

- An end is faded only when its outermost sample is not silence (128 for 8-bit, 0 for 16-bit).
- A sound shorter than the fade is left as it is.
- For DMX the fade is written into the lump data itself (`W_GetModifiableLumpData`), on the played samples only (padding excluded).
- Sounds used by a looping (`continuous`) ambient sound are not faded (`dsda_IsLoopingAmbientSFX`), so that the loop has no gap.

## Variants

The format is the same in Doom, Heretic and Hexen. Only the lump names differ; see [the overview](README.md#sound-effect-names).

## Limits and validation

| Case | Result |
| --- | --- |
| Lump of 8 bytes or less | Not played. Zero-length lumps exist in some PWADs (comment in `I_StartSound`). |
| DMX length larger than the lump minus the 8-byte header | Not played (`IsValidDMXSound`). The length is not clamped. |
| DMX length of 32 or less (only padding) | Not played (`IsValidDMXSound`). |
| DMX sample rate | Not checked. A rate of 0 gives a step of 0, so the channel never reaches its end (from the code; not checked at runtime). |
| libsndfile cannot open the lump, or reads fewer frames than it announced | Warning (`Can't open sfx file`), the sound is not played. |
| SDL cannot convert the samples | Warning, the sound is not played. |
| Missing lump | Not an error: the sound is silent (`I_GetSfxLumpNum` uses `W_CheckNumForName`). |

## Quirks

- The DMX sounds in the engine WAD have no padding. `rdatawad`'s `wav_to_doom` (`prboom2/data/rd_sound.cpp`) writes the 8-byte header and the WAV samples, with the length equal to the sample count. The game still drops 16 bytes at each end, so the first and last 16 samples of those sounds are never played.
- PC speaker lumps (`DP*`) are not read.
- For 16-bit samples the mixer interpolates with the next sample (`data[2]`, `data[3]`) while `enddata` is the last byte of the buffer, so on the last sample it reads 2 bytes past the converted buffer (from the code; not checked at runtime). The 8-bit path stays inside the lump.

## Checked against

The six DMX lumps of the engine WAD (`dsda-doom.wad`): `DSDGSIT`, `DSDGATK`, `DSDGACT`, `DSDGDTH`, `DSDGPAIN` (22050 Hz) and `DSSECRET` (11025 Hz).
Each starts with `03 00`, and its length field equals the lump size minus 8.
No sound in another format was available in the repository; that path is described from the code only.

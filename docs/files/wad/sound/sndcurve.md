# SNDCURVE

`SNDCURVE` gives the volume of a sound by its distance from the listener: one byte per map unit.
Its length is the distance at which sounds stop being heard.
It is read once, when sound starts, in all three games.

**Read by:** `S_Init` in `s_sound.cpp` (loads it into `soundCurve`, sets `max_snd_dist` and `dist_adjust`); used by `S_AdjustSoundParams` and `Raven_S_StartSoundAtVolume` in the same file.

## Name and lookup

`SNDCURVE` is a global lump found with `W_GetNumForName`: case ignored, the last one loaded wins.
The engine WAD has one, so normally a PWAD's or the engine WAD's curve is used, not an IWAD's (see [Variants](#variants)).

## Layout

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | N | uint8[N] | `soundCurve[d]`: the volume at distance `d` map units, 0-127 for full range. |

- `max_snd_dist` = N, the lump length. A sound at distance N or more is not heard.
- `dist_adjust` = N / 10 (integer division), used to lower the priority of distant sounds.

## How it is used

The distance is `P_AproxDistance` of the x and y offsets, in whole map units (`>> FRACBITS`).
In Doom, a sound with no origin or played by the listener does not use the curve: it plays at full volume. In Heretic and Hexen such a sound gets distance 0, so `soundCurve[0]`.

| Path | Volume |
| --- | --- |
| Doom (`S_AdjustSoundParams`) | `soundCurve[d] * sfx_volume * 8 >> 7`. With a `volume_factor` (ambient sounds), multiplied by it and capped at 119. |
| Heretic, Hexen, start of a sound (`Raven_S_StartSoundAtVolume`) | `soundCurve[d] * volume * sfx_volume * 8 >> 14`. |
| Heretic, Hexen, update of a playing sound (`S_AdjustSoundParams`) | `soundCurve[d] * sfx_volume * 8 * channel volume >> 14`. |

`sfx_volume` is 0-15, so a curve value of 127 gives 119 at full volume in Doom.
For a point ambient sound (see [sndinfo.md](sndinfo.md)) the distance is first multiplied by its attenuation.
The priority is multiplied by `10 - d / dist_adjust`.

The mixer (`updateSoundParams` in `SDL/i_sound.cpp`) splits the volume into left and right and clamps each to 0-127 with a warning (`leftvol out of bounds`), so curve values above 127 only reach that clamp.

## The engine WAD's curve

The engine WAD (`prboom2/data/lumps/sndcurve.lmp`) has 1200 entries: 127 up to distance 160, then falling linearly to 1, never 0.
A commented-out block in `S_Init` shows how it was made: `127 * (1200 - i) / (1200 - 160)` after the flat part, with 0 replaced by 1.

## Variants

The same lump and code serve Doom, Heretic and Hexen.
Lookup order is PWAD, then the engine WAD, then the IWAD; since the engine WAD has a `SNDCURVE`, a curve in an IWAD is not used. The exception is an IWAD named by a demo footer, which is loaded after the engine WAD ([the WAD page](../README.md#quirks)).

## Limits and validation

| Case | Result |
| --- | --- |
| No `SNDCURVE` at all | Fatal (`W_GetNumForName`). Cannot happen with the engine WAD loaded. |
| Length 0 | Every sound that uses the curve is out of range (distance 0 is not below 0): in Heretic and Hexen that is every sound. Not checked at runtime. |
| Length 1-9 | `dist_adjust` is 0, and the priority line divides by it: an integer division by zero (undefined behaviour) for any sound in range. |
| Values above 127 | Not rejected. The mixer clamps the per-side volume (see above). |
| Value 0 | Volume 0: in Doom, `S_AdjustSoundParams` reports the sound as not audible. |

## Quirks

- A comment in `S_AdjustSoundParams` (`heretic_note: divides by 256 instead of the dist_adjust`) notes a difference for Heretic there; the code divides by `dist_adjust` in all games.

## Checked against

`SNDCURVE` of the engine WAD (`dsda-doom.wad`), identical to `prboom2/data/lumps/sndcurve.lmp`: 1200 bytes, values 1-127, the first 161 entries 127, equal byte for byte to the formula of the commented-out generator.

# Sound and music lumps

Sound effects and music are ordinary lumps, found by name.
The game builds the names from tables in the code (Doom, Heretic) or from a script lump (Hexen's `SNDINFO`).
A few lumps tune how sound is played: the distance curve (`SNDCURVE`), the OPL instrument bank (`GENMIDI`), the SoundFont (`SNDFONT`).
Text lumps name sounds (`SNDINFO`), script door and platform sounds (`SNDSEQ`, Hexen) and change the music inside a map (`MUSINFO`).

Every lump here is looked up by name like any other lump: the last one loaded wins (PWAD over the engine WAD `dsda-doom.wad` over the IWAD), in the global namespace, without regard to case.
See [the WAD page](../README.md) for how lumps are found.

## Pages

| Lump | What it is | Page |
| --- | --- | --- |
| `DS*` (Doom), Heretic and Hexen sound names | A digital sound effect: the DMX format, or any format libsndfile reads. | [sound-effect.md](sound-effect.md) |
| Sound effect names | The lump name of every sound of the three games, generated from the code's tables. | [sound-names.md](sound-names.md) |
| `SNDCURVE` | Volume by distance, one byte per map unit. | [sndcurve.md](sndcurve.md) |
| `D_*` (Doom), `MUS_*` (Heretic), Hexen music | Music: MUS (converted to MIDI), MIDI, or a format a library plays. | [music.md](music.md) |
| `GENMIDI` | The OPL2/OPL3 instrument bank of the OPL music player. | [genmidi.md](genmidi.md) |
| `SNDFONT` | A SoundFont for the FluidSynth music player. | [sndfont.md](sndfont.md) |
| `SNDINFO` | Hexen: sound and map music names. Doom and Heretic: named sounds and ambient sounds. | [sndinfo.md](sndinfo.md) |
| `SNDSEQ` | Hexen: sound sequences for doors, platforms and polyobjects. | [sndseq.md](sndseq.md) |
| `MUSINFO` | Music changers placed in a map. | [musinfo.md](musinfo.md) |

PC speaker sound lumps (`DP*`) are not read: no code looks them up.

## Sound effect names

Each game has a table of `sfxinfo_t` entries (`sounds.hpp`); `sfxinfo_t::name` is the lump name.
`I_GetSfxLumpNum` (`SDL/i_sound.cpp`) looks the name up with `W_CheckNumForName`.
A missing lump is not an error: the sound is silent.
A sound with a `link` plays the lump of the linked sound instead (`dsda_LinkedSFX` in `dsda/sfx.cpp`); see [Compatibility](../../../../Compatibility.md#a-sound-link-ignores-renames-made-after-the-sound-table-grows).

| Game | Table | Lump name |
| --- | --- | --- |
| Doom | `doom_S_sfx` in `sounds.cpp` | The table holds the whole lump name, prefix included: `dspistol`, `dsdgsit`. |
| Heretic | `heretic_S_sfx` in `heretic/sounds.cpp` | The table holds the bare lump name, with no prefix: `gldhit`, `phosht`. |
| Hexen | `hexen_S_sfx` in `hexen/sounds.cpp` | The table holds only a tag name (`PlayerFighterNormalDeath`); the lump name comes from the `SNDINFO` lump, and is `default` when `SNDINFO` gives none. See [sndinfo.md](sndinfo.md). |

The full lists are in [sound-names.md](sound-names.md).

- DEH and BEX name Doom sounds without the `ds` prefix. `deh_sfx_name` (`d_deh.cpp`) adds `ds` to a new name; `dsda_GetDehSFXIndex` (`dsda/sfx.cpp`) skips the first two characters of the table name when it matches one.
- The menu and intermission sounds that all three games add (`dsmnuopn`, `dsinttic`, ...) keep the `ds` prefix in Heretic and Hexen too; see [Optional sounds](../../../optional_sounds.md).
- In Doom and Heretic, `SNDINFO` can add named sounds with any lump name; each gets a new table entry (`dsda_ResolveAmbientSounds` in `dsda/ambient.cpp`).
- The engine WAD supplies `DSDGSIT`, `DSDGATK`, `DSDGACT`, `DSDGDTH`, `DSDGPAIN` (the dog, `killough 11/98: dog sounds` in `sounds.cpp`) and `DSSECRET`.

## Music names

Each game has a table of `musicinfo_t` entries; `dsda_MusicIndexToLumpNum` (`dsda/mapinfo.cpp`) turns a table index into a lump number.
It asks the Hexen rule first (`dsda_HexenMusicIndexToLumpNum` in `dsda/mapinfo/hexen.cpp`, Hexen only: the `SNDINFO` `$MAP` lump, below), then UMAPINFO, then the legacy rule (`dsda_LegacyMusicIndexToLumpNum` in `dsda/mapinfo/legacy.cpp`).
Hexen's `MAPINFO` has no music command, so it never names a music lump ([mapinfo.md](../definitions/mapinfo.md)).

| Game | Table | Lump name |
| --- | --- | --- |
| Doom | `doom_S_music` in `sounds.cpp` | `d_` and the table name (`e1m1` gives `D_E1M1`). |
| Heretic | `heretic_S_music` in `heretic/sounds.cpp` | The table name as it is: `MUS_E1M1`, `MUS_TITL`. |
| Hexen | `hexen_S_music` in `hexen/sounds.cpp` | Maps 1-98: the lump the `SNDINFO` command `$MAP` names. Other music: the table name as it is (`HEXEN`, `HUB`, `HALL`, `ORB`, `CHESS`). |

- The legacy rule formats the name into a 9-byte buffer (`snprintf`), so a name longer than 8 characters is cut. It uses `W_GetNumForName`: a missing music lump is fatal.
- BEX `[MUSIC]` names Doom music without the `d_` prefix (`dsda_GetDehMusicIndex` in `dsda/music.cpp`).
- UMAPINFO `music` and `MUSINFO` name the music lump directly; any lump name works.
- The last table entry (`musinfo`) is a placeholder for music started by `MUSINFO`; it has no lump of its own.
- `S_ChangeMusic` (`s_sound.cpp`) resolves a table entry's lump on its first use and keeps the number.

### Which music a map plays

`dsda_MapMusic` (`dsda/mapinfo.cpp`) chooses: in Hexen, `dsda_HexenMapMusic` takes the entry of the map number, whose lump is the `SNDINFO` `$MAP` lump; otherwise UMAPINFO `music`, if the level sets it and the lump exists; otherwise `dsda_LegacyMapMusic` (`dsda/mapinfo/legacy.cpp`) picks a table entry from the episode and map number (an `idmus` cheat choice comes first):

| Game | Entry |
| --- | --- |
| Doom II (`GameMode::Commercial`) | `runnin` + (map − 1) modulo 35: MAP01 `D_RUNNIN`, MAP02 `D_STALKS`, ... MAP32 `D_ULTIMA`, then MAP33 `D_READ_M`, MAP34 `D_DM2TTL`, MAP35 `D_DM2INT`, MAP36 `D_RUNNIN` again. The order is that of `doom_S_music`. |
| Doom, episodes 1-3 | `e1m1` + (9 × (episode − 1) + map − 1) modulo 32: ExMy (y = 1...9) plays `D_EXMY`. |
| Doom, episode 4 and later | A fixed list by map, (map − 1) modulo 9: E4M1 `D_E3M4`, E4M2 `D_E3M2`, E4M3 `D_E3M3`, E4M4 `D_E1M5`, E4M5 `D_E2M7`, E4M6 `D_E2M4`, E4M7 `D_E2M6`, E4M8 `D_E2M5`, E4M9 `D_E1M9`. |
| Heretic | Entry 9 × (episode − 1) + map − 1 of `heretic_S_music`, modulo 52. Episodes 2-6 reuse songs: see the table below. |
| Hexen | The `$MAP` lump of that map number in `SNDINFO` (`dsda_HexenMapMusic`). |

Heretic's table (`heretic_S_music`), by map:

| Episode | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| E1 | `MUS_E1M1` | `MUS_E1M2` | `MUS_E1M3` | `MUS_E1M4` | `MUS_E1M5` | `MUS_E1M6` | `MUS_E1M7` | `MUS_E1M8` | `MUS_E1M9` |
| E2 | `MUS_E2M1` | `MUS_E2M2` | `MUS_E2M3` | `MUS_E2M4` | `MUS_E1M4` | `MUS_E2M6` | `MUS_E2M7` | `MUS_E2M8` | `MUS_E2M9` |
| E3 | `MUS_E1M1` | `MUS_E3M2` | `MUS_E3M3` | `MUS_E1M6` | `MUS_E1M3` | `MUS_E1M2` | `MUS_E1M5` | `MUS_E1M9` | `MUS_E2M6` |
| E4 | `MUS_E1M6` | `MUS_E1M2` | `MUS_E1M3` | `MUS_E1M4` | `MUS_E1M5` | `MUS_E1M1` | `MUS_E1M7` | `MUS_E1M8` | `MUS_E1M9` |
| E5 | `MUS_E2M1` | `MUS_E2M2` | `MUS_E2M3` | `MUS_E2M4` | `MUS_E1M4` | `MUS_E2M6` | `MUS_E2M7` | `MUS_E2M8` | `MUS_E2M9` |
| E6 | `MUS_E3M2` | `MUS_E3M3` | `MUS_E1M6` | | | | | | |

So a Heretic PWAD that wants its own song for E2M5 must replace `MUS_E1M4`, which E1M4, E4M4 and E5M5 also play.
Maps past E6M3 run into the entries after the map songs: E6M4 plays `MUS_TITL`, E6M5 `MUS_INTR`, E6M6 `MUS_CPTD`, and E6M7 the `MUSINFO` placeholder, which has no name (from the code).

Other music comes from fixed entries:

| Music | Doom | Heretic | Hexen |
| --- | --- | --- | --- |
| Title (demo loop) | `D_INTRO`, `D_DM2TTL` (by demo sequence, `d_main.cpp`) | `MUS_TITL` | `HEXEN` (`hexen/h2_main.cpp`) |
| Intermission | `D_INTER`, Doom II `D_DM2INT` | `MUS_INTR` | `HUB` (`hexen/in_lude.cpp`) |
| Text screen between episodes, end of the game | `D_VICTOR` (Doom 1), `D_READ_M` (others) | `MUS_CPTD` | `HALL`, then `ORB` and `CHESS` (`hexen/f_finale.cpp`) |
| Cast call (Doom II end) | `D_EVIL` | | |
| End of episode 3 (bunny scroll) | `D_BUNNY`; if there is no such lump, the music stops | | |

UMAPINFO can name other lumps for a level and its text screen (`music`, `intermusic`; see [umapinfo.md](../definitions/umapinfo.md#keys)). Hexen's `MAPINFO` cannot: its music comes only from `SNDINFO` and the fixed names above.

## Hexen quirks

- In `dsda_HexenMusicIndexToLumpNum` (`dsda/mapinfo/hexen.cpp`), a map with no `$MAP` entry gets lump number 0, not "no music". `S_ChangeMusic` then hands lump 0 (the first lump of the IWAD) to the music code as a song. What happens next depends on that lump (not checked at runtime).
- The same function returns early for `HexenHub` and the entries after it, so its `switch` cases for `HUB`, `HALL`, `ORB` and `CHESS` are never reached; those names go through the legacy rule instead, with the same result.

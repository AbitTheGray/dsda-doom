# SNDFONT

`SNDFONT` is a SoundFont stored as a lump, for the FluidSynth music player.
The game does not read its contents: it hands the lump to FluidSynth's default SoundFont loader through memory-file callbacks.
The engine WAD carries one, so FluidSynth music works without a SoundFont file.

**Read by:** `fl_init` in `MUSIC/flplayer.cpp`, with the loader callbacks `fl_sfopen`, `fl_sfread`, `fl_sfseek`, `fl_sftell` and `fl_sfclose` in the same file. The player exists only when built with FluidSynth (`HAVE_LIBFLUIDSYNTH`).

## Name and lookup

| Source | Found by |
| --- | --- |
| `SNDFONT` lump | `W_CheckNumForName` (then `W_GetNumForName` in `fl_sfopen`): the global namespace, case ignored, the last `SNDFONT` loaded. `W_LumpNumInPortWad` then says whether it is the engine WAD's. |
| SoundFont file | The `snd_soundfont` setting, searched by `I_FindFile2(snd_soundfont, ".sf2")` in the directories used for WADs ([the WAD page](../README.md#the-iwad)): in each directory the name as given, then the name with `.sf2` appended. An absolute path is found through the current-directory entry. Whether case matters depends on the file system. |

Which one is used is described below.

## Content

Whatever FluidSynth's default loader (`new_fluid_defsfloader`) accepts.
The game checks nothing itself; the format is not described here.
The config file setting is searched with the extension `.sf2` (`I_FindFile2(snd_soundfont, ".sf2")`).

## Which SoundFont is used

`fl_init` picks one when music starts:

1. If a `SNDFONT` lump exists and does not come from the engine WAD (`W_LumpNumInPortWad` is false; so it comes from the IWAD or a PWAD), that lump is used.
2. Otherwise, if `snd_soundfont` is set (default empty), that file is loaded.
3. If no file was tried, or loading it failed, and a `SNDFONT` lump exists, the lump is used: normally the engine WAD's.

The lump is found by name (`W_CheckNumForName`, then `W_GetNumForName` inside `fl_sfopen`): the last `SNDFONT` loaded.

## Variants

The same for Doom, Heretic and Hexen.

## Limits and validation

| Case | Result |
| --- | --- |
| No file tried and no `SNDFONT` lump | Warning `no soundfont detected!`; the FluidSynth player does not start. MIDI goes to the next player. |
| FluidSynth cannot load the chosen SoundFont | Warning `error loading soundfont`; the player does not start. |
| Output rate below 8000 Hz (FluidSynth 2, or 1.1.4 and later) or 22050 Hz (older) | The player does not start, before any SoundFont is looked at. |

## Quirks

- A `SNDFONT` lump in a PWAD or IWAD wins over the `snd_soundfont` setting; the engine WAD's lump loses to it.
- "From the engine WAD" means: from a file whose name ends in `dsda-doom.wad`, compared case-sensitively (`W_LumpNumInPortWad` in `w_wad.cpp`). A PWAD whose name ends that way (`my-dsda-doom.wad`) counts as the engine WAD, and its `SNDFONT` loses to the setting; an engine WAD found as `DSDA-DOOM.WAD` counts as a PWAD, and its `SNDFONT` wins over the setting.
- If `I_FindFile2` does not find the `snd_soundfont` file, its result (a null pointer, from the code) is passed straight to `fluid_synth_sfload`; what FluidSynth does with it was not checked.

## Checked against

`SNDFONT` of the engine WAD (`dsda-doom.wad`, from `prboom2/data/lumps/soundfont/sndfont.lmp`): 3,283,278 bytes, starting with `RIFF`, a size equal to the lump size minus 8, and `sfbk`.
`prboom2/data/lumps/soundfont/CREDITS.txt` names it as the SC-55 sound font by deemster.

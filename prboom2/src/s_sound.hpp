// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *      The not so system specific sound interface.
 */

#pragma once

#include "doomtype.hpp"
#include "sounds.hpp"
#include "p_mobj.hpp"
#include "r_defs.hpp"
#include "doomtype.hpp"

// The most sound effects that can play at once (the limit of `snd_channels`).
inline constexpr int32_t MaxSoundChannels = 32;

#ifdef __cplusplus
extern "C"
{
#endif

//
// Initializes sound stuff, including volume
// Sets channels, SFX and music volume,
//  allocates channel buffer, sets S_sfx lookup.
//
void S_Init();

// Kills all sounds
void S_Stop();

//
// Per level startup code.
// Kills playing sounds at start of level,
//  determines music if any, changes music.
//
void S_Start();

//
// Start sound for thing at <origin>
//  using <sound_id> from sounds.h
//
void S_StartSound(void* origin, SfxId sound_id);
void S_LoopSound(void* origin, SfxId sfx_id, int timeout);

void S_StartSectorSound(sector_t* sector, SfxId sfx_id);
void S_LoopSectorSound(sector_t* sector, SfxId sfx_id, int timeout);

void S_StartMobjSound(mobj_t* mobj, SfxId sfx_id);
void S_LoopMobjSound(mobj_t* mobj, SfxId sfx_id, int timeout);

void S_StartVoidSound(SfxId sfx_id);
void S_StartImportantVoidSound(SfxId sfx_id);
void S_LoopVoidSound(SfxId sfx_id, int timeout);

void S_StartOptionalSound(SfxId sfx_id, SfxId fallback_sfx_id, dboolean important);

void S_StartLineSound(line_t* line, degenmobj_t* soundorg, SfxId sfx_id);

// Will start a sound at a given volume.
void S_StartSoundAtVolume(void* origin, SfxId sound_id, int volume, dboolean important, int loop_timeout);

// killough 4/25/98: mask used to indicate sound origin is player item pickup

// Stop sound for thing at <origin>
void S_StopSound(void* origin);

void S_StopSoundLoops();

extern int full_sounds;
void S_UnlinkSound(void* origin);

// Start music using <music_id> from sounds.h
void S_StartMusic(MusicId music_id);

// Start music using <music_id> from sounds.h, and set whether looping
void S_ChangeMusic(MusicId music_id, int looping);
void S_ChangeMusInfoMusic(int lumpnum, int looping);
dboolean S_ChangeMusicByName(const char* name, dboolean looping);
void S_RestartMusic();

// Stops the music fer sure.
void S_StopMusic();

// Stop and resume music, during game PAUSE.
void S_PauseSound();
void S_ResumeSound();

void S_AdjustAttenuation(float attenuation);
void S_AdjustVolume(float volume);
void S_ResetAdjustments();

//
// Updates music & sounds
//
void S_UpdateSounds();

// machine-independent sound params
extern int default_numChannels;
extern int numChannels;

//jff 3/17/98 holds last IDMUS number, or -1
extern int idmusnum;

// heretic

void S_SetSoundCurve(dboolean fullprocess);
void S_StartAmbientSound(void* origin, SfxId sound_id, int volume);

// hexen

void S_StartSongName(const char* songLump, dboolean loop);
dboolean S_GetSoundPlayingInfo(void* mobj, SfxId sound_id);
SfxId S_GetSoundID(const char* name);

void S_ResetVolume();

void S_ResetSfxVolume();

#ifdef __cplusplus
}
#endif

// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *  System interface for sound.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <algorithm>
#include <array>
#include <iterator>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <math.h>
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif

#include "SDL.h"
#include "SDL_audio.h"
#include "SDL_mutex.h"

#include "SDL_endian.h"

#include "SDL_version.h"
#include "SDL_thread.h"
#define USE_RWOPS
#include "SDL_mixer.h"

#include "z_zone.hpp"

#include "m_swap.hpp"
#include "i_sound.hpp"
#include "i_sndfile.hpp"
#include "m_misc.hpp"
#include "w_wad.hpp"
#include "lprintf.hpp"
#include "s_sound.hpp"

#include "doomdef.hpp"
#include "doomstat.hpp"
#include "doomtype.hpp"

#include "d_main.hpp"
#include "i_system.hpp"

//e6y
#include "e6y.hpp"

#include "dsda/ambient.hpp"
#include "dsda/settings.hpp"
#include "dsda/sfx.hpp"

static dboolean registered_non_rw = false;

typedef struct
{
	// SFX id of the playing sound effect.
	// Used to catch duplicates (like chainsaw).
	SfxId id;
	// The channel step amount...
	unsigned int step;
	// ... and a 0.16 bit remainder of last step.
	unsigned int stepremainder;
	unsigned int samplerate;
	unsigned int bits;
	// The channel data pointers, start and end.
	const unsigned char* data;
	const unsigned char* startdata;
	const unsigned char* enddata;
	// Time/gametic that the channel started playing,
	//  used to determine oldest, which automatically
	//  has lowest priority.
	// In case number of active sounds exceeds
	//  available channels.
	int starttime;
	// left and right channel volume (0-127)
	int leftvol;
	int rightvol;
	dboolean loop;
} channel_info_t;

static channel_info_t channelinfo[MaxSoundChannels];

// Pitch to stepping lookup.
static int steptable[256];

// Volume lookups.
//int   vol_lookup[128 * 256];

// NSM
static int dumping_sound = 0;


// lock for updating any params related to sfx
static SDL_mutex* sfxmutex;
// lock for updating any params related to music
static SDL_mutex* musmutex;

static int pitched_sounds;
int snd_samplerate; // samples per second
static int snd_samplecount;

static const char* snd_midiplayer;

void I_InitSoundParams()
{
	pitched_sounds = dsda_IntConfig(ConfigId::PitchedSounds);

	// TODO: can we reinitialize sound with new sample rate / count?
	if(!snd_samplerate)
		snd_samplerate = dsda_IntConfig(ConfigId::SndSamplerate);
	if(!snd_samplecount)
		snd_samplecount = dsda_IntConfig(ConfigId::SndSamplecount);
}

/* cph
 * stopchan
 * Stops a sound, unlocks the data
 */

static void stopchan(int i)
{
	if(channelinfo[i].data) /* cph - prevent excess unlocks */
	{
		channelinfo[i].data = nullptr;
	}
}

// [FG] support multi-channel samples by converting them to mono first
static Uint8* ConvertAudioFormat(void** data, SDL_AudioSpec* sample, Uint32* len)
{
	SDL_AudioCVT cvt;

	if(SDL_BuildAudioCVT(&cvt,
		sample->format, sample->channels, sample->freq,
		AUDIO_S16, 1, snd_samplerate) < 0)
	{
		Log::Warn("SDL_BuildAudioCVT: {}\n", SDL_GetError());
		return nullptr;
	}

	cvt.len = *len;
	cvt.buf = static_cast<decltype(cvt.buf)>(Z_Malloc(cvt.len * cvt.len_mult));
	memcpy(cvt.buf, *data, cvt.len);

	if(SDL_ConvertAudio(&cvt) < 0)
	{
		Z_Free(cvt.buf);
		Log::Warn("SDL_ConvertAudio: {}\n", SDL_GetError());
		return nullptr;
	}

	Z_Free(*data);

	sample->channels = 1;
	sample->format = AUDIO_S16;
	sample->freq = snd_samplerate;
	*data = cvt.buf;
	*len = cvt.len_cvt;

	return static_cast<Uint8 *>(*data);
}

typedef struct snd_data_s
{
	SfxId sfxid;
	unsigned char* data;
	int samplelen;
	int samplerate;
	struct snd_data_s* next;
} snd_data_t;

// The number of buckets in the hash of decoded sounds.
static constexpr int32_t SndDataHashSize = 32;
static snd_data_t* snd_data_hash[SndDataHashSize];

static snd_data_t* GetSndData(SfxId sfxid, const unsigned char* data, size_t len)
{
	int key;
	snd_data_t* target = nullptr;

	key = (std::to_underlying(sfxid) % SndDataHashSize);

	if(snd_data_hash[key])
	{
		snd_data_t* rover = snd_data_hash[key];

		while(rover)
		{
			if(rover->sfxid == sfxid)
			{
				target = rover;
				break;
			}

			rover = rover->next;
		}
	}

	if(target == nullptr)
	{
		SDL_AudioSpec sample;
		void* sampledata;
		Uint32 samplelen = (Uint32)len;

		if(Load_SNDFile(data, &sample, &sampledata, &samplelen) == nullptr)
		{
			Log::Warn("Can't open sfx file: {}\n", S_sfx[std::to_underlying(sfxid)].name);
			return nullptr;
		}

		if(sample.channels != 1 || sample.freq != snd_samplerate
			|| SDL_AUDIO_ISFLOAT(sample.format))
		{
			if(ConvertAudioFormat(&sampledata, &sample, &samplelen) == nullptr)
			{
				Z_Free(sampledata);
				return nullptr;
			}
		}

		target = static_cast<snd_data_t*>(Z_Malloc(sizeof(*target)));

		target->sfxid = sfxid;
		target->data = static_cast<unsigned char *>(sampledata);
		target->samplelen = samplelen;
		target->samplerate = sample.freq;

		// use head insertion
		target->next = snd_data_hash[key];
		snd_data_hash[key] = target;
	}

	return target;
}

// How long each sound fades in at its start and out at its end, in microseconds.
static constexpr int32_t SoundFadeTime = 1000;

static void FadeInOutMono16(short* data, int len, int rate)
{
	const int fadelen = rate * SoundFadeTime / 1000000;
	int i;

	if(len < fadelen)
		return;

	if(data[0] != 0)
	{
		for(i = 0; i < fadelen; i++)
		{
			data[i] = data[i] * i / fadelen;
		}
	}

	if(data[len - 1] != 0)
	{
		for(i = 0; i < fadelen; i++)
		{
			data[len - 1 - i] = data[len - 1 - i] * i / fadelen;
		}
	}
}

static void FadeInOutMono8(byte* data, int len, int rate)
{
	const int fadelen = rate * SoundFadeTime / 1000000;
	int i;

	if(len < fadelen)
		return;

	if(data[0] != 128)
	{
		for(i = 0; i < fadelen; i++)
		{
			data[i] = (data[i] - 128) * i / fadelen + 128;
		}
	}

	if(data[len - 1] != 128)
	{
		for(i = 0; i < fadelen; i++)
		{
			data[len - 1 - i] = (data[len - 1 - i] - 128) * i / fadelen + 128;
		}
	}
}

// The size of the header of a sound lump in DMX format (Doom's own), in bytes.
static constexpr int32_t DmxHeaderSize = 8;
// The padding at each end of the samples of such a lump, in samples (one byte each); it is not played.
static constexpr int32_t DmxPaddingSize = 16;

inline static int GetDMXSampleRate(const byte* data)
{
	return ((data[3] << 8) | data[2]);
}

inline static dboolean IsValidDMXSound(int dmx_len, int len)
{
	// Don't play DMX format sound lumps that think they're longer than they
	// really are, only contain padding, or are shorter than the padding size.
	return (dmx_len <= len - DmxHeaderSize && dmx_len > DmxPaddingSize * 2);
}

inline static int GetDMXLength(const byte* data)
{
	// Read the encoded number of samples. This value includes padding.
	return ((data[7] << 24) | (data[6] << 16) | (data[5] << 8) | data[4]);
}

inline static dboolean IsDMXSound(const byte* data, int len)
{
	return len > DmxHeaderSize && data[0] == 0x03 && data[1] == 0x00;
}

void I_CacheSounds()
{
	for(int32_t i = 1; i < num_sfx; i++)
	{
		const SfxId id = static_cast<SfxId>(i);
		int lump = I_GetSfxLumpNum(&S_sfx[i]);
		if(lump >= 0)
		{
			const byte* data = static_cast<const byte*>(W_LumpByNum(lump));
			int len = W_LumpLength(lump);

			if(IsDMXSound(data, len))
			{
				int dmx_len = GetDMXLength(data);

				if(IsValidDMXSound(dmx_len, len) && !dsda_IsLoopingAmbientSFX(id))
				{
					const int dmx_rate = GetDMXSampleRate(data);
					byte* dmx_data = static_cast<byte *>(W_GetModifiableLumpData(lump));
					dmx_data = &dmx_data[DmxHeaderSize + DmxPaddingSize];
					dmx_len -= DmxPaddingSize * 2;
					FadeInOutMono8(dmx_data, dmx_len, dmx_rate);
				}
			}
			else
			{
				snd_data_t* snd_data = GetSndData(id, data, len);

				if(snd_data && !dsda_IsLoopingAmbientSFX(id))
				{
					len = snd_data->samplelen / sizeof(short);
					FadeInOutMono16((short*)snd_data->data, len, snd_data->samplerate);
				}
			}
		}
	}
}

//
// This function adds a sound to the
//  list of currently active sounds,
//  which is maintained as a given number
//  (eight, usually) of internal channels.
// Returns a handle.
//

static int addsfx(SfxId sfxid, int channel, const channel_info_t* cinfo)
{
	channel_info_t* ci = channelinfo + channel;

	stopchan(channel);

	ci->data = cinfo->data;
	ci->enddata = cinfo->enddata;
	ci->samplerate = cinfo->samplerate;
	ci->bits = cinfo->bits;

	ci->stepremainder = 0;
	// Should be gametic, I presume.
	ci->starttime = gametic;

	ci->startdata = ci->data;

	// Preserve sound SFX id,
	//  e.g. for avoiding duplicates of chainsaw.
	ci->id = sfxid;

	return channel;
}

static int getSliceSize()
{
	int limit, n;

	if(snd_samplecount >= 32)
		return snd_samplecount * snd_samplerate / 11025;

	limit = snd_samplerate / TicRate;

	// Try all powers of two, not exceeding the limit.

	for(n = 0; ; ++n)
	{
		// 2^n <= limit < 2^n+1 ?

		if((1 << (n + 1)) > limit)
		{
			return (1 << n);
		}
	}

	// Should never happen?

	return 1024;
}

static void updateSoundParams(int handle, sfx_params_t* params)
{
	int slot = handle;
	int rightvol;
	int leftvol;

#ifdef RANGECHECK
	if((handle < 0) || (handle >= MaxSoundChannels))
		Log::Fatal("I_UpdateSoundParams: handle out of range");
#endif

	channelinfo[slot].loop = params->loop;

	// Set stepping
	// MWM 2000-12-24: Calculates proportion of channel samplerate
	// to global samplerate for mixing purposes.
	// Patched to shift left *then* divide, to minimize roundoff errors
	// as well as to use SAMPLERATE as defined above, not to assume 11025 Hz
	if(pitched_sounds)
		channelinfo[slot].step = (unsigned int)(((uint64_t)channelinfo[slot].samplerate * steptable[params->pitch]) / snd_samplerate);
	else
		channelinfo[slot].step = ((channelinfo[slot].samplerate << 16) / snd_samplerate);

	// Separation, that is, orientation/stereo.
	//  range is: 1 - 256
	params->separation += 1;

	// Per left/right channel.
	//  x^2 separation,
	//  adjust volume properly.
	leftvol = params->volume - ((params->volume * params->separation * params->separation) >> 16);
	params->separation = params->separation - 257;
	rightvol = params->volume - ((params->volume * params->separation * params->separation) >> 16);

	// Sanity check, clamp volume.
	if(rightvol < 0 || rightvol > 127)
	{
		rightvol = rightvol < 0 ? 0 : 127;
		Log::Warn("rightvol out of bounds\n");
	}

	if(leftvol < 0 || leftvol > 127)
	{
		leftvol = leftvol < 0 ? 0 : 127;
		Log::Warn("leftvol out of bounds\n");
	}

	// Get the proper lookup table piece
	//  for this volume level???
	channelinfo[slot].leftvol = leftvol;
	channelinfo[slot].rightvol = rightvol;
}

void I_UpdateSoundParams(int handle, sfx_params_t* params)
{
	SDL_LockMutex(sfxmutex);
	updateSoundParams(handle, params);
	SDL_UnlockMutex(sfxmutex);
}

//
// SFX API
// Note: this was called by S_Init.
// However, whatever they did in the
// old DPMS based DOS version, this
// were simply dummies in the Linux
// version.
// See soundserver initdata().
//
void I_SetChannels()
{
	// Init internal lookups (raw data, mixing buffer, channels).
	// This function sets up internal lookups used during
	//  the mixing process.
	int i;
	//int   j;

	int* steptablemid = steptable + 128;

	// Okay, reset internal mixing channels to zero.
	for(i = 0; i < MaxSoundChannels; i++)
	{
		memset(&channelinfo[i], 0, sizeof(channel_info_t));
	}

	// This table provides step widths for pitch parameters.
	for(i = -128; i < 128; i++)
		steptablemid[i] = (int)(pow(1.2, (double)i / 64.0) * 65536.0);


	// Generates volume lookup tables
	//  which also turn the unsigned samples
	//  into signed samples.
	/*
	for (i = 0 ; i < 128 ; i++)
	for (j = 0 ; j < 256 ; j++)
	{
		// proff - made this a little bit softer, because with
		// full volume the sound clipped badly
		vol_lookup[i * 256 + j] = (i * (j - 128) * 256) / 191;
		//vol_lookup[i*256+j] = (i*(j-128)*256)/127;
	}
	*/
}

//
// Retrieve the raw data lump index
//  for a given SFX name.
//
int I_GetSfxLumpNum(sfxinfo_t* sfx)
{
	if(sfx->link != SfxId::None)
		sfx = dsda_LinkedSFX(sfx->link);

	if(!sfx->name)
		return LumpNotFound;

	return W_CheckNumForName(sfx->name); //e6y: make missing sounds non-fatal
}

//
// Starting a sound means adding it
//  to the current list of active sounds
//  in the internal channels.
// As the SFX info struct contains
//  e.g. a pointer to the raw data,
//  it is ignored.
// As our sound handling does not handle
//  priority, it is ignored.
// Pitching (that is, increased speed of playback)
//  is set, but currently not used by mixing.
//
int I_StartSound(SfxId id, int channel, sfx_params_t* params)
{
	const unsigned char* data;
	int lump;
	size_t len;
	snd_data_t* snd_data = nullptr;
	channel_info_t cinfo = {};

	if((channel < 0) || (channel >= MaxSoundChannels))
#ifdef RANGECHECK
	Log::Fatal("I_StartSound: handle out of range");
#else
		return -1;
#endif

	lump = S_sfx[std::to_underlying(id)].lumpnum;

	// We will handle the new SFX.
	// Set pointer to raw data.
	len = W_LumpLength(lump);

	// e6y: Crash with zero-length sounds.
	// Example wad: dakills (http://www.doomworld.com/idgames/index.php?id=2803)
	// The entries DSBSPWLK, DSBSPACT, DSSWTCHN and DSSWTCHX are all zero-length sounds
	if(len <= DmxHeaderSize) return -1;

	// do the lump caching outside the SDL_LockAudio/SDL_UnlockAudio pair
	// use locking which makes sure the sound data is in a malloced area and
	// not in a memory mapped one
	data = (const unsigned char*)W_LockLumpNum(lump);

	if(IsDMXSound(data, len))
	{
		const int dmx_len = GetDMXLength(data);

		if(IsValidDMXSound(dmx_len, len))
		{
			cinfo.data = &data[DmxHeaderSize + DmxPaddingSize];
			cinfo.enddata = &cinfo.data[dmx_len - DmxPaddingSize * 2 - 1];
			cinfo.samplerate = GetDMXSampleRate(data);
			cinfo.bits = 8;
		}
		else
		{
			return -1;
		}
	}
	else
	{
		snd_data = GetSndData(id, data, len);

		if(snd_data)
		{
			cinfo.data = snd_data->data;
			cinfo.enddata = &cinfo.data[snd_data->samplelen - 1];
			cinfo.samplerate = snd_data->samplerate;
			cinfo.bits = 16;
		}
		else
		{
			return -1;
		}
	}

	SDL_LockMutex(sfxmutex);

	// Returns a handle (not used).
	addsfx(id, channel, &cinfo);
	updateSoundParams(channel, params);

	SDL_UnlockMutex(sfxmutex);


	return channel;
}



void I_StopSound(int handle)
{
#ifdef RANGECHECK
	if((handle < 0) || (handle >= MaxSoundChannels))
		Log::Fatal("I_StopSound: handle out of range");
#endif

	SDL_LockMutex(sfxmutex);
	stopchan(handle);
	SDL_UnlockMutex(sfxmutex);
}


dboolean I_SoundIsPlaying(int handle)
{
#ifdef RANGECHECK
	if((handle < 0) || (handle >= MaxSoundChannels))
		Log::Fatal("I_SoundIsPlaying: handle out of range");
#endif

	return channelinfo[handle].data != nullptr;
}


dboolean I_AnySoundStillPlaying()
{
	dboolean result = false;
	int i;

	for(i = 0; i < MaxSoundChannels; i++)
		result |= channelinfo[i].data != nullptr;

	return result;
}


//
// This function loops all active (internal) sound
//  channels, retrieves a given number of samples
//  from the raw sound data, modifies it according
//  to the current (internal) channel parameters,
//  mixes the per channel samples into the given
//  mixing buffer, and clamping it to the allowed
//  range.
//
// This function currently supports only 16bit.
//

static void UpdateMusic(void* buff, unsigned nsamp);

static void I_UpdateSound(void* unused, Uint8* stream, int len)
{
	// Mix current sound data.
	// Data, from raw sound, for right and left.
	// register unsigned char sample;
	int dl;
	int dr;

	// Pointers in audio stream, left, right, end.
	signed short* leftout;
	signed short* rightout;
	signed short* leftend;
	// Step in stream, left and right, thus two.
	int step;

	// Mixing channel index.
	int chan;

	if(snd_midiplayer == nullptr) // This is but a temporary fix. Please do remove after a more definitive one!
		memset(stream, 0, len);

	// NSM: when dumping sound, ignore the callback calls and only
	// service dumping calls
	if(dumping_sound && unused != (void*)0xdeadbeef)
		return;

	// do music update
	if(registered_non_rw)
	{
		SDL_LockMutex(musmutex);
		UpdateMusic(stream, len / 4);
		SDL_UnlockMutex(musmutex);
	}

	SDL_LockMutex(sfxmutex);
	// Left and right channel
	//  are in audio stream, alternating.
	leftout = (signed short*)stream;
	rightout = ((signed short*)stream) + 1;
	step = 2;

	// Determine end, for left channel only
	//  (right channel is implicit).
	leftend = leftout + (len / 4) * step;

	// Mix sounds into the mixing buffer.
	// Loop over step*SAMPLECOUNT,
	//  that is 512 values for two channels.
	while(leftout != leftend)
	{
		// Reset left/right value.
		//dl = 0;
		//dr = 0;
		dl = *leftout;
		dr = *rightout;

		// Love thy L2 chache - made this a loop.
		// Now more channels could be set at compile time
		//  as well. Thus loop those  channels.
		for(chan = 0; chan < numChannels; chan++)
		{
			channel_info_t* ci = channelinfo + chan;

			// Check channel, if active.
			if(ci->data)
			{
				int s;
				// Get the raw data from the channel.
				// no filtering
				//int s = channelinfo[chan].data[0] * 0x10000 - 0x800000;

				// linear filtering
				// the old SRC did linear interpolation back into 8 bit, and then expanded to 16 bit.
				// this does interpolation and 8->16 at same time, allowing slightly higher quality
				if(ci->bits == 16)
				{
					s = (short)(ci->data[0] | (ci->data[1] << 8)) * (255 - (ci->stepremainder >> 8))
						+ (short)(ci->data[2] | (ci->data[3] << 8)) * (ci->stepremainder >> 8);
				}
				else
				{
					s = ((unsigned int)ci->data[0] * (0x10000 - ci->stepremainder))
						+ ((unsigned int)ci->data[1] * (ci->stepremainder))
						- 0x800000; // convert to signed
				}


				// Add left and right part
				//  for this channel (sound)
				//  to the current data.
				// Adjust volume accordingly.

				// full loudness (vol=127) is actually 127/191

				dl += ci->leftvol * s / 49152;  // >> 15;
				dr += ci->rightvol * s / 49152; // >> 15;

				// Increment index ???
				ci->stepremainder += ci->step;

				// MSB is next sample???
				if(ci->bits == 16)
					ci->data += (ci->stepremainder >> 16) * 2;
				else
					ci->data += ci->stepremainder >> 16;

				// Limit to LSB???
				ci->stepremainder &= 0xffff;

				// Check whether we are done.
				if(ci->data >= ci->enddata)
				{
					if(ci->loop)
						ci->data = ci->startdata;
					else
						stopchan(chan);
				}
			}
		}

		// Clamp to range. Left hardware channel.
		// Has been char instead of short.
		// if (dl > 127) *leftout = 127;
		// else if (dl < -128) *leftout = -128;
		// else *leftout = dl;

		if(dl > SHRT_MAX)
			*leftout = SHRT_MAX;
		else if(dl < SHRT_MIN)
			*leftout = SHRT_MIN;
		else
			*leftout = (signed short)dl;

		// Same for right hardware channel.
		if(dr > SHRT_MAX)
			*rightout = SHRT_MAX;
		else if(dr < SHRT_MIN)
			*rightout = SHRT_MIN;
		else
			*rightout = (signed short)dr;

		// Increment current pointers in stream
		leftout += step;
		rightout += step;
	}
	SDL_UnlockMutex(sfxmutex);
}

static dboolean sound_was_initialized;

// The name in `snd_device` that stands for the system's default device.
static constexpr const char* AudioDeviceDefault = "Default";

std::array<const char*, MaxAudioDevices + 1> audio_devices_list {};

// Owns the names that `audio_devices_list` points to.
static std::vector<std::string> audio_device_names;

// The name of the open device; empty for the default device.
static std::string current_audio_device;

// The list is built once at startup, so anything plugged in afterward will need a restart
static void I_ListAudioDevices()
{
	audio_device_names.clear();

	const int32_t count = SDL_GetNumAudioDevices(0);
	for(int32_t i = 0; i < count && audio_device_names.size() + 1 < MaxAudioDevices; ++i)
	{
		const char* name = SDL_GetAudioDeviceName(i, 0);
		if(name)
			audio_device_names.emplace_back(name);
	}

	audio_devices_list.fill(nullptr);
	audio_devices_list[0] = AudioDeviceDefault;
	for(size_t i = 0; i < audio_device_names.size(); ++i)
		audio_devices_list[i + 1] = audio_device_names[i].c_str();
}

[[nodiscard]]
static bool I_DeviceInList(const char* name)
{
	return name[0] && std::ranges::any_of(
		audio_device_names,
		[name](const std::string& device) { return !strcasecmp(device.c_str(), name); }
	);
}

// The configured device, or null for the default one. A device that does not exist resets the setting for this session.
[[nodiscard]]
static const char* I_ResolveAudioDevice()
{
	const char* configured = dsda_StringConfig(ConfigId::SndDevice);

	if(configured && strcasecmp(configured, AudioDeviceDefault) && I_DeviceInList(configured))
		return configured;

	if(!configured || strcmp(configured, AudioDeviceDefault))
		dsda_HackStringConfig(ConfigId::SndDevice, AudioDeviceDefault, false);

	return nullptr;
}

// Opens the device (null: the default one), or the default device if that fails.
[[nodiscard]]
static bool I_OpenAudioDevice(const int32_t audio_rate, const int32_t audio_channels, const int32_t audio_buffers, const char* snd_device)
{
	const auto open = [=](const char* device)
	{
		return Mix_OpenAudioDevice(audio_rate, MIX_DEFAULT_FORMAT, audio_channels, audio_buffers, device, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE) >= 0;
	};

	if(open(snd_device))
		return true;

	Log::Warn("couldn't open audio device \"{}\" ({})\n", snd_device ? snd_device : "default", SDL_GetError());

	if(snd_device)
	{
		Log::Warn("falling back to default audio device\n");
		if(open(nullptr))
			return true;
	}

	Log::Warn("couldn't open audio with desired format ({})\n", SDL_GetError());
	return false;
}

void I_ChangeAudioDevice()
{
	if(!sound_was_initialized || dumping_sound)
		return;

	const char* snd_device = I_ResolveAudioDevice();

	if(!strcasecmp(snd_device ? snd_device : "", current_audio_device.c_str()))
		return;

	S_StopMusic();

	SDL_LockMutex(sfxmutex);
	for(int32_t i = 0; i < MaxSoundChannels; ++i)
		stopchan(i);
	SDL_UnlockMutex(sfxmutex);

	Mix_HaltMusic();
	Mix_CloseAudio();
	SDL_CloseAudio();

	if(!I_OpenAudioDevice(snd_samplerate, 2, getSliceSize(), snd_device))
	{
		Log::Error("audio device switch failed, sound disabled\n");
		sound_was_initialized = false;
		return;
	}

	Mix_QuerySpec(&snd_samplerate, nullptr, nullptr);

	Mix_SetPostMix(I_UpdateSound, nullptr);

	SDL_PauseAudio(0);

	current_audio_device = snd_device ? snd_device : "";

	S_RestartMusic();

	Log::Info("switched audio output to \"{}\"\n", current_audio_device);
}

void I_ShutdownSound()
{
	if(sound_was_initialized)
	{
		Mix_CloseAudio();
		SDL_CloseAudio();

		sound_was_initialized = false;

		if(sfxmutex)
		{
			SDL_DestroyMutex(sfxmutex);
			sfxmutex = nullptr;
		}
	}
}

void I_InitSound()
{
	int audio_rate;
	int audio_channels;
	int audio_buffers;

	I_InitSoundParams();

	if(sound_was_initialized || (nomusicparm && nosfxparm))
		return;

	if(SDL_InitSubSystem(SDL_INIT_AUDIO))
	{
		Log::Warn("Couldn't initialize SDL audio ({}))\n", SDL_GetError());
		nosfxparm = true;
		nomusicparm = true;
		return;
	}

	// Secure and configure sound device first.
	Log::Debug("I_InitSound: ");

	audio_rate = snd_samplerate;
	audio_channels = 2;
	audio_buffers = getSliceSize();

	I_ListAudioDevices();

	const char* snd_device = I_ResolveAudioDevice();

	if(snd_device)
		Log::Debug("opening configured audio device \"{}\"\n", snd_device);

	if(!I_OpenAudioDevice(audio_rate, audio_channels, audio_buffers, snd_device))
	{
		nosfxparm = true;
		nomusicparm = true;
		return;
	}

	// [FG] feed actual sample frequency back into config variable
	Mix_QuerySpec(&snd_samplerate, nullptr, nullptr);

	sound_was_initialized = true;

	current_audio_device = snd_device ? snd_device : "";

	Mix_SetPostMix(I_UpdateSound, nullptr);

	Log::Debug(" configured audio device with {} samples/slice\n", audio_buffers);

	I_AtExit(I_ShutdownSound, true, "I_ShutdownSound", ExitPriority::Normal);

	sfxmutex = SDL_CreateMutex();

	if(!nomusicparm)
		I_InitMusic();

	Log::Debug("I_InitSound: sound module ready\n");
	SDL_PauseAudio(0);
}


// NSM sound capture routines

// silences sound output, and instead allows sound capture to work
// call this before sound startup
void I_SetSoundCap()
{
	dumping_sound = 1;
}

// grabs len samples of audio (16 bit interleaved)
unsigned char* I_GrabSound(int len)
{
	static unsigned char* buffer = nullptr;
	static size_t buffer_size = 0;
	size_t size;

	if(!dumping_sound)
		return nullptr;

	size = len * 4;
	if(!buffer || size > buffer_size)
	{
		buffer_size = size * 4;
		buffer = (unsigned char*)Z_Realloc(buffer, buffer_size);
	}

	if(buffer)
	{
		memset(buffer, 0, size);
		I_UpdateSound((void*)0xdeadbeef, buffer, size);
	}
	return buffer;
}



// NSM helper routine for some of the streaming audio
void I_ResampleStream(void* dest, unsigned nsamp, void (*proc)(void* dest, unsigned nsamp), unsigned sratein, unsigned srateout)
{
	// assumes 16 bit signed interleaved stereo

	unsigned i;
	int j = 0;

	short* sout = (short*)dest;

	static short* sin = nullptr;
	static unsigned sinsamp = 0;

	static unsigned remainder = 0;
	unsigned step = (sratein << 16) / (unsigned)srateout;

	unsigned nreq = (step * nsamp + remainder) >> 16;

	if(nreq > sinsamp)
	{
		sin = (short*)Z_Realloc(sin, (nreq + 1) * 4);
		if(!sinsamp) // avoid pop when first starting stream
			sin[0] = sin[1] = 0;
		sinsamp = nreq;
	}

	proc(sin + 2, nreq);

	for(i = 0; i < nsamp; i++)
	{
		*sout++ = ((unsigned)sin[j + 0] * (0x10000 - remainder) +
			(unsigned)sin[j + 2] * remainder) >> 16;
		*sout++ = ((unsigned)sin[j + 1] * (0x10000 - remainder) +
			(unsigned)sin[j + 3] * remainder) >> 16;
		remainder += step;
		j += remainder >> 16 << 1;
		remainder &= 0xffff;
	}
	sin[0] = sin[nreq * 2];
	sin[1] = sin[nreq * 2 + 1];
}

//
// MUSIC API.
//

static void UpdateMusic(void* buff, unsigned nsamp);
static int RegisterSong(const void* data, size_t len);
static int RegisterSongEx(const void* data, size_t len, int try_mus2mid);
static void UnRegisterSong(int handle);
static void StopSong(int handle);
static void ResumeSong(int handle);
static void PauseSong(int handle);
static void PlaySong(int handle, int looping);

#include "mus2mid.hpp"

#include "MUSIC/musicplayer.hpp"
#include "MUSIC/oplplayer.hpp"
#include "MUSIC/madplayer.hpp"
#include "MUSIC/xmpplayer.hpp"
#include "MUSIC/flplayer.hpp"
#include "MUSIC/vorbisplayer.hpp"
#include "MUSIC/portmidiplayer.hpp"

static Mix_Music* music[2] = {nullptr, nullptr};

// Some tracks are directly streamed from the RWops;
// we need to free them in the end
static SDL_RWops* rwops_stream = nullptr;

// note that the "handle" passed around by s_sound is ignored
// however, a handle is maintained for the individual music players

static const music_player_t* music_players[] =
{
	// until some ui work is done, the order these appear is the autodetect order.
	// of particular importance:  things that play mus have to be last, because
	// mus2midi very often succeeds even on garbage input
	&vorb_player,      // vorbisplayer.h
	&mp_player,        // madplayer.h
	&xmp_player,       // xmpplayer.h
	&fl_player,        // flplayer.h
	&opl_synth_player, // oplplayer.h
	&pm_player,        // portmidiplayer.h
	nullptr
};
// How many music players there are, without the null that ends `music_players`.
static constexpr int32_t MusicPlayerCount = static_cast<int32_t>(std::size(music_players)) - 1;

static int music_player_was_init[MusicPlayerCount];

// The names of the music players, as their `name()` returns them.
static constexpr std::string_view VorbisPlayerName = "vorbis player";
static constexpr std::string_view MadPlayerName = "mad mp3 player";
static constexpr std::string_view XmpPlayerName = "libxmp tracker player";
static constexpr std::string_view FluidSynthPlayerName = "fluidsynth midi player";
static constexpr std::string_view OplPlayerName = "opl synth player";
static constexpr std::string_view PortMidiPlayerName = "portmidi midi player";

// order in which players are to be tried
static std::array<std::string_view, MusicPlayerCount> music_player_order = {
	XmpPlayerName,
	VorbisPlayerName,
	MadPlayerName,
	FluidSynthPlayerName,
	OplPlayerName,
	PortMidiPlayerName,
};

const char* midiplayers[std::to_underlying(MidiPlayerName::Last) + 1] = {
	"fluidsynth", "opl", "portmidi", nullptr
};

static int current_player = -1;
static const void* music_handle = nullptr;

static void* mus2mid_conversion_data = nullptr;

void I_ShutdownMusic()
{
	int i;
	S_StopMusic();

	for(i = 0; music_players[i]; i++)
	{
		if(music_player_was_init[i])
			music_players[i]->shutdown();
	}

	if(musmutex)
	{
		SDL_DestroyMutex(musmutex);
		musmutex = nullptr;
	}
}

void I_InitMusic()
{
	int i;
	musmutex = SDL_CreateMutex();

	// todo not so greedy
	for(i = 0; music_players[i]; i++)
		music_player_was_init[i] = music_players[i]->init(snd_samplerate);

	I_AtExit(I_ShutdownMusic, true, "I_ShutdownMusic", ExitPriority::Normal);
}

// Derived value (not saved, accounts for muted music)
static int music_volume;

void I_ResetMusicVolume()
{
	snd_MusicVolume = dsda_IntConfig(ConfigId::MusicVolume);

	if(nomusicparm)
		return;

	if(dsda_MuteMusic())
		music_volume = 0;
	else
		music_volume = snd_MusicVolume;

	Mix_VolumeMusic(music_volume * 8);

	if(music_handle)
	{
		SDL_LockMutex(musmutex);
		music_players[current_player]->setvolume(music_volume);
		SDL_UnlockMutex(musmutex);
	}
}

void I_PlaySong(int handle, int looping)
{
	if(registered_non_rw)
	{
		PlaySong(handle, looping);
		return;
	}

	if(music[handle])
	{
		//Mix_FadeInMusic(music[handle], looping ? -1 : 0, 500);
		Mix_PlayMusic(music[handle], looping ? -1 : 0);

		// haleyjd 10/28/05: make sure volume settings remain consistent
		I_ResetMusicVolume();
	}
}

void I_PauseSong(int handle)
{
	if(registered_non_rw)
	{
		PauseSong(handle);
		return;
	}

	switch(dsda_IntConfig(ConfigId::MusPauseOpt))
	{
		case 0:
			I_StopSong(handle);
			break;
		case 1:
			switch(Mix_GetMusicType(nullptr))
			{
				case MUS_NONE:
					break;
				default:
					Mix_PauseMusic();
					break;
			}
			break;
	}
	// Default - let music continue
}

void I_ResumeSong(int handle)
{
	if(registered_non_rw)
	{
		ResumeSong(handle);
		return;
	}

	switch(dsda_IntConfig(ConfigId::MusPauseOpt))
	{
		case 0:
			I_PlaySong(handle, 1);
			break;
		case 1:
			switch(Mix_GetMusicType(nullptr))
			{
				case MUS_NONE:
					break;
				default:
					Mix_ResumeMusic();
					break;
			}
			break;
	}
	/* Otherwise, music wasn't stopped */
}

void I_StopSong(int handle)
{
	if(registered_non_rw)
	{
		StopSong(handle);
		return;
	}

	// halt music playback
	Mix_HaltMusic();
}

void I_UnRegisterSong(int handle)
{
	if(registered_non_rw)
	{
		UnRegisterSong(handle);
		return;
	}

	if(music[handle])
	{
		Mix_FreeMusic(music[handle]);
		music[handle] = nullptr;

		// Free RWops
		if(rwops_stream != nullptr)
		{
			//SDL_FreeRW(rwops_stream);
			rwops_stream = nullptr;
		}
	}
}

int I_RegisterSong(const void* data, size_t len)
{
	registered_non_rw = false;

	if(RegisterSong(data, len))
		return 0;

	// e6y: new logic by me
	// Now you can hear title music in deca.wad
	// http://www.doomworld.com/idgames/index.php?id=8808
	// Ability to use mp3 and ogg as inwad lump

	music[0] = nullptr;

	rwops_stream = SDL_RWFromConstMem(data, len);
	if(rwops_stream)
	{
		music[0] = Mix_LoadMUS_RW(rwops_stream, SDL_FALSE);
	}

	// Failed to load
	if(!music[0])
	{
		// Conversion failed, free everything
		if(rwops_stream != nullptr)
		{
			//SDL_FreeRW(rwops_stream);
			rwops_stream = nullptr;
		}

		Log::Error("Error loading song: {}\n", Mix_GetError());
	}

	return (0);
}

static void PlaySong(int handle, int looping)
{
	if(music_handle)
	{
		SDL_LockMutex(musmutex);
		music_players[current_player]->play(music_handle, looping);
		music_players[current_player]->setvolume(music_volume);
		SDL_UnlockMutex(musmutex);
	}
}

static void PauseSong(int handle)
{
	if(!music_handle)
		return;

	SDL_LockMutex(musmutex);
	switch(dsda_IntConfig(ConfigId::MusPauseOpt))
	{
		case 0:
			music_players[current_player]->stop();
			break;
		case 1:
			music_players[current_player]->pause();
			break;
		default: // Default - let music continue
			break;
	}
	SDL_UnlockMutex(musmutex);
}

static void ResumeSong(int handle)
{
	if(!music_handle)
		return;

	SDL_LockMutex(musmutex);
	switch(dsda_IntConfig(ConfigId::MusPauseOpt))
	{
		case 0: // i'm not sure why we can guarantee looping=true here,
			// but that's what the old code did
			music_players[current_player]->play(music_handle, 1);
			break;
		case 1:
			music_players[current_player]->resume();
			break;
		default: // Default - music was never stopped
			break;
	}
	SDL_UnlockMutex(musmutex);
}

static void StopSong(int handle)
{
	if(music_handle)
	{
		SDL_LockMutex(musmutex);
		music_players[current_player]->stop();
		SDL_UnlockMutex(musmutex);
	}
}

static void UnRegisterSong(int handle)
{
	if(music_handle)
	{
		SDL_LockMutex(musmutex);
		music_players[current_player]->unregistersong(music_handle);
		music_handle = nullptr;
		if(mus2mid_conversion_data)
		{
			Z_Free(mus2mid_conversion_data);
			mus2mid_conversion_data = nullptr;
		}
		SDL_UnlockMutex(musmutex);
	}
}

// returns 1 on success, 0 on failure
static int RegisterSongEx(const void* data, size_t len, int try_mus2mid)
{
	int i, j;

	MEMFILE* instream;
	MEMFILE* outstream;
	void* outbuf;
	size_t outbuf_len;
	int result;

	if(music_handle)
		UnRegisterSong(0);

	// e6y: new logic by me
	// Now you can hear title music in deca.wad
	// http://www.doomworld.com/idgames/index.php?id=8808
	// Ability to use mp3 and ogg as inwad lump

	if(len > 4 && memcmp(data, "MUS", 3) != 0)
	{
		// The header has no MUS signature
		// Let's try to load this song directly

		// go through music players in order
		int found = 0;

		for(j = 0; j < MusicPlayerCount; j++)
		{
			found = 0;
			for(i = 0; music_players[i]; i++)
			{
				if(music_players[i]->name() == music_player_order[j])
				{
					found = 1;
					if(music_player_was_init[i])
					{
						const void* temp_handle = music_players[i]->registersong(data, len);
						if(temp_handle)
						{
							SDL_LockMutex(musmutex);
							current_player = i;
							music_handle = temp_handle;
							SDL_UnlockMutex(musmutex);
							Log::Debug("RegisterSongEx: Using player {}\n", music_players[i]->name());
							return 1;
						}
					}
					else
						Log::Debug("RegisterSongEx: Music player {} on preferred list but it failed to init\n", music_players[i]->name());
				}
			}
			if(!found)
				Log::Debug("RegisterSongEx: Couldn't find preferred music player {} in list\n  (typo or support not included at compile time)\n", music_player_order[j]);
		}
		// load failed
	}

	// load failed? try mus2mid
	if(len > 4 && try_mus2mid)
	{
		instream = mem_fopen_read(data, len);
		outstream = mem_fopen_write();

		// e6y: from chocolate-doom
		// New mus -> mid conversion code thanks to Ben Ryves <benryves@benryves.com>
		// This plays back a lot of music closer to Vanilla Doom - eg. tnt.wad map02
		result = mus2mid(instream, outstream);
		if(result != 0)
		{
			size_t muslen = len;
			const unsigned char* musptr = (const unsigned char*)data;

			// haleyjd 04/04/10: scan forward for a MUS header. Evidently DMX was
			// capable of doing this, and would skip over any intervening data. That,
			// or DMX doesn't use the MUS header at all somehow.
			while(musptr < (const unsigned char*)data + len - sizeof(musheader))
			{
				// if we found a likely header start, reset the mus pointer to that location,
				// otherwise just leave it alone and pray.
				if(!strncmp((const char*)musptr, "MUS\x1a", 4))
				{
					mem_fclose(instream);
					instream = mem_fopen_read(musptr, muslen);
					result = mus2mid(instream, outstream);
					break;
				}

				musptr++;
				muslen--;
			}
		}
		if(result == 0)
		{
			mem_get_buf(outstream, &outbuf, &outbuf_len);

			// recopy so we can free the MEMFILE
			mus2mid_conversion_data = static_cast<void*>(Z_Malloc(outbuf_len));
			if(mus2mid_conversion_data)
				memcpy(mus2mid_conversion_data, outbuf, outbuf_len);

			mem_fclose(instream);
			mem_fclose(outstream);

			if(mus2mid_conversion_data)
			{
				return RegisterSongEx(mus2mid_conversion_data, outbuf_len, 0);
			}
		}
	}

	Log::Error("RegisterSongEx: Failed\n");
	return 0;
}


static int RegisterSong(const void* data, size_t len)
{
	int result;

	result = RegisterSongEx(data, len, 1);

	if(result)
		registered_non_rw = true;

	return result;
}

static void UpdateMusic(void* buff, unsigned nsamp)
{
	if(!music_handle)
	{
		memset(buff, 0, nsamp * 4);
		return;
	}

	music_players[current_player]->render(buff, nsamp);
}

void M_ChangeMIDIPlayer()
{
	snd_midiplayer = dsda_StringConfig(ConfigId::SndMidiplayer);

	if(!strcasecmp(snd_midiplayer, midiplayers[std::to_underlying(MidiPlayerName::Fluidsynth)]))
	{
		music_player_order[3] = FluidSynthPlayerName;
		music_player_order[4] = OplPlayerName;
		music_player_order[5] = PortMidiPlayerName;
	}
	else if(!strcasecmp(snd_midiplayer, midiplayers[std::to_underlying(MidiPlayerName::Opl)]))
	{
		music_player_order[3] = OplPlayerName;
		music_player_order[4] = FluidSynthPlayerName;
		music_player_order[5] = PortMidiPlayerName;
	}
	else if(!strcasecmp(snd_midiplayer, midiplayers[std::to_underlying(MidiPlayerName::Portmidi)]))
	{
		music_player_order[3] = PortMidiPlayerName;
		music_player_order[4] = FluidSynthPlayerName;
		music_player_order[5] = OplPlayerName;
	}

	S_StopMusic();
	S_RestartMusic();
}

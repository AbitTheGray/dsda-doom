// SPDX-License-Identifier: GPL-2.0-or-later

#include "doomdef.hpp"
#include "doomstat.hpp"
#include "m_random.hpp"
#include "s_sound.hpp"
#include "sounds.hpp"
#include "r_defs.hpp"
#include "r_state.hpp"
#include "sc_man.hpp"
#include "lprintf.hpp"
#include "w_wad.hpp"
#include "p_setup.hpp"
#include "hexen/p_anim.hpp"
#include "p_spec.hpp"

#include "dsda/map_format.hpp"
#include "dsda/mapinfo.hpp"

#include "p_anim.hpp"

static constexpr const char* AnimationScriptName = "ANIMDEFS";

// The keywords the ANIMDEFS parser compares against (upstream's SCI_ names).
static constexpr const char* SciFlat = "flat";
static constexpr const char* SciTexture = "texture";
static constexpr const char* SciPic = "pic";
static constexpr const char* SciTics = "tics";
static constexpr const char* SciRand = "rand";

static constexpr int32_t MaxFrameDefinitions = 96;
static constexpr int32_t LightningSpecial = 198;
static constexpr int32_t LightningSpecial2 = 199;
[[maybe_unused]] static constexpr int32_t SkyChangeSpecial = 200;

typedef struct
{
	int index;
	int tics;
} frameDef_t;

static void P_LightningFlash();

fixed_t Sky1ScrollDelta;
fixed_t Sky2ScrollDelta;

animDef_t AnimDefs[MaxAnimDefs];
static frameDef_t FrameDefs[MaxFrameDefinitions];
static int AnimDefCount;
static dboolean LevelHasLightning;
int NextLightningFlash;
int LightningFlash;
static int* LightningLightLevels;

void P_AnimateCompatibleSurfaces()
{
	// nothing in doom
}

void P_AnimateHereticSurfaces()
{
	int i;
	line_t* line;

	// Update scrolling texture offsets
	for(i = 0; i < numlinespecials; i++)
	{
		line = linespeciallist[i];
		switch(line->special)
		{
			case 48: // Effect_Scroll_Left
				sides[line->sidenum[0]].textureoffset += FRACUNIT;
				break;
			case 99: // Effect_Scroll_Right
				sides[line->sidenum[0]].textureoffset -= FRACUNIT;
				break;
		}
	}
}

void P_AnimateZDoomSurfaces()
{
	// MAP_FORMAT_TODO: P_AnimateZDoomSurfaces
	// The linespeciallist stuff isn't relevant (using doom scrollers)
	// AnimDef stuff will come later
	// Skies / lightning as well
}

void P_AnimateHexenSurfaces()
{
	int i;
	animDef_t* ad;
	line_t* line;

	// Animate flats and textures
	for(i = 0; i < AnimDefCount; i++)
	{
		ad = &AnimDefs[i];
		ad->tics--;
		if(ad->tics == 0)
		{
			if(ad->currentFrameDef == ad->endFrameDef)
			{
				ad->currentFrameDef = ad->startFrameDef;
			}
			else
			{
				ad->currentFrameDef++;
			}
			ad->tics = FrameDefs[ad->currentFrameDef].tics;
			if(ad->tics > 255)
			{
				// Random tics
				ad->tics = (ad->tics >> 16)
					+ P_Random(RandomClass::Hexen) % ((ad->tics & 0xff00) >> 8);
			}
			if(ad->type == AnimType::Flat)
			{
				flattranslation[ad->index] =
					FrameDefs[ad->currentFrameDef].index;
			}
			else
			{
				// Texture
				texturetranslation[ad->index] =
					FrameDefs[ad->currentFrameDef].index;
			}
		}
	}

	// Update scrolling textures
	for(i = 0; i < numlinespecials; i++)
	{
		line = linespeciallist[i];
		switch(line->special)
		{
			case 100: // Scroll_Texture_Left
				sides[line->sidenum[0]].textureoffset += line->special_args[0] << 10;
				break;
			case 101: // Scroll_Texture_Right
				sides[line->sidenum[0]].textureoffset -= line->special_args[0] << 10;
				break;
			case 102: // Scroll_Texture_Up
				sides[line->sidenum[0]].rowoffset += line->special_args[0] << 10;
				break;
			case 103: // Scroll_Texture_Down
				sides[line->sidenum[0]].rowoffset -= line->special_args[0] << 10;
				break;
		}
	}

	// Update sky column offsets
	Sky1ColumnOffset += Sky1ScrollDelta;
	Sky2ColumnOffset += Sky2ScrollDelta;

	if(LevelHasLightning)
	{
		if(!NextLightningFlash || LightningFlash)
		{
			P_LightningFlash();
		}
		else
		{
			NextLightningFlash--;
		}
	}
}

void P_AnimateSurfaces()
{
	map_format.animate_surfaces();
}

static void P_LightningFlash()
{
	int i;
	sector_t* tempSec;
	int* tempLight;
	dboolean foundSec;
	int flashLight;

	if(LightningFlash)
	{
		LightningFlash--;
		if(LightningFlash)
		{
			tempLight = LightningLightLevels;
			tempSec = sectors;
			for(i = 0; i < numsectors; i++, tempSec++)
			{
				if(tempSec->ceilingpic == skyflatnum
					|| tempSec->special == LightningSpecial
					|| tempSec->special == LightningSpecial2)
				{
					if(*tempLight < tempSec->lightlevel - 4)
					{
						tempSec->lightlevel -= 4;
					}
					tempLight++;
				}
			}
		}
		else
		{
			// remove the alternate lightning flash special
			tempLight = LightningLightLevels;
			tempSec = sectors;
			for(i = 0; i < numsectors; i++, tempSec++)
			{
				if(tempSec->ceilingpic == skyflatnum
					|| tempSec->special == LightningSpecial
					|| tempSec->special == LightningSpecial2)
				{
					tempSec->lightlevel = *tempLight;
					tempLight++;
				}
			}
			Sky1Texture = dsda_Sky1Texture();
		}
		return;
	}
	LightningFlash = (P_Random(RandomClass::Hexen) & 7) + 8;
	flashLight = 200 + (P_Random(RandomClass::Hexen) & 31);
	tempSec = sectors;
	tempLight = LightningLightLevels;
	foundSec = false;
	for(i = 0; i < numsectors; i++, tempSec++)
	{
		if(tempSec->ceilingpic == skyflatnum
			|| tempSec->special == LightningSpecial
			|| tempSec->special == LightningSpecial2)
		{
			*tempLight = tempSec->lightlevel;
			if(tempSec->special == LightningSpecial)
			{
				tempSec->lightlevel += 64;
				if(tempSec->lightlevel > flashLight)
				{
					tempSec->lightlevel = flashLight;
				}
			}
			else if(tempSec->special == LightningSpecial2)
			{
				tempSec->lightlevel += 32;
				if(tempSec->lightlevel > flashLight)
				{
					tempSec->lightlevel = flashLight;
				}
			}
			else
			{
				tempSec->lightlevel = flashLight;
			}
			if(tempSec->lightlevel < *tempLight)
			{
				tempSec->lightlevel = *tempLight;
			}
			tempLight++;
			foundSec = true;
		}
	}
	if(foundSec)
	{
		Sky1Texture = dsda_Sky2Texture(); // set alternate sky
		S_StartVoidSound(SfxId::HexenThunderCrash);
	}
	// Calculate the next lighting flash
	if(!NextLightningFlash)
	{
		if(P_Random(RandomClass::Hexen) < 50)
		{
			// Immediate Quick flash
			NextLightningFlash = (P_Random(RandomClass::Hexen) & 15) + 16;
		}
		else
		{
			if(P_Random(RandomClass::Hexen) < 128 && !(leveltime & 32))
			{
				NextLightningFlash = ((P_Random(RandomClass::Hexen) & 7) + 2) * TicRate;
			}
			else
			{
				NextLightningFlash = ((P_Random(RandomClass::Hexen) & 15) + 5) * TicRate;
			}
		}
	}
}

void P_ForceLightning()
{
	NextLightningFlash = 0;
}

void P_InitLightning()
{
	int i;
	int secCount;

	if(!dsda_MapLightning())
	{
		LevelHasLightning = false;
		LightningFlash = 0;
		return;
	}
	LightningFlash = 0;
	secCount = 0;
	for(i = 0; i < numsectors; i++)
	{
		if(sectors[i].ceilingpic == skyflatnum
			|| sectors[i].special == LightningSpecial
			|| sectors[i].special == LightningSpecial2)
		{
			secCount++;
		}
	}
	if(secCount)
	{
		LevelHasLightning = true;
	}
	else
	{
		LevelHasLightning = false;
		return;
	}
	LightningLightLevels = (int*)Z_MallocLevel(secCount * sizeof(int));
	NextLightningFlash = ((P_Random(RandomClass::Hexen) & 15) + 5) * TicRate; // don't flash at level start
}

void P_InitFTAnims()
{
	int base;
	int mod;
	int fd;
	animDef_t* ad;
	dboolean ignore;
	dboolean done;

	if(!map_format.animdefs) return;

	fd = 0;
	ad = AnimDefs;
	AnimDefCount = 0;
	SC_OpenLump(AnimationScriptName);
	while(SC_GetString())
	{
		if(AnimDefCount == MaxAnimDefs)
		{
			Log::Fatal("P_InitFTAnims: too many AnimDefs.");
		}
		if(SC_Compare(SciFlat))
		{
			ad->type = AnimType::Flat;
		}
		else if(SC_Compare(SciTexture))
		{
			ad->type = AnimType::Texture;
		}
		else
		{
			SC_ScriptError(nullptr);
		}
		SC_MustGetString(); // Name
		ignore = false;
		if(ad->type == AnimType::Flat)
		{
			if(!W_LumpNameExists2(sc_String, LumpNamespace::Flats))
			{
				ignore = true;
			}
			else
			{
				ad->index = R_FlatNumForName(sc_String);
			}
		}
		else
		{
			// Texture
			if(R_CheckTextureNumForName(sc_String) == TextureNotFound)
			{
				ignore = true;
			}
			else
			{
				ad->index = R_TextureNumForName(sc_String);
			}
		}
		ad->startFrameDef = fd;
		done = false;
		while(done == false)
		{
			if(SC_GetString())
			{
				if(SC_Compare(SciPic))
				{
					if(fd == MaxFrameDefinitions)
					{
						Log::Fatal("P_InitFTAnims: too many FrameDefs.");
					}
					SC_MustGetNumber();
					if(ignore == false)
					{
						FrameDefs[fd].index = ad->index + sc_Number - 1;
					}
					SC_MustGetString();
					if(SC_Compare(SciTics))
					{
						SC_MustGetNumber();
						if(ignore == false)
						{
							FrameDefs[fd].tics = sc_Number;
							fd++;
						}
					}
					else if(SC_Compare(SciRand))
					{
						SC_MustGetNumber();
						base = sc_Number;
						SC_MustGetNumber();
						if(ignore == false)
						{
							mod = sc_Number - base + 1;
							FrameDefs[fd].tics = (base << 16) + (mod << 8);
							fd++;
						}
					}
					else
					{
						SC_ScriptError(nullptr);
					}
				}
				else
				{
					SC_UnGet();
					done = true;
				}
			}
			else
			{
				done = true;
			}
		}
		if((ignore == false) && (fd - ad->startFrameDef < 2))
		{
			Log::Fatal("P_InitFTAnims: AnimDef has framecount < 2.");
		}
		if(ignore == false)
		{
			ad->endFrameDef = fd - 1;
			ad->currentFrameDef = ad->endFrameDef;
			ad->tics = 1; // Force 1st game tic to animate
			AnimDefCount++;
			ad++;
		}
	}
	SC_Close();
}

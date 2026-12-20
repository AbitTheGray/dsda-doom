// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//  DSDA MapInfo U

#include <utility>

#include "doomstat.hpp"
#include "dsda/mapinfo/legacy.hpp"
#include "f_finale.hpp"
#include "g_game.hpp"
#include "lprintf.hpp"
#include "p_enemy.hpp"
#include "p_spec.hpp"
#include "r_state.hpp"
#include "umapinfo.hpp"
#include "v_video.hpp"
#include "w_wad.hpp"
#include "wi_stuff.hpp"

#include "dsda/args.hpp"
#include "dsda/global.hpp"
#include "dsda/map_format.hpp"
#include "dsda/mapinfo.hpp"
#include "dsda/palette.hpp"

#include "u.hpp"

static struct MapEntry* gamemapinfo;
static struct MapEntry* lastmapinfo;
static struct MapEntry* nextmapinfo;

static struct MapEntry* dsda_UMapEntry(int gameepisode, int gamemap)
{
	char lumpname[9];
	unsigned i;

	snprintf(lumpname, sizeof(lumpname), "%s", VANILLA_MAP_LUMP_NAME(gameepisode, gamemap));

	for(i = 0; i < Maps.mapcount; i++)
		if(!stricmp(lumpname, Maps.maps[i].lumpname))
			return &Maps.maps[i];

	return nullptr;
}

int dsda_UNameToMap(int* found, const char* name, int* episode, int* map)
{
	return false;
}

int dsda_UFirstMap(int* episode, int* map)
{
	return false;
}

int dsda_UNewGameMap(int* episode, int* map)
{
	return false;
}

int dsda_UResolveWarp(int* args, int arg_count, int* episode, int* map)
{
	return false;
}

int dsda_UNextMap(int* episode, int* map)
{
	const char* name = nullptr;

	if(!gamemapinfo)
		return false;

	if(gamemapinfo->nextsecret[0])
		name = gamemapinfo->nextsecret;
	else if(gamemapinfo->nextmap[0])
		name = gamemapinfo->nextmap;
	else if(gamemapinfo->finale >= MapinfoFinale::Standard)
	{
		*episode = 1;
		*map = 1;

		return true;
	}

	if(name)
		return dsda_NameToMap(name, episode, map);

	return false;
}

int dsda_UPrevMap(int* episode, int* map)
{
	int i;

	if(!gamemapinfo)
		return false;

	for(i = 0; i < Maps.mapcount; ++i)
		if(
			Maps.maps[i].nextsecret[0] &&
			!stricmp(Maps.maps[i].nextsecret, gamemapinfo->lumpname)
		)
			return dsda_NameToMap(Maps.maps[i].lumpname, episode, map);

	for(i = 0; i < Maps.mapcount; ++i)
		if(
			Maps.maps[i].nextmap[0] &&
			!stricmp(Maps.maps[i].nextmap, gamemapinfo->lumpname)
		)
			return dsda_NameToMap(Maps.maps[i].lumpname, episode, map);

	return dsda_NameToMap(gamemapinfo->lumpname, episode, map);
}

int dsda_UShowNextLocBehaviour(ShowNextLocFlag* behaviour)
{
	if(!gamemapinfo)
		return false;

	// ShowNextLocFlag::Done means something different for Heretic
	//
	// Heretic: "finalintermission -> endgame"
	// Doom:    "intermission -> next map or endgame"

	const bool intermission_end = heretic
		? gamemapinfo->finale >= MapinfoFinale::Standard
		: gamemapinfo->finale != MapinfoFinale::None;

	if(intermission_end)
		*behaviour = ShowNextLocFlag::Done;
	else
		*behaviour = ShowNextLocFlag::Location | ShowNextLocFlag::Episodal;

	return true;
}

int dsda_USkipDrawShowNextLoc(int* skip)
{
	if(!gamemapinfo)
		return false;

	*skip = gamemapinfo->finale >= MapinfoFinale::Standard;

	return true;
}

void dsda_UUpdateMapInfo()
{
	gamemapinfo = dsda_UMapEntry(gameepisode, gamemap);
}

void dsda_UUpdateLastMapInfo()
{
	lastmapinfo = gamemapinfo;
	nextmapinfo = nullptr;
}

void dsda_UUpdateNextMapInfo()
{
	nextmapinfo = dsda_UMapEntry(wminfo.nextep + 1, wminfo.next + 1);
}

int dsda_UResolveCLEV(int* clev, int* episode, int* map)
{
	if(dsda_UMapEntry(*episode, *map))
	{
		*clev = true;

		return true;
	}

	return false;
}

int dsda_UResolveINIT(int* init)
{
	return false;
}

int dsda_UMusicIndexToLumpNum(int* lump, int music_index)
{
	return false;
}

int dsda_UMapMusic(int* music_index, int* music_lump, int episode, int map)
{
	int lump;
	struct MapEntry* entry = dsda_UMapEntry(episode, map);

	if(!entry || !entry->music[0])
		return false;

	lump = W_CheckNumForName(entry->music);

	if(lump == LumpNotFound)
		return false;

	*music_index = -1;
	*music_lump = lump;

	return true;
}

int dsda_UIntermissionMusic(int* music_index, int* music_lump)
{
	return false;
}

int dsda_UInterMusic(int* music_index, int* music_lump)
{
	int lump;

	if(!gamemapinfo)
		return false;

	if(!gamemapinfo->intermusic[0])
		return false;

	lump = W_CheckNumForName(gamemapinfo->intermusic);

	if(lump == LumpNotFound)
		return false;

	*music_index = -1;
	*music_lump = lump;

	return true;
}

int dsda_UStartFinale()
{
	if(!gamemapinfo)
		return false;

	if(secretexit && gamemapinfo->intertextsecret && (gamemapinfo->flags & UMapinfoFlags::InterTextSecretClear) == UMapinfoFlags{})
		finaletext = gamemapinfo->intertextsecret;
	else if(!secretexit && gamemapinfo->intertext && (gamemapinfo->flags & UMapinfoFlags::InterTextClear) == UMapinfoFlags{})
		finaletext = gamemapinfo->intertext;

	// this is to avoid a crash on a missing text in the last map.
	if(!finaletext)
		finaletext = "The End";

	if(gamemapinfo->interbackdrop[0])
	{
		if(W_LumpNameExists(gamemapinfo->interbackdrop) &&
			!W_LumpNameExists2(gamemapinfo->interbackdrop, LumpNamespace::Flats))
			finalepatch = gamemapinfo->interbackdrop;
		else
			finaleflat = gamemapinfo->interbackdrop;
	}

	if(!finaleflat)
		finaleflat = "FLOOR4_8"; // use a single fallback for all maps.

	endpic = gamemapinfo->endpic;
	endpalette = gamemapinfo->endpalette;
	finaletype = gamemapinfo->finale;

	if(gamemapinfo->endpalette[0])
	{
		dsda_PlayPalData(PlaypalIndex::Custom)->lump_name = gamemapinfo->endpalette;
		dsda_InitPlayPal(PlaypalIndex::Custom);
	}

	return true;
}

int dsda_UFTicker()
{

	int next_level = false;

	if(!demo_compatibility || allow_incompatibility)
		WI_checkForAccelerate();
	else
	{
		int i;

		for(i = 0; i < g_maxplayers; i++)
			if(players[i].cmd.buttons != static_cast<ButtonCode>(0))
				next_level = true;
	}

	if(!next_level)
	{
		// advance animation
		finalecount++;

		if(finalestage == FinaleScreen::Text)
		{
			float speed = demo_compatibility ? FinaleTextSpeed : Get_TextSpeed();

			if(
				finalecount > strlen(finaletext) * speed + (midstage ? FinaleNewTextWait : FinaleTextWait) ||
				(midstage && acceleratestage)
			)
				next_level = true;
		}
	}

	if(next_level)
	{
		if(!secretexit && gamemapinfo->finale >= MapinfoFinale::Standard)
		{
			if(gamemapinfo->finale == MapinfoFinale::Cast)
			{
				F_StartCast(nullptr, nullptr, true);
				return false; // let go of finale ownership
			}
			else
			{
				if(gamemapinfo->finale == MapinfoFinale::Standard)
					return false; // let legacy code select episode ending

				finalecount = 0;
				finalestage = FinaleScreen::Art;
				wipegamestate = (GameState)-1; // force a wipe
				if(gamemapinfo->finale == MapinfoFinale::Scroll)
					F_StartScroll(nullptr, nullptr, nullptr, true);
			}
		}
		else
			gameaction = GameAction::WorldDone; // next level, e.g. MAP07
	}

	return true; // keep finale ownership
}

void dsda_UFDrawer()
{

	switch(finalestage)
	{
		case FinaleScreen::Text:
			if(finaletext)
			{
				F_TextWrite();
			}
			break;
		case FinaleScreen::Art:
			if(gamemapinfo->endpalette[0] && playpal_index != PlaypalIndex::Custom)
			{
				V_SetPlayPal(PlaypalIndex::Custom);
			}

			if(gamemapinfo->finale == MapinfoFinale::Scroll)
			{
				F_BunnyScroll();
			}
			else if(gamemapinfo->endpic[0])
			{
				// e6y: wide-res
				V_ClearBorder();
				V_DrawNamePatchFS(0, 0, 0, gamemapinfo->endpic, ColorRange::Default, PatchTranslation::Stretch);
			}
			break;
		case FinaleScreen::Cast:
			F_CastDrawer();
			break;
		case FinaleScreen::Title:
			V_DrawRawScreen("TITLEPIC"); // Palette change has ended, just show the title
			break;
	}
}

// numbossactions == 0 means to use the defaults.
// `MapInfo_BossActionClear` means to do nothing.
// positive values mean to check the list of boss actions and run all that apply.
int dsda_UBossAction(mobj_t* mo)
{
	int i;
	line_t junk;

	// no bossaction from umapinfo entry, use legacy fallback
	if(!gamemapinfo)
		return false;

	// bossactions have been cleared, clear legacy as well
	if((gamemapinfo->flags & UMapinfoFlags::BossActionClear) != UMapinfoFlags{})
		return true;

	// umapinfo bossaction exists, but is incomplete / invalid, use legacy fallback
	if(!gamemapinfo->numbossactions)
		return false;

	for(i = 0; i < gamemapinfo->numbossactions; i++)
		if(gamemapinfo->bossactions[i].type == mo->type)
			break;

	if(i >= gamemapinfo->numbossactions)
		return true; // no matches found

	if(!P_CheckBossDeath(mo))
		return true;

	for(i = 0; i < gamemapinfo->numbossactions; i++)
	{
		if(gamemapinfo->bossactions[i].type == mo->type)
		{
			junk = *lines;
			junk.special = (short)gamemapinfo->bossactions[i].special;
			COLLAPSE_SPECIAL_ARGS(junk.special_args, gamemapinfo->bossactions[i].args);

			if(gamemapinfo->bossactions[i].is_param)
			{
				P_ExecuteZDoomLineSpecial(junk.special, junk.special_args, nullptr, 0, mo);
			}
			else
			{
				// use special semantics for line activation to block problem types.
				if(!P_UseSpecialLine(mo, &junk, 0, true))
					map_format.cross_special_line(&junk, 0, mo, true);
			}
		}
	}

	return true;
}

int dsda_UMapLumpName(const char** name, int episode, int map)
{
	return false;
}

int dsda_UMapAuthor(const char** author)
{
	if(!gamemapinfo)
		return false;

	*author = gamemapinfo->author;

	return true;
}

int dsda_UHUTitle(dsda_string_t* str)
{
	const char* s;

	if(!gamemapinfo || !gamemapinfo->levelname)
		return false;

	s = (gamemapinfo->label) ? gamemapinfo->label : gamemapinfo->lumpname;

	if((gamemapinfo->flags & UMapinfoFlags::LabelClear) == UMapinfoFlags{})
		dsda_StringPrintF(str, "%s: %s", s, gamemapinfo->levelname);
	else
		dsda_StringPrintF(str, "%s", gamemapinfo->levelname);

	return true;
}

int dsda_USkyTexture(int* sky)
{
	if(!gamemapinfo || !gamemapinfo->skytexture[0])
		return false;

	*sky = R_TextureNumForName(gamemapinfo->skytexture);

	return true;
}

int dsda_UPrepareInitNew()
{
	return false;
}
int dsda_UPrepareIntermission(DoCompletedFlag* result)
{
	const char* next = "";

	if(!gamemapinfo)
		return false;

	if(gamemapinfo->finale >= MapinfoFinale::Standard
		&& (gamemapinfo->flags & UMapinfoFlags::NoIntermission) != UMapinfoFlags{})
	{
		*result = DoCompletedFlag::Victory;

		return true;
	}

	wminfo.partime = gamemapinfo->partime;
	wminfo.modified_partime = true;

	if(!wminfo.partime)
	{

		dsda_LegacyParTime(&wminfo.fake_partime, &wminfo.modified_partime);
	}

	if(secretexit)
		next = gamemapinfo->nextsecret;

	if(next[0] == 0)
		next = gamemapinfo->nextmap;

	if(next[0])
	{
		dsda_NameToMap(next, &wminfo.nextep, &wminfo.next);

		wminfo.nextep--;
		wminfo.next--;

		if(wminfo.nextep != wminfo.epsd)
		{
			int i;

			for(i = 0; i < g_maxplayers; i++)
				players[i].didsecret = false;
		}

		wminfo.didsecret = players[consoleplayer].didsecret;

		*result = DoCompletedFlag{};

		return true;
	}

	return false;
}

int dsda_UPrepareFinale(WorldDoneFlag* result)
{
	if(!gamemapinfo)
		return false;

	if(secretexit && (gamemapinfo->intertextsecret || (gamemapinfo->flags & UMapinfoFlags::InterTextSecretClear) != UMapinfoFlags{}))
	{
		*result = (gamemapinfo->flags & UMapinfoFlags::InterTextSecretClear) == UMapinfoFlags{}
			? WorldDoneFlag::StartFinale
			: WorldDoneFlag{};
		return true;
	}
	else if(!secretexit && (gamemapinfo->intertext || (gamemapinfo->flags & UMapinfoFlags::InterTextClear) != UMapinfoFlags{}))
	{
		*result = (gamemapinfo->flags & UMapinfoFlags::InterTextClear) == UMapinfoFlags{}
			? WorldDoneFlag::StartFinale
			: WorldDoneFlag{};
		return true;
	}
	else if(gamemapinfo->finale >= MapinfoFinale::Standard && !secretexit)
	{
		*result = WorldDoneFlag::Victory;

		return true;
	}

	return false;
}

void dsda_ULoadMapInfo()
{
	int p;

	if(dsda_Flag(ArgId::Nomapinfo) || hexen)
		return;

	p = -1;
	while((p = W_ListNumFromName("UMAPINFO", p)) >= 0)
	{
		const unsigned char* lump = (const unsigned char*)W_LumpByNum(p);
		ParseUMapInfo(lump, W_LumpLength(p), [](const std::string_view message) { Log::Fatal("{}", message); });
	}
}

int dsda_UExitPic(const char** exit_pic)
{
	if(!lastmapinfo || !lastmapinfo->exitpic[0])
		return false;

	*exit_pic = lastmapinfo->exitpic;

	return true;
}

int dsda_UEnterPic(const char** enter_pic)
{
	if(!nextmapinfo || !nextmapinfo->enterpic[0])
		return false;

	*enter_pic = nextmapinfo->enterpic;

	return true;
}

int dsda_UBorderTexture(const char** border_texture)
{
	return false;
}

int dsda_UPrepareEntering()
{
	if(!nextmapinfo)
		return false;

	if(nextmapinfo->levelname && nextmapinfo->levelpic[0] == 0)
	{
		el_levelname = nextmapinfo->levelname;
		el_levelpic = nullptr;
		el_author = nextmapinfo->author;

		return true;
	}
	else if(nextmapinfo->levelpic[0])
	{
		el_levelname = nullptr;
		el_levelpic = nextmapinfo->levelpic;
		el_author = nullptr;

		return true;
	}

	return false;
}

int dsda_UPrepareFinished()
{
	if(!lastmapinfo)
		return false;

	if(lastmapinfo->levelname && lastmapinfo->levelpic[0] == 0)
	{
		lf_levelname = lastmapinfo->levelname;
		lf_levelpic = nullptr;
		lf_author = lastmapinfo->author;

		return true;
	}
	else if(lastmapinfo->levelpic[0])
	{
		lf_levelname = nullptr;
		lf_levelpic = lastmapinfo->levelpic;
		lf_author = nullptr;

		return true;
	}

	return false;
}

int dsda_UMapLightning(int* lightning)
{
	return false;
}

int dsda_UApplyFadeTable()
{
	return false;
}

int dsda_UMapCluster(int* cluster, int map)
{
	return false;
}

int dsda_USky1Texture(short* texture)
{
	return false;
}

int dsda_USky2Texture(short* texture)
{
	return false;
}

int dsda_UGravity(fixed_t* gravity)
{
	return false;
}

int dsda_UAirControl(fixed_t* air_control)
{
	return false;
}

int dsda_UInitSky()
{
	return false;
}

int dsda_UMapColorMap(int* colormap)
{
	return false;
}

PlayerMovement dsda_UMapAllowsJumping()
{
	return gamemapinfo ? gamemapinfo->jumping : PlayerMovement::Unset;
}

PlayerMovement dsda_UMapAllowsFreeAim()
{
	return gamemapinfo ? gamemapinfo->freeaim : PlayerMovement::Unset;
}

bool dsda_UExplodeIn3D()
{
	return gamemapinfo && (gamemapinfo->flags & UMapinfoFlags::ExplodeIn3D) != UMapinfoFlags{};
}

bool dsda_UVerticalExplosionThrust()
{
	return gamemapinfo && (gamemapinfo->flags & UMapinfoFlags::VerticalExplosionThrust) != UMapinfoFlags{};
}

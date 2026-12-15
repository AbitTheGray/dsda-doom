// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *     Dehacked file support
 *     New for the TeamTNT "Boom" engine
 *
 * Author: Ty Halderman, TeamTNT
 */

// killough 5/2/98: fixed headers, removed rendunant external declarations:
#include <algorithm>
#include <array>
#include <deque>
#include <string>
#include <utility>
#include <vector>

#include "doomdef.hpp"
#include "doomtype.hpp"
#include "doomstat.hpp"
#include "d_deh.hpp"
#include "sounds.hpp"
#include "info.hpp"
#include "m_cheat.hpp"
#include "p_tick.hpp"
#include "p_inter.hpp"
#include "p_enemy.hpp"
#include "p_map.hpp"
#include "g_game.hpp"
#include "d_think.hpp"
#include "w_wad.hpp"
#include "m_file.hpp"
#include "m_misc.hpp"
#include "v_video.hpp"
#include "e6y.hpp"//e6y

// CPhipps - modify to use logical output routine
#include "lprintf.hpp"

#include "dsda/args.hpp"
#include "dsda/mobjinfo.hpp"
#include "dsda/music.hpp"
#include "dsda/settings.hpp"
#include "dsda/sfx.hpp"
#include "dsda/sprite.hpp"
#include "dsda/state.hpp"
#include "dsda/utility.hpp"

#define TRUE 1
#define FALSE 0

static dboolean bfgcells_modified = false;

static FILE* deh_log_file;

static int deh_log(const char* s, ...)
{
	int r;
	va_list v;

	if(!deh_log_file) return 0;

	va_start(v, s);
	r = vfprintf(deh_log_file, s, v);
	va_end(v);

	return r;
}

// e6y: for compatibility with BOOM deh parser
int deh_strcasecmp(const char* str1, const char* str2)
{
	if(prboom_comp[std::to_underlying(PrboomComp::BoomDehParser)].state &&
		compatibility_level >= CompLevel::BoomCompatibility &&
		compatibility_level <= CompLevel::Boom202)
	{
		return strcmp(str1, str2);
	}
	else
	{
		return strcasecmp(str1, str2);
	}
}

const char* deh_getBitsDelims()
{
	if(prboom_comp[std::to_underlying(PrboomComp::BoomDehParser)].state &&
		compatibility_level >= CompLevel::BoomCompatibility &&
		compatibility_level <= CompLevel::Boom202)
	{
		return "+";
	}
	else
	{
		return ",+| \t\f\r";
	}
}

// killough 10/98: new functions, to allow processing DEH files in-memory
// (e.g. from wads)

typedef struct
{
	/* cph 2006/08/06 -
	* if lump != nullptr, lump is the start of the lump,
	* inp is the current read pos. */
	const byte *inp, *lump;
	long size;
	/* else, !lump, and f is the file being read */
	FILE* f;
} DEHFILE;

// killough 10/98: emulate IO whether input really comes from a file or not

static char* dehfgets(char* buf, size_t n, DEHFILE* fp)
{
	if(!fp->lump)                        // If this is a real file,
		return (fgets)(buf, n, fp->f);   // return regular fgets
	if(!n || !*fp->inp || fp->size <= 0) // If no more characters
		return nullptr;
	if(n == 1)
		fp->size--, *buf = *fp->inp++;
	else
	{
		// copy buffer
		char* p = buf;
		while(n > 1 && *fp->inp && fp->size &&
			(n--, fp->size--, *p++ = *fp->inp++) != '\n');
		*p = 0;
	}
	return buf; // Return buffer pointer
}

static int dehfeof(DEHFILE* fp)
{
	return !fp->lump ? feof(fp->f) : !*fp->inp || fp->size <= 0;
}

static int dehfgetc(DEHFILE* fp)
{
	return !fp->lump ? fgetc(fp->f) : fp->size > 0 ? fp->size--, *fp->inp++ : EOF;
}

static long dehftell(DEHFILE* fp)
{
	return !fp->lump ? ftell(fp->f) : (fp->inp - fp->lump);
}

static int dehfseek(DEHFILE* fp, long offset)
{
	if(!fp->lump)
		return fseek(fp->f, offset, SEEK_SET);
	else
	{
		long total = (fp->inp - fp->lump) + fp->size;
		offset = BETWEEN(0, total, offset);
		fp->inp = fp->lump + offset;
		fp->size = total - offset;
		return 0;
	}
}

static char* deh_sfx_name(const char* name)
{
	dsda_string_t str;

	dsda_StringPrintF(&str, "ds%s", name);

	return str.string;
}

// haleyjd 9/22/99
int HelperThing = -1; // in P_SpawnMapThing to substitute helper thing

// variables used in other routines
dboolean deh_pars = FALSE; // in wi_stuff to allow pars in modified games

// The game's texts as they are shown: they start as the English ones (d_englsh.hpp), and DEH/BEX
// files replace them (deh_procStringSub). BEX files are a better way of changing these strings
// globally by language.

// ====================================================================
// Any of these can be changed using the bex extensions
#include "dstrings.hpp"
#include "d_englsh.hpp"  // to get the initial values

constinit GameText current_game_text = English;

// Ty 03/30/98 - new substitutions for background textures
//               during int screens
static constexpr const char* BackgroundFlatE1Default = "FLOOR4_8";   // end of DOOM Episode 1
static constexpr const char* BackgroundFlatE2Default = "SFLR6_1";    // end of DOOM Episode 2
static constexpr const char* BackgroundFlatE3Default = "MFLR8_4";    // end of DOOM Episode 3
static constexpr const char* BackgroundFlatE4Default = "MFLR8_3";    // end of DOOM Episode 4
static constexpr const char* BackgroundFlat06Default = "SLIME16";    // DOOM2 after MAP06
static constexpr const char* BackgroundFlat11Default = "RROCK14";    // DOOM2 after MAP11
static constexpr const char* BackgroundFlat20Default = "RROCK07";    // DOOM2 after MAP20
static constexpr const char* BackgroundFlat30Default = "RROCK17";    // DOOM2 after MAP30
static constexpr const char* BackgroundFlat15Default = "RROCK13";    // DOOM2 going MAP15 to MAP31
static constexpr const char* BackgroundFlat31Default = "RROCK19";    // DOOM2 going MAP31 to MAP32
static constexpr const char* BackgroundCastCallDefault = "BOSSBACK"; // Panel behind cast call

const char* bgflatE1 = BackgroundFlatE1Default;
const char* bgflatE2 = BackgroundFlatE2Default;
const char* bgflatE3 = BackgroundFlatE3Default;
const char* bgflatE4 = BackgroundFlatE4Default;
const char* bgflat06 = BackgroundFlat06Default;
const char* bgflat11 = BackgroundFlat11Default;
const char* bgflat20 = BackgroundFlat20Default;
const char* bgflat30 = BackgroundFlat30Default;
const char* bgflat15 = BackgroundFlat15Default;
const char* bgflat31 = BackgroundFlat31Default;
const char* bgcastcall = BackgroundCastCallDefault;

/* Ty 05/03/98 - externalized
 * cph - updated for prboom */
static constexpr const char* SaveGameNameDefault = PROJECT_TARNAME"-savegame";
const char* savegamename = SaveGameNameDefault;

// end d_deh.h variable declarations
// ====================================================================

// The BEX name of each text, the key a [STRINGS] line uses ("" for texts DEH cannot replace).
// These names are DEH's file format: they must never change.
/* CPhipps - const
 *         - removed redundant "Can't XXX in a netgame" strings
 */
static constexpr EnumArray<const char*, GameTextId> DehNames{
	{At(GameTextId::PressKey), "PRESSKEY"},
	{At(GameTextId::PressYesNo), "PRESSYN"},
	{At(GameTextId::QuitMessage), "QUITMSG"},
	{At(GameTextId::QuitMessage1), "QUITMSG1"},
	{At(GameTextId::QuitMessage2), "QUITMSG2"},
	{At(GameTextId::QuitMessage3), "QUITMSG3"},
	{At(GameTextId::QuitMessage4), "QUITMSG4"},
	{At(GameTextId::QuitMessage5), "QUITMSG5"},
	{At(GameTextId::QuitMessage6), "QUITMSG6"},
	{At(GameTextId::QuitMessage7), "QUITMSG7"},
	{At(GameTextId::QuitMessage8), "QUITMSG8"},
	{At(GameTextId::QuitMessage9), "QUITMSG9"},
	{At(GameTextId::QuitMessage10), "QUITMSG10"},
	{At(GameTextId::QuitMessage11), "QUITMSG11"},
	{At(GameTextId::QuitMessage12), "QUITMSG12"},
	{At(GameTextId::QuitMessage13), "QUITMSG13"},
	{At(GameTextId::QuitMessage14), "QUITMSG14"},
	{At(GameTextId::LoadNetgame), ""}, // unused, never had a DEH name
	{At(GameTextId::QuickLoadNetgame), ""}, // unused, never had a DEH name
	{At(GameTextId::QuickSaveSpot), "QSAVESPOT"},
	{At(GameTextId::SaveDead), "SAVEDEAD"},
	{At(GameTextId::QuickSavePrompt), ""}, // unused, never had a DEH name
	{At(GameTextId::QuickLoadPrompt), ""}, // unused, never had a DEH name
	{At(GameTextId::NewGame), "NEWGAME"},
	{At(GameTextId::RestartLevel), "RESTARTLEVEL"},
	{At(GameTextId::Nightmare), "NIGHTMARE"},
	{At(GameTextId::SharewareString), "SWSTRING"},
	{At(GameTextId::MessagesOff), "MSGOFF"},
	{At(GameTextId::MessagesOn), "MSGON"},
	{At(GameTextId::NetEnd), "NETEND"},
	{At(GameTextId::EndGame), "ENDGAME"},
	{At(GameTextId::DosY), "DOSY"},
	{At(GameTextId::DetailHigh), "DETAILHI"},
	{At(GameTextId::DetailLow), "DETAILLO"},
	{At(GameTextId::GammaLevel0), "GAMMALVL0"},
	{At(GameTextId::GammaLevel1), "GAMMALVL1"},
	{At(GameTextId::GammaLevel2), "GAMMALVL2"},
	{At(GameTextId::GammaLevel3), "GAMMALVL3"},
	{At(GameTextId::GammaLevel4), "GAMMALVL4"},
	{At(GameTextId::EmptyString), "EMPTYSTRING"},
	{At(GameTextId::GotArmor), "GOTARMOR"},
	{At(GameTextId::GotMega), "GOTMEGA"},
	{At(GameTextId::GotHealthBonus), "GOTHTHBONUS"},
	{At(GameTextId::GotArmorBonus), "GOTARMBONUS"},
	{At(GameTextId::GotStimpack), "GOTSTIM"},
	{At(GameTextId::GotMedikitNeeded), "GOTMEDINEED"},
	{At(GameTextId::GotMedikit), "GOTMEDIKIT"},
	{At(GameTextId::GotSuper), "GOTSUPER"},
	{At(GameTextId::GotBlueCard), "GOTBLUECARD"},
	{At(GameTextId::GotYellowCard), "GOTYELWCARD"},
	{At(GameTextId::GotRedCard), "GOTREDCARD"},
	{At(GameTextId::GotBlueSkull), "GOTBLUESKUL"},
	{At(GameTextId::GotYellowSkull), "GOTYELWSKUL"},
	{At(GameTextId::GotRedSkull), "GOTREDSKULL"},
	{At(GameTextId::GotInvulnerability), "GOTINVUL"},
	{At(GameTextId::GotBerserk), "GOTBERSERK"},
	{At(GameTextId::GotInvisibility), "GOTINVIS"},
	{At(GameTextId::GotSuit), "GOTSUIT"},
	{At(GameTextId::GotMap), "GOTMAP"},
	{At(GameTextId::GotVisor), "GOTVISOR"},
	{At(GameTextId::GotMegaSphere), "GOTMSPHERE"},
	{At(GameTextId::GotClip), "GOTCLIP"},
	{At(GameTextId::GotClipBox), "GOTCLIPBOX"},
	{At(GameTextId::GotRocket), "GOTROCKET"},
	{At(GameTextId::GotRocketBox), "GOTROCKBOX"},
	{At(GameTextId::GotCell), "GOTCELL"},
	{At(GameTextId::GotCellBox), "GOTCELLBOX"},
	{At(GameTextId::GotShells), "GOTSHELLS"},
	{At(GameTextId::GotShellBox), "GOTSHELLBOX"},
	{At(GameTextId::GotBackpack), "GOTBACKPACK"},
	{At(GameTextId::GotBfg9000), "GOTBFG9000"},
	{At(GameTextId::GotChaingun), "GOTCHAINGUN"},
	{At(GameTextId::GotChainsaw), "GOTCHAINSAW"},
	{At(GameTextId::GotLauncher), "GOTLAUNCHER"},
	{At(GameTextId::GotPlasma), "GOTPLASMA"},
	{At(GameTextId::GotShotgun), "GOTSHOTGUN"},
	{At(GameTextId::GotShotgun2), "GOTSHOTGUN2"},
	{At(GameTextId::BetaBonus3), "BETA_BONUS3"},
	{At(GameTextId::BetaBonus4), "BETA_BONUS4"},
	{At(GameTextId::DoorBlueObject), "PD_BLUEO"},
	{At(GameTextId::DoorRedObject), "PD_REDO"},
	{At(GameTextId::DoorYellowObject), "PD_YELLOWO"},
	{At(GameTextId::DoorBlueKey), "PD_BLUEK"},
	{At(GameTextId::DoorRedKey), "PD_REDK"},
	{At(GameTextId::DoorYellowKey), "PD_YELLOWK"},
	{At(GameTextId::DoorBlueCard), "PD_BLUEC"},
	{At(GameTextId::DoorRedCard), "PD_REDC"},
	{At(GameTextId::DoorYellowCard), "PD_YELLOWC"},
	{At(GameTextId::DoorBlueSkull), "PD_BLUES"},
	{At(GameTextId::DoorRedSkull), "PD_REDS"},
	{At(GameTextId::DoorYellowSkull), "PD_YELLOWS"},
	{At(GameTextId::DoorAny), "PD_ANY"},
	{At(GameTextId::DoorAll3), "PD_ALL3"},
	{At(GameTextId::DoorAll6), "PD_ALL6"},
	{At(GameTextId::GameSaved), "GGSAVED"},
	{At(GameTextId::HudStringMessageUnsent), "HUSTR_MSGU"},
	{At(GameTextId::HudStringE1M1), "HUSTR_E1M1"},
	{At(GameTextId::HudStringE1M2), "HUSTR_E1M2"},
	{At(GameTextId::HudStringE1M3), "HUSTR_E1M3"},
	{At(GameTextId::HudStringE1M4), "HUSTR_E1M4"},
	{At(GameTextId::HudStringE1M5), "HUSTR_E1M5"},
	{At(GameTextId::HudStringE1M6), "HUSTR_E1M6"},
	{At(GameTextId::HudStringE1M7), "HUSTR_E1M7"},
	{At(GameTextId::HudStringE1M8), "HUSTR_E1M8"},
	{At(GameTextId::HudStringE1M9), "HUSTR_E1M9"},
	{At(GameTextId::HudStringE2M1), "HUSTR_E2M1"},
	{At(GameTextId::HudStringE2M2), "HUSTR_E2M2"},
	{At(GameTextId::HudStringE2M3), "HUSTR_E2M3"},
	{At(GameTextId::HudStringE2M4), "HUSTR_E2M4"},
	{At(GameTextId::HudStringE2M5), "HUSTR_E2M5"},
	{At(GameTextId::HudStringE2M6), "HUSTR_E2M6"},
	{At(GameTextId::HudStringE2M7), "HUSTR_E2M7"},
	{At(GameTextId::HudStringE2M8), "HUSTR_E2M8"},
	{At(GameTextId::HudStringE2M9), "HUSTR_E2M9"},
	{At(GameTextId::HudStringE3M1), "HUSTR_E3M1"},
	{At(GameTextId::HudStringE3M2), "HUSTR_E3M2"},
	{At(GameTextId::HudStringE3M3), "HUSTR_E3M3"},
	{At(GameTextId::HudStringE3M4), "HUSTR_E3M4"},
	{At(GameTextId::HudStringE3M5), "HUSTR_E3M5"},
	{At(GameTextId::HudStringE3M6), "HUSTR_E3M6"},
	{At(GameTextId::HudStringE3M7), "HUSTR_E3M7"},
	{At(GameTextId::HudStringE3M8), "HUSTR_E3M8"},
	{At(GameTextId::HudStringE3M9), "HUSTR_E3M9"},
	{At(GameTextId::HudStringE4M1), "HUSTR_E4M1"},
	{At(GameTextId::HudStringE4M2), "HUSTR_E4M2"},
	{At(GameTextId::HudStringE4M3), "HUSTR_E4M3"},
	{At(GameTextId::HudStringE4M4), "HUSTR_E4M4"},
	{At(GameTextId::HudStringE4M5), "HUSTR_E4M5"},
	{At(GameTextId::HudStringE4M6), "HUSTR_E4M6"},
	{At(GameTextId::HudStringE4M7), "HUSTR_E4M7"},
	{At(GameTextId::HudStringE4M8), "HUSTR_E4M8"},
	{At(GameTextId::HudStringE4M9), "HUSTR_E4M9"},
	{At(GameTextId::HudString1), "HUSTR_1"},
	{At(GameTextId::HudString2), "HUSTR_2"},
	{At(GameTextId::HudString3), "HUSTR_3"},
	{At(GameTextId::HudString4), "HUSTR_4"},
	{At(GameTextId::HudString5), "HUSTR_5"},
	{At(GameTextId::HudString6), "HUSTR_6"},
	{At(GameTextId::HudString7), "HUSTR_7"},
	{At(GameTextId::HudString8), "HUSTR_8"},
	{At(GameTextId::HudString9), "HUSTR_9"},
	{At(GameTextId::HudString10), "HUSTR_10"},
	{At(GameTextId::HudString11), "HUSTR_11"},
	{At(GameTextId::HudString12), "HUSTR_12"},
	{At(GameTextId::HudString13), "HUSTR_13"},
	{At(GameTextId::HudString14), "HUSTR_14"},
	{At(GameTextId::HudString15), "HUSTR_15"},
	{At(GameTextId::HudString16), "HUSTR_16"},
	{At(GameTextId::HudString17), "HUSTR_17"},
	{At(GameTextId::HudString18), "HUSTR_18"},
	{At(GameTextId::HudString19), "HUSTR_19"},
	{At(GameTextId::HudString20), "HUSTR_20"},
	{At(GameTextId::HudString21), "HUSTR_21"},
	{At(GameTextId::HudString22), "HUSTR_22"},
	{At(GameTextId::HudString23), "HUSTR_23"},
	{At(GameTextId::HudString24), "HUSTR_24"},
	{At(GameTextId::HudString25), "HUSTR_25"},
	{At(GameTextId::HudString26), "HUSTR_26"},
	{At(GameTextId::HudString27), "HUSTR_27"},
	{At(GameTextId::HudString28), "HUSTR_28"},
	{At(GameTextId::HudString29), "HUSTR_29"},
	{At(GameTextId::HudString30), "HUSTR_30"},
	{At(GameTextId::HudString31), "HUSTR_31"},
	{At(GameTextId::HudString32), "HUSTR_32"},
	{At(GameTextId::HudString33), "HUSTR_33"},
	{At(GameTextId::PlutoniaHudString1), "PHUSTR_1"},
	{At(GameTextId::PlutoniaHudString2), "PHUSTR_2"},
	{At(GameTextId::PlutoniaHudString3), "PHUSTR_3"},
	{At(GameTextId::PlutoniaHudString4), "PHUSTR_4"},
	{At(GameTextId::PlutoniaHudString5), "PHUSTR_5"},
	{At(GameTextId::PlutoniaHudString6), "PHUSTR_6"},
	{At(GameTextId::PlutoniaHudString7), "PHUSTR_7"},
	{At(GameTextId::PlutoniaHudString8), "PHUSTR_8"},
	{At(GameTextId::PlutoniaHudString9), "PHUSTR_9"},
	{At(GameTextId::PlutoniaHudString10), "PHUSTR_10"},
	{At(GameTextId::PlutoniaHudString11), "PHUSTR_11"},
	{At(GameTextId::PlutoniaHudString12), "PHUSTR_12"},
	{At(GameTextId::PlutoniaHudString13), "PHUSTR_13"},
	{At(GameTextId::PlutoniaHudString14), "PHUSTR_14"},
	{At(GameTextId::PlutoniaHudString15), "PHUSTR_15"},
	{At(GameTextId::PlutoniaHudString16), "PHUSTR_16"},
	{At(GameTextId::PlutoniaHudString17), "PHUSTR_17"},
	{At(GameTextId::PlutoniaHudString18), "PHUSTR_18"},
	{At(GameTextId::PlutoniaHudString19), "PHUSTR_19"},
	{At(GameTextId::PlutoniaHudString20), "PHUSTR_20"},
	{At(GameTextId::PlutoniaHudString21), "PHUSTR_21"},
	{At(GameTextId::PlutoniaHudString22), "PHUSTR_22"},
	{At(GameTextId::PlutoniaHudString23), "PHUSTR_23"},
	{At(GameTextId::PlutoniaHudString24), "PHUSTR_24"},
	{At(GameTextId::PlutoniaHudString25), "PHUSTR_25"},
	{At(GameTextId::PlutoniaHudString26), "PHUSTR_26"},
	{At(GameTextId::PlutoniaHudString27), "PHUSTR_27"},
	{At(GameTextId::PlutoniaHudString28), "PHUSTR_28"},
	{At(GameTextId::PlutoniaHudString29), "PHUSTR_29"},
	{At(GameTextId::PlutoniaHudString30), "PHUSTR_30"},
	{At(GameTextId::PlutoniaHudString31), "PHUSTR_31"},
	{At(GameTextId::PlutoniaHudString32), "PHUSTR_32"},
	{At(GameTextId::TntHudString1), "THUSTR_1"},
	{At(GameTextId::TntHudString2), "THUSTR_2"},
	{At(GameTextId::TntHudString3), "THUSTR_3"},
	{At(GameTextId::TntHudString4), "THUSTR_4"},
	{At(GameTextId::TntHudString5), "THUSTR_5"},
	{At(GameTextId::TntHudString6), "THUSTR_6"},
	{At(GameTextId::TntHudString7), "THUSTR_7"},
	{At(GameTextId::TntHudString8), "THUSTR_8"},
	{At(GameTextId::TntHudString9), "THUSTR_9"},
	{At(GameTextId::TntHudString10), "THUSTR_10"},
	{At(GameTextId::TntHudString11), "THUSTR_11"},
	{At(GameTextId::TntHudString12), "THUSTR_12"},
	{At(GameTextId::TntHudString13), "THUSTR_13"},
	{At(GameTextId::TntHudString14), "THUSTR_14"},
	{At(GameTextId::TntHudString15), "THUSTR_15"},
	{At(GameTextId::TntHudString16), "THUSTR_16"},
	{At(GameTextId::TntHudString17), "THUSTR_17"},
	{At(GameTextId::TntHudString18), "THUSTR_18"},
	{At(GameTextId::TntHudString19), "THUSTR_19"},
	{At(GameTextId::TntHudString20), "THUSTR_20"},
	{At(GameTextId::TntHudString21), "THUSTR_21"},
	{At(GameTextId::TntHudString22), "THUSTR_22"},
	{At(GameTextId::TntHudString23), "THUSTR_23"},
	{At(GameTextId::TntHudString24), "THUSTR_24"},
	{At(GameTextId::TntHudString25), "THUSTR_25"},
	{At(GameTextId::TntHudString26), "THUSTR_26"},
	{At(GameTextId::TntHudString27), "THUSTR_27"},
	{At(GameTextId::TntHudString28), "THUSTR_28"},
	{At(GameTextId::TntHudString29), "THUSTR_29"},
	{At(GameTextId::TntHudString30), "THUSTR_30"},
	{At(GameTextId::TntHudString31), "THUSTR_31"},
	{At(GameTextId::TntHudString32), "THUSTR_32"},
	{At(GameTextId::AutomapStringFollowOn), "AMSTR_FOLLOWON"},
	{At(GameTextId::AutomapStringFollowOff), "AMSTR_FOLLOWOFF"},
	{At(GameTextId::AutomapStringGridOn), "AMSTR_GRIDON"},
	{At(GameTextId::AutomapStringGridOff), "AMSTR_GRIDOFF"},
	{At(GameTextId::AutomapStringMarkedSpot), "AMSTR_MARKEDSPOT"},
	{At(GameTextId::AutomapStringMarksCleared), "AMSTR_MARKSCLEARED"},
	// CPhipps - automap rotate & overlay
	// These six have no DEH name: they were never in DEH's table (see Compatibility.md).
	{At(GameTextId::AutomapStringRotateOn), ""},
	{At(GameTextId::AutomapStringRotateOff), ""},
	{At(GameTextId::AutomapStringOverlayOn), ""},
	{At(GameTextId::AutomapStringOverlayOff), ""},
	// e6y: textured automap
	{At(GameTextId::AutomapStringTexturedOn), ""},
	{At(GameTextId::AutomapStringTexturedOff), ""},
	{At(GameTextId::StatusStringMusic), "STSTR_MUS"},
	{At(GameTextId::StatusStringNoMusic), "STSTR_NOMUS"},
	{At(GameTextId::StatusStringDqdOn), "STSTR_DQDON"},
	{At(GameTextId::StatusStringDqdOff), "STSTR_DQDOFF"},
	{At(GameTextId::StatusStringKfaAdded), "STSTR_KFAADDED"},
	{At(GameTextId::StatusStringFaAdded), "STSTR_FAADDED"},
	{At(GameTextId::StatusStringNoClipOn), "STSTR_NCON"},
	{At(GameTextId::StatusStringNoClipOff), "STSTR_NCOFF"},
	{At(GameTextId::StatusStringBehold), "STSTR_BEHOLD"},
	{At(GameTextId::StatusStringBeholdX), "STSTR_BEHOLDX"},
	{At(GameTextId::StatusStringChoppers), "STSTR_CHOPPERS"},
	{At(GameTextId::StatusStringChangeLevel), "STSTR_CLEV"},
	{At(GameTextId::StatusStringCompatibilityOn), "STSTR_COMPON"},
	{At(GameTextId::StatusStringCompatibilityOff), "STSTR_COMPOFF"},
	{At(GameTextId::Episode1Text), "E1TEXT"},
	{At(GameTextId::Episode2Text), "E2TEXT"},
	{At(GameTextId::Episode3Text), "E3TEXT"},
	{At(GameTextId::Episode4Text), "E4TEXT"},
	{At(GameTextId::Commercial1Text), "C1TEXT"},
	{At(GameTextId::Commercial2Text), "C2TEXT"},
	{At(GameTextId::Commercial3Text), "C3TEXT"},
	{At(GameTextId::Commercial4Text), "C4TEXT"},
	{At(GameTextId::Commercial5Text), "C5TEXT"},
	{At(GameTextId::Commercial6Text), "C6TEXT"},
	{At(GameTextId::Plutonia1Text), "P1TEXT"},
	{At(GameTextId::Plutonia2Text), "P2TEXT"},
	{At(GameTextId::Plutonia3Text), "P3TEXT"},
	{At(GameTextId::Plutonia4Text), "P4TEXT"},
	{At(GameTextId::Plutonia5Text), "P5TEXT"},
	{At(GameTextId::Plutonia6Text), "P6TEXT"},
	{At(GameTextId::Tnt1Text), "T1TEXT"},
	{At(GameTextId::Tnt2Text), "T2TEXT"},
	{At(GameTextId::Tnt3Text), "T3TEXT"},
	{At(GameTextId::Tnt4Text), "T4TEXT"},
	{At(GameTextId::Tnt5Text), "T5TEXT"},
	{At(GameTextId::Tnt6Text), "T6TEXT"},
	{At(GameTextId::CastCallZombie), "CC_ZOMBIE"},
	{At(GameTextId::CastCallShotgun), "CC_SHOTGUN"},
	{At(GameTextId::CastCallHeavy), "CC_HEAVY"},
	{At(GameTextId::CastCallImp), "CC_IMP"},
	{At(GameTextId::CastCallDemon), "CC_DEMON"},
	{At(GameTextId::CastCallLostSoul), "CC_LOST"},
	{At(GameTextId::CastCallCacodemon), "CC_CACO"},
	{At(GameTextId::CastCallHellKnight), "CC_HELL"},
	{At(GameTextId::CastCallBaron), "CC_BARON"},
	{At(GameTextId::CastCallArachnotron), "CC_ARACH"},
	{At(GameTextId::CastCallPain), "CC_PAIN"},
	{At(GameTextId::CastCallRevenant), "CC_REVEN"},
	{At(GameTextId::CastCallMancubus), "CC_MANCU"},
	{At(GameTextId::CastCallArchVile), "CC_ARCH"},
	{At(GameTextId::CastCallSpider), "CC_SPIDER"},
	{At(GameTextId::CastCallCyberdemon), "CC_CYBER"},
	{At(GameTextId::CastCallHero), "CC_HERO"},
	// secret messages
	{At(GameTextId::HudStringSecretFound), "HUSTR_SECRETFOUND"},
};
static_assert(std::ranges::all_of(DehNames, [](const char* name) { return name != nullptr; }), "every GameTextId needs a DEH name (\"\" if it has none)");

// The other strings DEH can replace: they are not game texts, so they point at their variables above.
// CPhipps - make strings pointed to const
typedef struct
{
	const char** ppstr; // doubly indirect pointer to string
	const char* lookup; // pointer to lookup string name
	const char* orig;   // the original value, which an old-style "Text" replacement matches
} deh_strs;

static constexpr std::array<deh_strs, 12> deh_strlookup{{
	{&bgflatE1, "BGFLATE1", BackgroundFlatE1Default},
	{&bgflatE2, "BGFLATE2", BackgroundFlatE2Default},
	{&bgflatE3, "BGFLATE3", BackgroundFlatE3Default},
	{&bgflatE4, "BGFLATE4", BackgroundFlatE4Default},
	{&bgflat06, "BGFLAT06", BackgroundFlat06Default},
	{&bgflat11, "BGFLAT11", BackgroundFlat11Default},
	{&bgflat20, "BGFLAT20", BackgroundFlat20Default},
	{&bgflat30, "BGFLAT30", BackgroundFlat30Default},
	{&bgflat15, "BGFLAT15", BackgroundFlat15Default},
	{&bgflat31, "BGFLAT31", BackgroundFlat31Default},
	{&bgcastcall, "BGCASTCALL", BackgroundCastCallDefault},
	{&savegamename, "SAVEGAMENAME", SaveGameNameDefault}, // Ty 05/03/98
}};

// deh_procStringSub tries the texts first, then the strings above; upstream tried HUSTR_SECRETFOUND after
// the strings above. The order cannot change a result as long as no lookup can match two entries, which
// these checks guarantee: the names DEH looks up are all different, and so are the original values an
// old-style "Text" replacement matches (both ignoring case, as stricmp does).
[[nodiscard]]
static constexpr char deh_lowerCase(const char c)
{
	return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
}

[[nodiscard]]
static constexpr bool deh_lessIgnoringCase(const char* a, const char* b)
{
	for(; *a != '\0' && deh_lowerCase(*a) == deh_lowerCase(*b); ++a, ++b)
	{
	}
	return deh_lowerCase(*a) < deh_lowerCase(*b);
}

[[nodiscard]]
static constexpr bool deh_allDifferentIgnoringCase(std::vector<const char*> strings)
{
	std::ranges::sort(strings, deh_lessIgnoringCase);
	const auto equal = [](const char* a, const char* b) { return !deh_lessIgnoringCase(a, b) && !deh_lessIgnoringCase(b, a); };
	return std::ranges::adjacent_find(strings, equal) == strings.end();
}

static_assert([]
{
	std::vector<const char*> names;
	for(const char* name : DehNames)
		if(*name != '\0')
			names.push_back(name);
	for(const deh_strs& row : deh_strlookup)
		names.push_back(row.lookup);
	return deh_allDifferentIgnoringCase(names);
}(), "two DEH names are equal ignoring case: deh_procStringSub's lookup order would matter");

static_assert([]
{
	std::vector<const char*> originals;
	for(const GameTextId id : GameText::Keys())
		if(*DehNames[id] != '\0')
			originals.push_back(English[id]);
	for(const deh_strs& row : deh_strlookup)
		originals.push_back(row.orig);
	return deh_allDifferentIgnoringCase(originals);
}(), "two original texts are equal ignoring case: deh_procStringSub's lookup order would matter");

const char* deh_newlevel = "NEWLEVEL"; // CPhipps - const

// DOOM shareware/registered/retail (Ultimate) names.
// CPhipps - const**const
extern const char** const mapnames[] =
{
	&current_game_text[GameTextId::HudStringE1M1],
	&current_game_text[GameTextId::HudStringE1M2],
	&current_game_text[GameTextId::HudStringE1M3],
	&current_game_text[GameTextId::HudStringE1M4],
	&current_game_text[GameTextId::HudStringE1M5],
	&current_game_text[GameTextId::HudStringE1M6],
	&current_game_text[GameTextId::HudStringE1M7],
	&current_game_text[GameTextId::HudStringE1M8],
	&current_game_text[GameTextId::HudStringE1M9],

	&current_game_text[GameTextId::HudStringE2M1],
	&current_game_text[GameTextId::HudStringE2M2],
	&current_game_text[GameTextId::HudStringE2M3],
	&current_game_text[GameTextId::HudStringE2M4],
	&current_game_text[GameTextId::HudStringE2M5],
	&current_game_text[GameTextId::HudStringE2M6],
	&current_game_text[GameTextId::HudStringE2M7],
	&current_game_text[GameTextId::HudStringE2M8],
	&current_game_text[GameTextId::HudStringE2M9],

	&current_game_text[GameTextId::HudStringE3M1],
	&current_game_text[GameTextId::HudStringE3M2],
	&current_game_text[GameTextId::HudStringE3M3],
	&current_game_text[GameTextId::HudStringE3M4],
	&current_game_text[GameTextId::HudStringE3M5],
	&current_game_text[GameTextId::HudStringE3M6],
	&current_game_text[GameTextId::HudStringE3M7],
	&current_game_text[GameTextId::HudStringE3M8],
	&current_game_text[GameTextId::HudStringE3M9],

	&current_game_text[GameTextId::HudStringE4M1],
	&current_game_text[GameTextId::HudStringE4M2],
	&current_game_text[GameTextId::HudStringE4M3],
	&current_game_text[GameTextId::HudStringE4M4],
	&current_game_text[GameTextId::HudStringE4M5],
	&current_game_text[GameTextId::HudStringE4M6],
	&current_game_text[GameTextId::HudStringE4M7],
	&current_game_text[GameTextId::HudStringE4M8],
	&current_game_text[GameTextId::HudStringE4M9],

	&deh_newlevel, // spares?  Unused.
	&deh_newlevel,
	&deh_newlevel,
	&deh_newlevel,
	&deh_newlevel,
	&deh_newlevel,
	&deh_newlevel,
	&deh_newlevel,
	&deh_newlevel,

	&deh_newlevel, // spares?  Unused.
	&deh_newlevel,
	&deh_newlevel,
	&deh_newlevel,
	&deh_newlevel,
	&deh_newlevel,
	&deh_newlevel,
	&deh_newlevel,
	&deh_newlevel
};

// CPhipps - const**const
extern const char** const mapnames2[] = // DOOM 2 map names.
{
	&current_game_text[GameTextId::HudString1],
	&current_game_text[GameTextId::HudString2],
	&current_game_text[GameTextId::HudString3],
	&current_game_text[GameTextId::HudString4],
	&current_game_text[GameTextId::HudString5],
	&current_game_text[GameTextId::HudString6],
	&current_game_text[GameTextId::HudString7],
	&current_game_text[GameTextId::HudString8],
	&current_game_text[GameTextId::HudString9],
	&current_game_text[GameTextId::HudString10],
	&current_game_text[GameTextId::HudString11],

	&current_game_text[GameTextId::HudString12],
	&current_game_text[GameTextId::HudString13],
	&current_game_text[GameTextId::HudString14],
	&current_game_text[GameTextId::HudString15],
	&current_game_text[GameTextId::HudString16],
	&current_game_text[GameTextId::HudString17],
	&current_game_text[GameTextId::HudString18],
	&current_game_text[GameTextId::HudString19],
	&current_game_text[GameTextId::HudString20],

	&current_game_text[GameTextId::HudString21],
	&current_game_text[GameTextId::HudString22],
	&current_game_text[GameTextId::HudString23],
	&current_game_text[GameTextId::HudString24],
	&current_game_text[GameTextId::HudString25],
	&current_game_text[GameTextId::HudString26],
	&current_game_text[GameTextId::HudString27],
	&current_game_text[GameTextId::HudString28],
	&current_game_text[GameTextId::HudString29],
	&current_game_text[GameTextId::HudString30],
	&current_game_text[GameTextId::HudString31],
	&current_game_text[GameTextId::HudString32],
	&current_game_text[GameTextId::HudString33],
};

// CPhipps - const**const
extern const char** const mapnamesp[] = // Plutonia WAD map names.
{
	&current_game_text[GameTextId::PlutoniaHudString1],
	&current_game_text[GameTextId::PlutoniaHudString2],
	&current_game_text[GameTextId::PlutoniaHudString3],
	&current_game_text[GameTextId::PlutoniaHudString4],
	&current_game_text[GameTextId::PlutoniaHudString5],
	&current_game_text[GameTextId::PlutoniaHudString6],
	&current_game_text[GameTextId::PlutoniaHudString7],
	&current_game_text[GameTextId::PlutoniaHudString8],
	&current_game_text[GameTextId::PlutoniaHudString9],
	&current_game_text[GameTextId::PlutoniaHudString10],
	&current_game_text[GameTextId::PlutoniaHudString11],

	&current_game_text[GameTextId::PlutoniaHudString12],
	&current_game_text[GameTextId::PlutoniaHudString13],
	&current_game_text[GameTextId::PlutoniaHudString14],
	&current_game_text[GameTextId::PlutoniaHudString15],
	&current_game_text[GameTextId::PlutoniaHudString16],
	&current_game_text[GameTextId::PlutoniaHudString17],
	&current_game_text[GameTextId::PlutoniaHudString18],
	&current_game_text[GameTextId::PlutoniaHudString19],
	&current_game_text[GameTextId::PlutoniaHudString20],

	&current_game_text[GameTextId::PlutoniaHudString21],
	&current_game_text[GameTextId::PlutoniaHudString22],
	&current_game_text[GameTextId::PlutoniaHudString23],
	&current_game_text[GameTextId::PlutoniaHudString24],
	&current_game_text[GameTextId::PlutoniaHudString25],
	&current_game_text[GameTextId::PlutoniaHudString26],
	&current_game_text[GameTextId::PlutoniaHudString27],
	&current_game_text[GameTextId::PlutoniaHudString28],
	&current_game_text[GameTextId::PlutoniaHudString29],
	&current_game_text[GameTextId::PlutoniaHudString30],
	&current_game_text[GameTextId::PlutoniaHudString31],
	&current_game_text[GameTextId::PlutoniaHudString32],
};

// CPhipps - const**const
extern const char** const mapnamest[] = // TNT WAD map names.
{
	&current_game_text[GameTextId::TntHudString1],
	&current_game_text[GameTextId::TntHudString2],
	&current_game_text[GameTextId::TntHudString3],
	&current_game_text[GameTextId::TntHudString4],
	&current_game_text[GameTextId::TntHudString5],
	&current_game_text[GameTextId::TntHudString6],
	&current_game_text[GameTextId::TntHudString7],
	&current_game_text[GameTextId::TntHudString8],
	&current_game_text[GameTextId::TntHudString9],
	&current_game_text[GameTextId::TntHudString10],
	&current_game_text[GameTextId::TntHudString11],

	&current_game_text[GameTextId::TntHudString12],
	&current_game_text[GameTextId::TntHudString13],
	&current_game_text[GameTextId::TntHudString14],
	&current_game_text[GameTextId::TntHudString15],
	&current_game_text[GameTextId::TntHudString16],
	&current_game_text[GameTextId::TntHudString17],
	&current_game_text[GameTextId::TntHudString18],
	&current_game_text[GameTextId::TntHudString19],
	&current_game_text[GameTextId::TntHudString20],

	&current_game_text[GameTextId::TntHudString21],
	&current_game_text[GameTextId::TntHudString22],
	&current_game_text[GameTextId::TntHudString23],
	&current_game_text[GameTextId::TntHudString24],
	&current_game_text[GameTextId::TntHudString25],
	&current_game_text[GameTextId::TntHudString26],
	&current_game_text[GameTextId::TntHudString27],
	&current_game_text[GameTextId::TntHudString28],
	&current_game_text[GameTextId::TntHudString29],
	&current_game_text[GameTextId::TntHudString30],
	&current_game_text[GameTextId::TntHudString31],
	&current_game_text[GameTextId::TntHudString32],
};

// Function prototypes
extern "C" void lfstrip(char*);     // strip the \r and/or \n off of a line
extern "C" void rstrip(char*);      // strip trailing whitespace
extern "C" char* ptr_lstrip(char*); // point past leading whitespace
extern "C" dboolean deh_GetData(char*, char*, uint64_t*, char**);
extern "C" dboolean deh_procStringSub(char*, char*, char*);
extern "C" char* dehReformatStr(char*);

// Prototypes for block processing functions
// Pointers to these functions are used as the blocks are encountered.

static void deh_procThing(DEHFILE* fpin, char* line);
static void deh_procFrame(DEHFILE*, char*);
static void deh_procPointer(DEHFILE*, char*);
static void deh_procSounds(DEHFILE*, char*);
static void deh_procAmmo(DEHFILE*, char*);
static void deh_procWeapon(DEHFILE*, char*);
static void deh_procSprite(DEHFILE*, char*);
static void deh_procCheat(DEHFILE*, char*);
static void deh_procMisc(DEHFILE*, char*);
static void deh_procText(DEHFILE*, char*);
static void deh_procPars(DEHFILE*, char*);
static void deh_procStrings(DEHFILE*, char*);
static void deh_procError(DEHFILE*, char*);
static void deh_procBexCodePointers(DEHFILE*, char*);
static void deh_procHelperThing(DEHFILE*, char*); // haleyjd 9/22/99
// haleyjd: handlers to fully deprecate the DeHackEd text section
static void deh_procBexSounds(DEHFILE*, char*);
static void deh_procBexMusic(DEHFILE*, char*);
static void deh_procBexSprites(DEHFILE*, char*);

// Structure deh_block is used to hold the block names that can
// be encountered, and the routines to use to decipher them

typedef struct
{
	const char* key;                     // a mnemonic block code name // CPhipps - const*
	void (*const fptr)(DEHFILE*, char*); // handler
} deh_block;

#define DEH_BUFFERMAX 1024 // input buffer area size, hardcodedfor now
// killough 8/9/98: make DEH_BLOCKMAX self-adjusting
#define DEH_BLOCKMAX (sizeof(deh_blocks) / sizeof(*deh_blocks))  // size of array
#define DEH_MAXKEYLEN 32 // as much of any key as we'll look at

// Put all the block header values, and the function to be called when that
// one is encountered, in this array:
static const deh_block deh_blocks[] = {
	// CPhipps - static const
	/* 0 */ {"Thing", deh_procThing},
	/* 1 */ {"Frame", deh_procFrame},
	/* 2 */ {"Pointer", deh_procPointer},
	/* 3 */ {"Sound", deh_procSounds}, // Ty 03/16/98 corrected from "Sounds"
	/* 4 */ {"Ammo", deh_procAmmo},
	/* 5 */ {"Weapon", deh_procWeapon},
	/* 6 */ {"Sprite", deh_procSprite},
	/* 7 */ {"Cheat", deh_procCheat},
	/* 8 */ {"Misc", deh_procMisc},
	/* 9 */ {"Text", deh_procText}, // --  end of standard "deh" entries,

	//     begin BOOM Extensions (BEX)

	/* 10 */ {"[STRINGS]", deh_procStrings}, // new string changes
	/* 11 */ {"[PARS]", deh_procPars}, // alternative block marker
	/* 12 */ {"[CODEPTR]", deh_procBexCodePointers}, // bex codepointers by mnemonic
	/* 13 */ {"[HELPER]", deh_procHelperThing}, // helper thing substitution haleyjd 9/22/99
	/* 14 */ {"[SPRITES]", deh_procBexSprites}, // bex style sprites
	/* 15 */ {"[SOUNDS]", deh_procBexSounds}, // bex style sounds
	/* 16 */ {"[MUSIC]", deh_procBexMusic}, // bex style music
	/* 17 */ {"", deh_procError} // dummy to handle anything else
};

// flag to skip included deh-style text, used with INCLUDE NOTEXT directive
static dboolean includenotext = false;

// MOBJINFO - Dehacked block name = "Thing"
// Usage: Thing nn (name)
// These are for mobjinfo_t types.  Each is an integer
// within the structure, so we can use index of the string in this
// array to offset by sizeof(int) into the mobjinfo_t array at [nn]
// * things are base zero but dehacked considers them to start at #1. ***
// CPhipps - static const

static const char* deh_mobjinfo_fields[] =
{
	"ID #",               // .doomednum
	"Initial frame",      // .spawnstate
	"Hit points",         // .spawnhealth
	"First moving frame", // .seestate
	"Alert sound",        // .seesound
	"Reaction time",      // .reactiontime
	"Attack sound",       // .attacksound
	"Injury frame",       // .painstate
	"Pain chance",        // .painchance
	"Pain sound",         // .painsound
	"Close attack frame", // .meleestate
	"Far attack frame",   // .missilestate
	"Death frame",        // .deathstate
	"Exploding frame",    // .xdeathstate
	"Death sound",        // .deathsound
	"Speed",              // .speed
	"Width",              // .radius
	"Height",             // .height
	"Mass",               // .mass
	"Missile damage",     // .damage
	"Action sound",       // .activesound
	"Bits",               // .flags
	"Bits2",              // .flags
	"Respawn frame",      // .raisestate
	"Dropped item",       // .droppeditem

	// mbf21
	"Infighting group", // .infighting_group
	"Projectile group", // .projectile_group
	"Splash group",     // .splash_group
	"MBF21 Bits",       // .flags2
	"Rip sound",        // .ripsound
	"Fast speed",       // .altspeed
	"Melee range",      // .meleerange

	// misc
	"Blood color", // .bloodcolor

	nullptr
};

// Strings that are used to indicate flags ("Bits" in mobjinfo)
// This is an array of bit masks that are related to p_mobj.h
// values, using the smae names without the MF_ in front.
// Ty 08/27/98 new code
//
// killough 10/98:
//
// Convert array to struct to allow multiple values, make array size variable

struct deh_flag_s
{
	const char* name; // CPhipps - const*
	uint64_t value;
};

static uint64_t deh_translate_bits(uint64_t value, const struct deh_flag_s* flags)
{
	int i;
	uint64_t result = 0;

	for(i = 0; flags[i].name; ++i)
	{
		if(value & 1)
			result |= flags[i].value;

		value >>= 1;
	}

	return result;
}

// CPhipps - static const
static const struct deh_flag_s deh_mobjflags[] = {
	{"SPECIAL", std::to_underlying(MobjFlag::Special)},           // call  P_Specialthing when touched
	{"SOLID", std::to_underlying(MobjFlag::Solid)},               // block movement
	{"SHOOTABLE", std::to_underlying(MobjFlag::Shootable)},       // can be hit
	{"NOSECTOR", std::to_underlying(MobjFlag::NoSector)},         // invisible but touchable
	{"NOBLOCKMAP", std::to_underlying(MobjFlag::NoBlockmap)},     // inert but displayable
	{"AMBUSH", std::to_underlying(MobjFlag::Ambush)},             // deaf monster
	{"JUSTHIT", std::to_underlying(MobjFlag::JustHit)},           // will try to attack right back
	{"JUSTATTACKED", std::to_underlying(MobjFlag::JustAttacked)}, // take at least 1 step before attacking
	{"SPAWNCEILING", std::to_underlying(MobjFlag::SpawnCeiling)}, // initially hang from ceiling
	{"NOGRAVITY", std::to_underlying(MobjFlag::NoGravity)},       // don't apply gravity during play
	{"DROPOFF", std::to_underlying(MobjFlag::DropOff)},           // can jump from high places
	{"PICKUP", std::to_underlying(MobjFlag::Pickup)},             // will pick up items
	{"NOCLIP", std::to_underlying(MobjFlag::NoClip)},             // goes through walls
	{"SLIDE", std::to_underlying(MobjFlag::Slide)},               // keep info about sliding along walls
	{"FLOAT", std::to_underlying(MobjFlag::Float)},               // allow movement to any height
	{"TELEPORT", std::to_underlying(MobjFlag::Teleport)},         // don't cross lines or look at heights
	{"MISSILE", std::to_underlying(MobjFlag::Missile)},           // don't hit same species, explode on block
	{"DROPPED", std::to_underlying(MobjFlag::Dropped)},           // dropped, not spawned (like ammo clip)
	{"SHADOW", std::to_underlying(MobjFlag::Shadow)},             // use fuzzy draw like spectres
	{"NOBLOOD", std::to_underlying(MobjFlag::NoBlood)},           // puffs instead of blood when shot
	{"CORPSE", std::to_underlying(MobjFlag::Corpse)},             // so it will slide down steps when dead
	{"INFLOAT", std::to_underlying(MobjFlag::InFloat)},           // float but not to target height
	{"COUNTKILL", std::to_underlying(MobjFlag::CountKill)},       // count toward the kills total
	{"COUNTITEM", std::to_underlying(MobjFlag::CountItem)},       // count toward the items total
	{"SKULLFLY", std::to_underlying(MobjFlag::SkullFly)},         // special handling for flying skulls
	{"NOTDMATCH", std::to_underlying(MobjFlag::NotDMatch)},       // do not spawn in deathmatch

	// killough 10/98: TRANSLATION consists of 2 bits, not 1:

	{"TRANSLATION", std::to_underlying(MobjFlag::Translation1)},  // for Boom bug-compatibility
	{"TRANSLATION1", std::to_underlying(MobjFlag::Translation1)}, // use translation table for color (players)
	{"TRANSLATION2", std::to_underlying(MobjFlag::Translation2)}, // use translation table for color (players)
	{"UNUSED1", std::to_underlying(MobjFlag::Translation2)},      // unused bit # 1 -- For Boom bug-compatibility
	{"UNUSED2", std::to_underlying(MobjFlag::Unused2)},           // unused bit # 2 -- For Boom compatibility
	{"UNUSED3", std::to_underlying(MobjFlag::Unused3)},           // unused bit # 3 -- For Boom compatibility
	{"UNUSED4", std::to_underlying(MobjFlag::Translucent)},       // unused bit # 4 -- For Boom compatibility
	{"TRANSLUCENT", std::to_underlying(MobjFlag::Translucent)},   // apply translucency to sprite (BOOM)
	{"TOUCHY", std::to_underlying(MobjFlag::Touchy)},             // dies on contact with solid objects (MBF)
	{"BOUNCES", std::to_underlying(MobjFlag::Bounces)},           // bounces off floors, ceilings and maybe walls (MBF)
	{"FRIEND", std::to_underlying(MobjFlag::Friend)},             // a friend of the player(s) (MBF)
	{nullptr}
};

static const struct deh_flag_s deh_mobjflags_standard[] = {
	{"SPECIAL", std::to_underlying(MobjFlag::Special)},           // call  P_Specialthing when touched
	{"SOLID", std::to_underlying(MobjFlag::Solid)},               // block movement
	{"SHOOTABLE", std::to_underlying(MobjFlag::Shootable)},       // can be hit
	{"NOSECTOR", std::to_underlying(MobjFlag::NoSector)},         // invisible but touchable
	{"NOBLOCKMAP", std::to_underlying(MobjFlag::NoBlockmap)},     // inert but displayable
	{"AMBUSH", std::to_underlying(MobjFlag::Ambush)},             // deaf monster
	{"JUSTHIT", std::to_underlying(MobjFlag::JustHit)},           // will try to attack right back
	{"JUSTATTACKED", std::to_underlying(MobjFlag::JustAttacked)}, // take at least 1 step before attacking
	{"SPAWNCEILING", std::to_underlying(MobjFlag::SpawnCeiling)}, // initially hang from ceiling
	{"NOGRAVITY", std::to_underlying(MobjFlag::NoGravity)},       // don't apply gravity during play
	{"DROPOFF", std::to_underlying(MobjFlag::DropOff)},           // can jump from high places
	{"PICKUP", std::to_underlying(MobjFlag::Pickup)},             // will pick up items
	{"NOCLIP", std::to_underlying(MobjFlag::NoClip)},             // goes through walls
	{"SLIDE", std::to_underlying(MobjFlag::Slide)},               // keep info about sliding along walls
	{"FLOAT", std::to_underlying(MobjFlag::Float)},               // allow movement to any height
	{"TELEPORT", std::to_underlying(MobjFlag::Teleport)},         // don't cross lines or look at heights
	{"MISSILE", std::to_underlying(MobjFlag::Missile)},           // don't hit same species, explode on block
	{"DROPPED", std::to_underlying(MobjFlag::Dropped)},           // dropped, not spawned (like ammo clip)
	{"SHADOW", std::to_underlying(MobjFlag::Shadow)},             // use fuzzy draw like spectres
	{"NOBLOOD", std::to_underlying(MobjFlag::NoBlood)},           // puffs instead of blood when shot
	{"CORPSE", std::to_underlying(MobjFlag::Corpse)},             // so it will slide down steps when dead
	{"INFLOAT", std::to_underlying(MobjFlag::InFloat)},           // float but not to target height
	{"COUNTKILL", std::to_underlying(MobjFlag::CountKill)},       // count toward the kills total
	{"COUNTITEM", std::to_underlying(MobjFlag::CountItem)},       // count toward the items total
	{"SKULLFLY", std::to_underlying(MobjFlag::SkullFly)},         // special handling for flying skulls
	{"NOTDMATCH", std::to_underlying(MobjFlag::NotDMatch)},       // do not spawn in deathmatch
	{"TRANSLATION1", std::to_underlying(MobjFlag::Translation1)}, // use translation table for color (players)
	{"TRANSLATION2", std::to_underlying(MobjFlag::Translation2)}, // use translation table for color (players)
	{"TOUCHY", std::to_underlying(MobjFlag::Touchy)},             // dies on contact with solid objects (MBF)
	{"BOUNCES", std::to_underlying(MobjFlag::Bounces)},           // bounces off floors, ceilings and maybe walls (MBF)
	{"FRIEND", std::to_underlying(MobjFlag::Friend)},             // a friend of the player(s) (MBF)
	{"TRANSLUCENT", std::to_underlying(MobjFlag::Translucent)},   // apply translucency to sprite (BOOM)
	{nullptr}
};

static const struct deh_flag_s deh_mobjflags_mbf21[] = {
	{"LOGRAV", std::to_underlying(MobjFlag2::LoGrav)},                 // low gravity
	{"SHORTMRANGE", std::to_underlying(MobjFlag2::ShortMRange)},       // short missile range
	{"DMGIGNORED", std::to_underlying(MobjFlag2::DmgIgnored)},         // other things ignore its attacks
	{"NORADIUSDMG", std::to_underlying(MobjFlag2::NoRadiusDmg)},       // doesn't take splash damage
	{"FORCERADIUSDMG", std::to_underlying(MobjFlag2::ForceRadiusDmg)}, // causes splash damage even if target immune
	{"HIGHERMPROB", std::to_underlying(MobjFlag2::HigherMProb)},       // higher missile attack probability
	{"RANGEHALF", std::to_underlying(MobjFlag2::RangeHalf)},           // use half distance for missile attack probability
	{"NOTHRESHOLD", std::to_underlying(MobjFlag2::NoThreshold)},       // no targeting threshold
	{"LONGMELEE", std::to_underlying(MobjFlag2::LongMelee)},           // long melee range
	{"BOSS", std::to_underlying(MobjFlag2::Boss)},                     // full volume see / death sound + splash immunity
	{"MAP07BOSS1", std::to_underlying(MobjFlag2::Map07Boss1)},         // Tag 666 "boss" on doom 2 map 7
	{"MAP07BOSS2", std::to_underlying(MobjFlag2::Map07Boss2)},         // Tag 667 "boss" on doom 2 map 7
	{"E1M8BOSS", std::to_underlying(MobjFlag2::E1M8Boss)},             // E1M8 boss
	{"E2M8BOSS", std::to_underlying(MobjFlag2::E2M8Boss)},             // E2M8 boss
	{"E3M8BOSS", std::to_underlying(MobjFlag2::E3M8Boss)},             // E3M8 boss
	{"E4M6BOSS", std::to_underlying(MobjFlag2::E4M6Boss)},             // E4M6 boss
	{"E4M8BOSS", std::to_underlying(MobjFlag2::E4M8Boss)},             // E4M8 boss
	{"RIP", std::to_underlying(MobjFlag2::Rip)},                       // projectile rips through targets
	{"FULLVOLSOUNDS", std::to_underlying(MobjFlag2::FullVolSounds)},   // full volume see / death sound
	{nullptr}
};

static const struct deh_flag_s deh_weaponflags_mbf21[] = {
	{"NOTHRUST", std::to_underlying(WeaponFlag::NoThrust)},             // doesn't thrust Mobj's
	{"SILENT", std::to_underlying(WeaponFlag::Silent)},                 // weapon is silent
	{"NOAUTOFIRE", std::to_underlying(WeaponFlag::NoAutoFire)},         // weapon won't autofire in A_WeaponReady
	{"FLEEMELEE", std::to_underlying(WeaponFlag::FleeMelee)},           // monsters consider it a melee weapon
	{"AUTOSWITCHFROM", std::to_underlying(WeaponFlag::AutoSwitchFrom)}, // can be switched away from when ammo is picked up
	{"NOAUTOSWITCHTO", std::to_underlying(WeaponFlag::NoAutoSwitchTo)}, // cannot be switched to when ammo is picked up
	{nullptr}
};

// STATE - Dehacked block name = "Frame" and "Pointer"
// Usage: Frame nn
// Usage: Pointer nn (Frame nn)
// These are indexed separately, for lookup to the actual
// function pointers.  Here we'll take whatever Dehacked gives
// us and go from there.  The (Frame nn) after the pointer is the
// real place to put this value.  The "Pointer" value is an xref
// that Dehacked uses and is useless to us.
// * states are base zero and have a dummy #0 (TROO)

static const char* deh_state_fields[] = // CPhipps - static const*
{
	"Sprite number",    // .sprite (SpriteId) // an enum
	"Sprite subnumber", // .frame (long)
	"Duration",         // .tics (long)
	"Next frame",       // .nextstate (StateId)
	// This is set in a separate "Pointer" block from Dehacked
	"Codep Frame",      // pointer to first use of action (actionf_t)
	"Unknown 1",        // .misc1 (long)
	"Unknown 2",        // .misc2 (long)
	"Args1",            // .args[0] (statearg_t)
	"Args2",            // .args[1] (statearg_t)
	"Args3",            // .args[2] (statearg_t)
	"Args4",            // .args[3] (statearg_t)
	"Args5",            // .args[4] (statearg_t)
	"Args6",            // .args[5] (statearg_t)
	"Args7",            // .args[6] (statearg_t)
	"Args8",            // .args[7] (statearg_t)
	"MBF21 Bits",       // .flags
};

static const struct deh_flag_s deh_stateflags_mbf21[] = {
	{"SKILL5FAST", STATEF_SKILL5FAST}, // tics halve on nightmare skill
	{nullptr}
};

// AMMO - Dehacked block name = "Ammo"
// usage = Ammo n (name)
// Ammo information for the few types of ammo

static const char* deh_ammo[] = // CPhipps - static const*
{
	"Max ammo", // maxammo[]
	"Per ammo"  // clipammo[]
};

// WEAPONS - Dehacked block name = "Weapon"
// Usage: Weapon nn (name)
// Basically a list of frames and what kind of ammo (see above)it uses.

static const char* deh_weapon[] = // CPhipps - static const*
{
	"Ammo type",      // .ammo
	"Deselect frame", // .upstate
	"Select frame",   // .downstate
	"Bobbing frame",  // .readystate
	"Shooting frame", // .atkstate
	"Firing frame",   // .flashstate
	"Ammo per shot",  // .ammopershot [XA] new to mbf21
	"MBF21 Bits",     // .flags
};

// CHEATS - Dehacked block name = "Cheat"
// Usage: Cheat 0
// Always uses a zero in the dehacked file, for consistency.  No meaning.
// These are just plain funky terms compared with id's
//
// killough 4/18/98: integrated into main cheat table now (see st_stuff.c)

// MISC - Dehacked block name = "Misc"
// Usage: Misc 0
// Always uses a zero in the dehacked file, for consistency.  No meaning.

static const char* deh_misc[] = // CPhipps - static const*
{
	"Initial Health",    // initial_health
	"Initial Bullets",   // initial_bullets
	"Max Health",        // maxhealth
	"Max Armor",         // max_armor
	"Green Armor Class", // green_armor_class
	"Blue Armor Class",  // blue_armor_class
	"Max Soulsphere",    // max_soul
	"Soulsphere Health", // soul_health
	"Megasphere Health", // mega_health
	"God Mode Health",   // god_health
	"IDFA Armor",        // idfa_armor
	"IDFA Armor Class",  // idfa_armor_class
	"IDKFA Armor",       // idkfa_armor
	"IDKFA Armor Class", // idkfa_armor_class
	"BFG Cells/Shot",    // BFGCELLS
	"Monsters Infight"   // Unknown--not a specific number it seems, but
	// the logic has to be here somewhere or
	// it'd happen always
};

// TEXT - Dehacked block name = "Text"
// Usage: Text fromlen tolen
// Dehacked allows a bit of adjustment to the length (why?)

// BEX extension [CODEPTR]
// Usage: Start block, then each line is:
// FRAME nnn = PointerMnemonic

// Which state fields of a codepointer hold thing (mobjinfo) indices.
enum struct ThingIndexArg : uint16_t
{
	Misc1 = Bit<uint16_t>(0u),
	Misc2 = Bit<uint16_t>(1u),
	Args1 = Bit<uint16_t>(2u),
	Args2 = Bit<uint16_t>(3u),
	Args3 = Bit<uint16_t>(4u),
	Args4 = Bit<uint16_t>(5u),
	Args5 = Bit<uint16_t>(6u),
	Args6 = Bit<uint16_t>(7u),
	Args7 = Bit<uint16_t>(8u),
	Args8 = Bit<uint16_t>(9u),
};
ENUM_FLAGS_FUNC(ThingIndexArg)

// The flag of state argument `index` (from 0).
[[nodiscard]] static constexpr ThingIndexArg ThingIndexArgOf(const int32_t index)
{
	return static_cast<ThingIndexArg>(std::to_underlying(ThingIndexArg::Args1) << index);
}

typedef struct
{
	actionf_t cptr;                  // actual pointer to the subroutine
	const char* lookup;              // mnemonic lookup string to be specified in BEX
	// CPhipps - const*
	short argcount;                  // [XA] number of mbf21 args this action uses, if any
	long default_args[MAXSTATEARGS]; // default values for mbf21 args
	ThingIndexArg ti_flags;          // thing index on these args
} deh_bexptr;

// The action functions do not share a parameter list, so each entry needs a cast.
#define DOOM_ACTION(a_function) reinterpret_cast<actionf_t>(a_function)

static const deh_bexptr deh_bexptrs[] = // CPhipps - static const
{
	{DOOM_ACTION(A_Light0), "A_Light0"},
	{DOOM_ACTION(A_WeaponReady), "A_WeaponReady"},
	{DOOM_ACTION(A_Lower), "A_Lower"},
	{DOOM_ACTION(A_Raise), "A_Raise"},
	{DOOM_ACTION(A_Punch), "A_Punch"},
	{DOOM_ACTION(A_ReFire), "A_ReFire"},
	{DOOM_ACTION(A_FirePistol), "A_FirePistol"},
	{DOOM_ACTION(A_Light1), "A_Light1"},
	{DOOM_ACTION(A_FireShotgun), "A_FireShotgun"},
	{DOOM_ACTION(A_Light2), "A_Light2"},
	{DOOM_ACTION(A_FireShotgun2), "A_FireShotgun2"},
	{DOOM_ACTION(A_CheckReload), "A_CheckReload"},
	{DOOM_ACTION(A_OpenShotgun2), "A_OpenShotgun2"},
	{DOOM_ACTION(A_LoadShotgun2), "A_LoadShotgun2"},
	{DOOM_ACTION(A_CloseShotgun2), "A_CloseShotgun2"},
	{DOOM_ACTION(A_FireCGun), "A_FireCGun"},
	{DOOM_ACTION(A_GunFlash), "A_GunFlash"},
	{DOOM_ACTION(A_FireMissile), "A_FireMissile"},
	{DOOM_ACTION(A_Saw), "A_Saw"},
	{DOOM_ACTION(A_FirePlasma), "A_FirePlasma"},
	{DOOM_ACTION(A_BFGsound), "A_BFGsound"},
	{DOOM_ACTION(A_FireBFG), "A_FireBFG"},
	{DOOM_ACTION(A_BFGSpray), "A_BFGSpray"},
	{DOOM_ACTION(A_Explode), "A_Explode"},
	{DOOM_ACTION(A_Pain), "A_Pain"},
	{DOOM_ACTION(A_PlayerScream), "A_PlayerScream"},
	{DOOM_ACTION(A_Fall), "A_Fall"},
	{DOOM_ACTION(A_XScream), "A_XScream"},
	{DOOM_ACTION(A_Look), "A_Look"},
	{DOOM_ACTION(A_Chase), "A_Chase"},
	{DOOM_ACTION(A_FaceTarget), "A_FaceTarget"},
	{DOOM_ACTION(A_PosAttack), "A_PosAttack"},
	{DOOM_ACTION(A_Scream), "A_Scream"},
	{DOOM_ACTION(A_SPosAttack), "A_SPosAttack"},
	{DOOM_ACTION(A_VileChase), "A_VileChase"},
	{DOOM_ACTION(A_VileStart), "A_VileStart"},
	{DOOM_ACTION(A_VileTarget), "A_VileTarget"},
	{DOOM_ACTION(A_VileAttack), "A_VileAttack"},
	{DOOM_ACTION(A_StartFire), "A_StartFire"},
	{DOOM_ACTION(A_Fire), "A_Fire"},
	{DOOM_ACTION(A_FireCrackle), "A_FireCrackle"},
	{DOOM_ACTION(A_Tracer), "A_Tracer"},
	{DOOM_ACTION(A_SkelWhoosh), "A_SkelWhoosh"},
	{DOOM_ACTION(A_SkelFist), "A_SkelFist"},
	{DOOM_ACTION(A_SkelMissile), "A_SkelMissile"},
	{DOOM_ACTION(A_FatRaise), "A_FatRaise"},
	{DOOM_ACTION(A_FatAttack1), "A_FatAttack1"},
	{DOOM_ACTION(A_FatAttack2), "A_FatAttack2"},
	{DOOM_ACTION(A_FatAttack3), "A_FatAttack3"},
	{DOOM_ACTION(A_BossDeath), "A_BossDeath"},
	{DOOM_ACTION(A_CPosAttack), "A_CPosAttack"},
	{DOOM_ACTION(A_CPosRefire), "A_CPosRefire"},
	{DOOM_ACTION(A_TroopAttack), "A_TroopAttack"},
	{DOOM_ACTION(A_SargAttack), "A_SargAttack"},
	{DOOM_ACTION(A_HeadAttack), "A_HeadAttack"},
	{DOOM_ACTION(A_BruisAttack), "A_BruisAttack"},
	{DOOM_ACTION(A_SkullAttack), "A_SkullAttack"},
	{DOOM_ACTION(A_Metal), "A_Metal"},
	{DOOM_ACTION(A_SpidRefire), "A_SpidRefire"},
	{DOOM_ACTION(A_BabyMetal), "A_BabyMetal"},
	{DOOM_ACTION(A_BspiAttack), "A_BspiAttack"},
	{DOOM_ACTION(A_Hoof), "A_Hoof"},
	{DOOM_ACTION(A_CyberAttack), "A_CyberAttack"},
	{DOOM_ACTION(A_PainAttack), "A_PainAttack"},
	{DOOM_ACTION(A_PainDie), "A_PainDie"},
	{DOOM_ACTION(A_KeenDie), "A_KeenDie"},
	{DOOM_ACTION(A_BrainPain), "A_BrainPain"},
	{DOOM_ACTION(A_BrainScream), "A_BrainScream"},
	{DOOM_ACTION(A_BrainDie), "A_BrainDie"},
	{DOOM_ACTION(A_BrainAwake), "A_BrainAwake"},
	{DOOM_ACTION(A_BrainSpit), "A_BrainSpit"},
	{DOOM_ACTION(A_SpawnSound), "A_SpawnSound"},
	{DOOM_ACTION(A_SpawnFly), "A_SpawnFly"},
	{DOOM_ACTION(A_BrainExplode), "A_BrainExplode"},
	{DOOM_ACTION(A_Detonate), "A_Detonate"},             // killough 8/9/98
	{DOOM_ACTION(A_Mushroom), "A_Mushroom"},             // killough 10/98
	{DOOM_ACTION(A_Die), "A_Die"},                       // killough 11/98
	{DOOM_ACTION(A_Spawn), "A_Spawn", 0, {0}, ThingIndexArg::Misc1}, // killough 11/98
	{DOOM_ACTION(A_Turn), "A_Turn"},                     // killough 11/98
	{DOOM_ACTION(A_Face), "A_Face"},                     // killough 11/98
	{DOOM_ACTION(A_Scratch), "A_Scratch"},               // killough 11/98
	{DOOM_ACTION(A_PlaySound), "A_PlaySound"},           // killough 11/98
	{DOOM_ACTION(A_RandomJump), "A_RandomJump"},         // killough 11/98
	{DOOM_ACTION(A_LineEffect), "A_LineEffect"},         // killough 11/98

	{DOOM_ACTION(A_FireOldBFG), "A_FireOldBFG"},           // killough 7/19/98: classic BFG firing function
	{DOOM_ACTION(A_BetaSkullAttack), "A_BetaSkullAttack"}, // killough 10/98: beta lost souls attacked different
	{DOOM_ACTION(A_Stop), "A_Stop"},

	// [XA] New mbf21 codepointers
	{DOOM_ACTION(A_SpawnObject), "A_SpawnObject", 8, {0}, ThingIndexArg::Args1},
	{DOOM_ACTION(A_MonsterProjectile), "A_MonsterProjectile", 5, {0}, ThingIndexArg::Args1},
	{DOOM_ACTION(A_MonsterBulletAttack), "A_MonsterBulletAttack", 5, {0, 0, 1, 3, 5}},
	{DOOM_ACTION(A_MonsterMeleeAttack), "A_MonsterMeleeAttack", 4, {3, 8, 0, 0}},
	{DOOM_ACTION(A_RadiusDamage), "A_RadiusDamage", 2},
	{DOOM_ACTION(A_NoiseAlert), "A_NoiseAlert", 0},
	{DOOM_ACTION(A_HealChase), "A_HealChase", 2},
	{DOOM_ACTION(A_SeekTracer), "A_SeekTracer", 2},
	{DOOM_ACTION(A_FindTracer), "A_FindTracer", 2, {0, 10}},
	{DOOM_ACTION(A_ClearTracer), "A_ClearTracer", 0},
	{DOOM_ACTION(A_JumpIfHealthBelow), "A_JumpIfHealthBelow", 2},
	{DOOM_ACTION(A_JumpIfTargetInSight), "A_JumpIfTargetInSight", 2},
	{DOOM_ACTION(A_JumpIfTargetCloser), "A_JumpIfTargetCloser", 2},
	{DOOM_ACTION(A_JumpIfTracerInSight), "A_JumpIfTracerInSight", 2},
	{DOOM_ACTION(A_JumpIfTracerCloser), "A_JumpIfTracerCloser", 2},
	{DOOM_ACTION(A_JumpIfFlagsSet), "A_JumpIfFlagsSet", 3},
	{DOOM_ACTION(A_AddFlags), "A_AddFlags", 2},
	{DOOM_ACTION(A_RemoveFlags), "A_RemoveFlags", 2},
	{DOOM_ACTION(A_WeaponProjectile), "A_WeaponProjectile", 5, {0}, ThingIndexArg::Args1},
	{DOOM_ACTION(A_WeaponBulletAttack), "A_WeaponBulletAttack", 5, {0, 0, 1, 5, 3}},
	{DOOM_ACTION(A_WeaponMeleeAttack), "A_WeaponMeleeAttack", 5, {2, 10, 1 * FRACUNIT, 0, 0}},
	{DOOM_ACTION(A_WeaponSound), "A_WeaponSound", 2},
	{DOOM_ACTION(A_WeaponAlert), "A_WeaponAlert", 0},
	{DOOM_ACTION(A_WeaponJump), "A_WeaponJump", 2},
	{DOOM_ACTION(A_ConsumeAmmo), "A_ConsumeAmmo", 1},
	{DOOM_ACTION(A_CheckAmmo), "A_CheckAmmo", 2},
	{DOOM_ACTION(A_RefireTo), "A_RefireTo", 2},
	{DOOM_ACTION(A_GunFlashTo), "A_GunFlashTo", 2},

	// This NULL entry must be the last in the list
	{nullptr, "A_NULL"}, // Ty 05/16/98
};

#undef DOOM_ACTION

int deh_maxhealth;
int deh_max_soul;
int deh_mega_health;

dboolean IsDehMaxHealth = false;
dboolean IsDehMaxSoul = false;
dboolean IsDehMegaHealth = false;

static uint64_t deh_stringToFlags(char* strval, const struct deh_flag_s* flags)
{
	uint64_t value;

	for(value = 0; (strval = strtok(strval, deh_getBitsDelims())); strval = nullptr)
	{
		const struct deh_flag_s* flag;

		for(flag = flags; flag->name; flag++)
		{
			if(deh_strcasecmp(strval, flag->name)) continue;

			value |= flag->value;
			break;
		}

		if(!flag->name)
			deh_log("Could not find MBF21 bit mnemonic %s\n", strval);
	}

	return value;
}

MobjFlag2 deh_stringToMBF21MobjFlags(char* strval)
{
	return static_cast<MobjFlag2>(deh_stringToFlags(strval, deh_mobjflags_mbf21));
}

MobjFlag deh_stringToMobjFlags(char* strval)
{
	return static_cast<MobjFlag>(deh_stringToFlags(strval, deh_mobjflags));
}

void deh_changeCompTranslucency()
{
	extern byte* edited_mobjinfo_bits;
	int i;
	int boom_translucent_sprites, vanilla_translucent_sprites, translucency_active;
	MobjType predefined_translucency[] = {
		MobjType::Fire, MobjType::Smoke, MobjType::Fatshot, MobjType::Bruisershot, MobjType::Spawnfire,
		MobjType::Troopshot, MobjType::Headshot, MobjType::Plasma, MobjType::Bfg, MobjType::Arachplaz, MobjType::Puff,
		MobjType::Tfog, MobjType::Ifog, MobjType::Misc12, MobjType::Inv, MobjType::Ins, MobjType::Mega
	};

	if(raven) return;

	boom_translucent_sprites = dsda_IntConfig(ConfigId::TranslucentSprites);
	vanilla_translucent_sprites = boom_translucent_sprites > 1;
	translucency_active = (compatibility_level >= CompLevel::BoomCompatibility) ? !comp[std::to_underlying(CompOption::Translucency)] : vanilla_translucent_sprites;

	// Reset translucency
	for(i = 0; (size_t)i < sizeof(predefined_translucency) / sizeof(predefined_translucency[0]); i++)
		if(!edited_mobjinfo_bits[std::to_underlying(predefined_translucency[i])])
			mobjinfo[std::to_underlying(predefined_translucency[i])].flags -= MobjFlag::Translucent;

	// Set translucency
	if(translucency_active)
		for(i = 0; (size_t)i < sizeof(predefined_translucency) / sizeof(predefined_translucency[0]); i++)
			if(!edited_mobjinfo_bits[std::to_underlying(predefined_translucency[i])])
				if(boom_translucent_sprites)
					mobjinfo[std::to_underlying(predefined_translucency[i])].flags |= MobjFlag::Translucent;

	// This updates the existing things in the map.
	if(in_game)
	{
		thinker_t *th, *start_th;
		int i;
		th = &thinkercap;
		start_th = th;

		do
		{
			th = th->next;
			if(th->function == reinterpret_cast<think_t>(P_MobjThinker))
			{
				mobj_t* mobj;
				mobj = (mobj_t*)th;

				for(i = 0; (size_t)i < sizeof(predefined_translucency) / sizeof(predefined_translucency[0]); i++)
					if(mobj->type == predefined_translucency[i])
						mobj->flags = mobjinfo[std::to_underlying(predefined_translucency[i])].flags;
			}
		}
		while(th != start_th);
	}
}

void deh_applyCompatibility()
{
	extern byte* edited_mobjinfo_bits;
	int comp_max = (compatibility_level == CompLevel::Doom12 ? 199 : 200);

	max_soul = (IsDehMaxSoul ? deh_max_soul : comp_max);
	mega_health = (IsDehMegaHealth ? deh_mega_health : comp_max);

	if(comp[std::to_underlying(CompOption::MaxHealth)])
	{
		maxhealth = 100;
		maxhealthbonus = (IsDehMaxHealth ? deh_maxhealth : comp_max);
	}
	else
	{
		maxhealth = (IsDehMaxHealth ? deh_maxhealth : 100);
		maxhealthbonus = maxhealth * 2;
	}

	if(raven) return;

	if(!edited_mobjinfo_bits[std::to_underlying(MobjType::Skull)])
	{
		if(compatibility_level == CompLevel::Doom12)
			mobjinfo[std::to_underlying(MobjType::Skull)].flags |= (MobjFlag::CountKill);
		else
			mobjinfo[std::to_underlying(MobjType::Skull)].flags -= (MobjFlag::CountKill);
	}

	deh_changeCompTranslucency();
}

// ====================================================================
// ProcessDehFile
// Purpose: Read and process a DEH or BEX file
// Args:    filename    -- name of the DEH/BEX file
//          outfilename -- output file (DEHOUT.TXT), appended to here
// Returns: void
//
// killough 10/98:
// substantially modified to allow input from wad lumps instead of .deh files.

static int processed_dehacked;

void ProcessDehFile(const char* filename, const char* outfilename, int lumpnum)
{
	DEHFILE infile, *filein = &infile; // killough 10/98
	char inbuffer[DEH_BUFFERMAX];      // Place to put the primary infostring
	const char* file_or_lump;
	static unsigned last_block;
	static long filepos;

	processed_dehacked = true;

	// Open output file if we're writing output
	if(outfilename && *outfilename && !deh_log_file)
	{
		static dboolean firstfile = true; // to allow append to output log
		if(!strcmp(outfilename, "-"))
			deh_log_file = stdout;
		else if(!(deh_log_file = M_OpenFile(outfilename, firstfile ? "wt" : "at")))
		{
			Log::Warn("Could not open -dehout file {}\n... using stdout.\n", outfilename);
			deh_log_file = stdout;
		}
		firstfile = false;
	}

	// killough 10/98: allow DEH files to come from wad lumps

	if(filename)
	{
		if(!(infile.f = M_OpenFile(filename, "rt")))
		{
			Log::Warn("-deh file {} not found\n", filename);
			return; // should be checked up front anyway
		}
		infile.lump = nullptr;
		file_or_lump = "file";
	}
	else // DEH file comes from lump indicated by third argument
	{
		infile.size = W_LumpLength(lumpnum);
		infile.inp = infile.lump = static_cast<const byte*>(W_LumpByNum(lumpnum));
		// [FG] skip empty DEHACKED lumps
		if(!infile.inp)
		{
			Log::Warn("skipping empty DEHACKED ({}) lump\n", lumpnum);
			return;
		}
		filename = lumpinfo[lumpnum].wadfile->name;
		file_or_lump = "lump from";
	}

	Log::Info("Loading DEH {} {}\n", file_or_lump, filename);
	deh_log("\nLoading DEH %s %s\n\n", file_or_lump, filename);

	// loop until end of file

	last_block = DEH_BLOCKMAX - 1;
	filepos = 0;
	while(dehfgets(inbuffer, sizeof(inbuffer), filein))
	{
		dboolean match;
		unsigned i;

		lfstrip(inbuffer);
		deh_log("Line='%s'\n", inbuffer);
		if(!*inbuffer || *inbuffer == '#' || *inbuffer == ' ')
			continue; /* Blank line or comment line */

		// -- If DEH_BLOCKMAX is set right, the processing is independently
		// -- handled based on data in the deh_blocks[] structure array

		// killough 10/98: INCLUDE code rewritten to allow arbitrary nesting,
		// and to greatly simplify code, fix memory leaks, other bugs

		if(!strnicmp(inbuffer, "INCLUDE", 7)) // include a file
		{
			// preserve state while including a file
			// killough 10/98: moved to here

			char* nextfile;
			dboolean oldnotext = includenotext; // killough 10/98

			// killough 10/98: exclude if inside wads (only to discourage
			// the practice, since the code could otherwise handle it)

			if(infile.lump)
			{
				deh_log("No files may be included from wads: %s\n", inbuffer);
				continue;
			}

			// check for no-text directive, used when including a DEH
			// file but using the BEX format to handle strings

			if(!strnicmp(nextfile = ptr_lstrip(inbuffer + 7), "NOTEXT", 6))
				includenotext = true, nextfile = ptr_lstrip(nextfile + 6);

			deh_log("Branching to include file %s...\n", nextfile);

			// killough 10/98:
			// Second argument must be NULL to prevent closing deh_log_file too soon

			ProcessDehFile(nextfile, nullptr, 0); // do the included file

			includenotext = oldnotext;
			deh_log("...continuing with %s\n", filename);
			continue;
		}

		for(match = 0, i = 0; i < DEH_BLOCKMAX - 1; i++)
			if(!strncasecmp(inbuffer, deh_blocks[i].key, strlen(deh_blocks[i].key)))
			{
				// matches one
				match = 1;
				break; // we got one, that's enough for this block
			}

		if(match) // inbuffer matches a valid block code name
			last_block = i;
		else if(last_block >= 10 && last_block < DEH_BLOCKMAX - 1) // restrict to BEX style lumps
		{
			// process that same line again with the last valid block code handler
			i = last_block;
			dehfseek(filein, filepos);
		}

		deh_log("Processing function [%d] for %s\n", i, deh_blocks[i].key);
		deh_blocks[i].fptr(filein, inbuffer); // call function

		filepos = dehftell(filein);
	}

	if(!infile.lump)
		fclose(infile.f); // Close real file

	if(outfilename) // killough 10/98: only at top recursion level
	{
		if(deh_log_file != stdout)
			fclose(deh_log_file);
		deh_log_file = nullptr;
	}

	deh_applyCompatibility();
}

// ====================================================================
// deh_procBexCodePointers
// Purpose: Handle [CODEPTR] block, BOOM Extension
// Args:    fpin  -- input file stream
//          line  -- current line in file to process
// Returns: void
//
static void deh_procBexCodePointers(DEHFILE* fpin, char* line)
{
	char key[DEH_MAXKEYLEN];
	char inbuffer[DEH_BUFFERMAX];
	int indexnum;
	char mnemonic[DEH_MAXKEYLEN]; // to hold the codepointer mnemonic
	int i;                        // looper
	dboolean found;               // know if we found this one during lookup or not
	dsda_deh_state_t deh_state;

	// Ty 05/16/98 - initialize it to something, dummy!
	strncpy(inbuffer, line, DEH_BUFFERMAX - 1);

	// for this one, we just read 'em until we hit a blank line
	while(!dehfeof(fpin) && *inbuffer && (*inbuffer != ' '))
	{
		if(!dehfgets(inbuffer, sizeof(inbuffer), fpin)) break;
		lfstrip(inbuffer);
		if(!*inbuffer) break; // killough 11/98: really exit on blank line

		// killough 8/98: allow hex numbers in input:
		if((3 != sscanf(inbuffer, "%s %i = %s", key, &indexnum, mnemonic)) || (stricmp(key, "FRAME")))
		{
			// NOTE: different format from normal
			deh_log("Invalid BEX codepointer line - must start with 'FRAME': '%s'\n", inbuffer);
			return; // early return
		}

		deh_log("Processing pointer at index %d: %s\n", indexnum, mnemonic);
		if(indexnum < 0)
		{
			deh_log("Pointer number must be positive (%d)\n", indexnum);
			return; // killough 10/98: fix SegViol
		}
		strcpy(key, "A_"); // reusing the key area to prefix the mnemonic
		strcat(key, ptr_lstrip(mnemonic));

		deh_state = dsda_GetDehState(indexnum);

		found = FALSE;
		i = -1; // incremented to start at zero at the top of the loop
		do      // Ty 05/16/98 - fix loop logic to look for null ending entry
		{
			++i;
			if(!stricmp(key, deh_bexptrs[i].lookup))
			{
				// Ty 06/01/98  - add  to states[].action for new djgcc version
				deh_state.state->action = deh_bexptrs[i].cptr; // assign
				deh_log(" - applied %s from codeptr[%d] to states[%d]\n",
					deh_bexptrs[i].lookup, i, indexnum);
				found = TRUE;
			}
		}
		while(!found && (deh_bexptrs[i].cptr != nullptr));

		if(!found)
			deh_log("Invalid frame pointer mnemonic '%s' at %d\n", mnemonic, indexnum);
	}
}

//---------------------------------------------------------------------------
// To be on the safe, compatible side, we manually convert DEH bitflags
// to prboom types - POPE
//---------------------------------------------------------------------------
static uint64_t getConvertedDEHBits(uint64_t bits)
{
	static const MobjFlag bitMap[32] = {
		/* cf linuxdoom-1.10 p_mobj.h */
		MobjFlag::Special,      // 0 Can be picked up - When touched the thing can be picked up.
		MobjFlag::Solid,        // 1 Obstacle - The thing is solid and will not let you (or others) pass through it
		MobjFlag::Shootable,    // 2 Shootable - Can be shot.
		MobjFlag::NoSector,     // 3 Total Invisibility - Invisible, but can be touched
		MobjFlag::NoBlockmap,   // 4 Don't use the blocklinks (inert but displayable)
		MobjFlag::Ambush,       // 5 Semi deaf - The thing is a deaf monster
		MobjFlag::JustHit,      // 6 In pain - Will try to attack right back after being hit
		MobjFlag::JustAttacked, // 7 Steps before attack - Will take at least one step before attacking
		MobjFlag::SpawnCeiling, // 8 Hangs from ceiling - When the level starts, this thing will be at ceiling height.
		MobjFlag::NoGravity,    // 9 No gravity - Gravity does not affect this thing
		MobjFlag::DropOff,      // 10 Travels over cliffs - Monsters normally do not walk off ledges/steps they could not walk up. With this set they can walk off any height of cliff. Usually only used for flying monsters.
		MobjFlag::Pickup,       // 11 Pick up items - The thing can pick up gettable items.
		MobjFlag::NoClip,       // 12 No clipping - Thing can walk through walls.
		MobjFlag::Slide,        // 13 Slides along walls - Keep info about sliding along walls (don't really know much about this one).
		MobjFlag::Float,        // 14 Floating - Thing can move to any height
		MobjFlag::Teleport,     // 15 Semi no clipping - Don't cross lines or look at teleport heights. (don't really know much about this one either).
		MobjFlag::Missile,      // 16 Projectiles - Behaves like a projectile, explodes when hitting something that blocks movement
		MobjFlag::Dropped,      // 17 Disappearing weapon - Dropped, not spawned (like an ammo clip) I have not had much success in using this one.
		MobjFlag::Shadow,       // 18 Partial invisibility - Drawn like a spectre.
		MobjFlag::NoBlood,      // 19 Puffs (vs. bleeds) - If hit will spawn bullet puffs instead of blood splats.
		MobjFlag::Corpse,       // 20 Sliding helpless - Will slide down steps when dead.
		MobjFlag::InFloat,      // 21 No auto levelling - float but not to target height (?)
		MobjFlag::CountKill,    // 22 Affects kill % - counted as a killable enemy and affects percentage kills on level summary.
		MobjFlag::CountItem,    // 23 Affects item % - affects percentage items gathered on level summary.
		MobjFlag::SkullFly,     // 24 Running - special handling for flying skulls.
		MobjFlag::NotDMatch,    // 25 Not in deathmatch - do not spawn in deathmatch (like keys)
		MobjFlag::Translation1, // 26 Color 1 (grey / red)
		MobjFlag::Translation2, // 27 Color 2 (brown / red)
		// Convert bit 28 to MF_TOUCHY, not (MF_TRANSLATION1|MF_TRANSLATION2)
		// fixes bug #1576151 (part 1)
		MobjFlag::Touchy,       // 28 - explodes on contact (MBF)
		MobjFlag::Bounces,      // 29 - bounces off walls and floors (MBF)
		MobjFlag::Friend,       // 30 - friendly monster helps players (MBF)
		MobjFlag::Translucent   // e6y: Translucency via dehacked/bex doesn't work without it
	};
	int i;
	uint64_t shiftBits = bits;
	MobjFlag convertedBits = MobjFlag{};
	for(i = 0; i < 32; i++)
	{
		if(shiftBits & 0x1) convertedBits |= bitMap[i];
		shiftBits >>= 1;
	}
	return std::to_underlying(convertedBits);
}

//---------------------------------------------------------------------------
// See usage below for an explanation of this function's existence - POPE
//---------------------------------------------------------------------------
static void setMobjInfoValue(int mobjInfoIndex, int keyIndex, uint64_t value)
{
	mobjinfo_t* mi;
	if(mobjInfoIndex >= num_mobj_types || mobjInfoIndex < 0) return;
	mi = &mobjinfo[mobjInfoIndex];
	switch(keyIndex)
	{
		case 0: mi->doomednum = (int)value;
			return;
		case 1: mi->spawnstate = static_cast<StateId>(value);
			return;
		case 2: mi->spawnhealth = (int)value;
			return;
		case 3: mi->seestate = static_cast<StateId>(value);
			return;
		case 4: mi->seesound = static_cast<SfxId>(value);
			return;
		case 5: mi->reactiontime = (int)value;
			return;
		case 6: mi->attacksound = static_cast<SfxId>(value);
			return;
		case 7: mi->painstate = static_cast<StateId>(value);
			return;
		case 8: mi->painchance = (int)value;
			return;
		case 9: mi->painsound = static_cast<SfxId>(value);
			return;
		case 10: mi->meleestate = static_cast<StateId>(value);
			return;
		case 11: mi->missilestate = static_cast<StateId>(value);
			return;
		case 12: mi->deathstate = static_cast<StateId>(value);
			return;
		case 13: mi->xdeathstate = static_cast<StateId>(value);
			return;
		case 14: mi->deathsound = static_cast<SfxId>(value);
			return;
		case 15: mi->speed = (int)value;
			return;
		case 16: mi->radius = (int)value;
			return;
		case 17: mi->height = (int)value;
			return;
		case 18: mi->mass = (int)value;
			return;
		case 19: mi->damage = (int)value;
			return;
		case 20: mi->activesound = static_cast<SfxId>(value);
			return;
		case 21: mi->flags = static_cast<MobjFlag>(value);
			return;
		// e6y
		// Correction of wrong processing of "Respawn frame" entry.
		// There is no more synch on http://www.doomworld.com/sda/dwdemo/w303-115.zip
		// (with correction in PIT_CheckThing)
		case 22:
			if(prboom_comp[std::to_underlying(PrboomComp::ForceIncorrectProcessingOfRespawnFrameEntry)].state)
			{
				mi->raisestate = static_cast<StateId>(value);
				return;
			}
			break;
		case 23:
			if(!prboom_comp[std::to_underlying(PrboomComp::ForceIncorrectProcessingOfRespawnFrameEntry)].state)
			{
				mi->raisestate = static_cast<StateId>(value);
				return;
			}
			break;
		case 24: // make it base zero (deh is 1-based)
			mi->droppeditem = static_cast<MobjType>(dsda_TranslateDehMobjIndex((int)value) - 1);
			return;

		// mbf21
		// custom groups count from the end of the vanilla list
		// -> no concern for clashes
		case 25:
			mi->infighting_group = (int)(value);
			if(mi->infighting_group < 0)
			{
				Log::Fatal("Infighting groups must be >= 0 (check your dehacked)");
				return;
			}
			mi->infighting_group = mi->infighting_group + std::to_underlying(InfightingGroup::End);
			return;
		case 26:
			mi->projectile_group = (int)(value);
			if(mi->projectile_group < 0)
				mi->projectile_group = std::to_underlying(ProjectileGroup::Groupless);
			else
				mi->projectile_group = mi->projectile_group + std::to_underlying(ProjectileGroup::End);
			return;
		case 27:
			mi->splash_group = (int)(value);
			if(mi->splash_group < 0)
			{
				Log::Fatal("Splash groups must be >= 0 (check your dehacked)");
				return;
			}
			mi->splash_group = mi->splash_group + std::to_underlying(SplashGroup::End);
			return;
		case 29: mi->ripsound = static_cast<SfxId>(value);
			return;
		case 30: mi->altspeed = (int)value;
			return;
		case 31: mi->meleerange = (int)value;
			return;

		// misc
		case 32: mi->bloodcolor = std::to_underlying(V_BloodColor((int)value));
			return;

		default: return;
	}
}

// ====================================================================
// deh_procThing
// Purpose: Handle DEH Thing block
// Args:    fpin  -- input file stream
//          line  -- current line in file to process
// Returns: void
//
// Ty 8/27/98 - revised to also allow mnemonics for
// bit masks for monster attributes
//

static void deh_procThing(DEHFILE* fpin, char* line)
{
	char key[DEH_MAXKEYLEN];
	char inbuffer[DEH_BUFFERMAX];
	uint64_t value; // All deh values are ints or longs
	int indexnum;
	int internal_index;
	int ix;
	char* strval;
	dsda_deh_mobjinfo_t deh_mobjinfo;

	strncpy(inbuffer, line, DEH_BUFFERMAX - 1);
	deh_log("Thing line: '%s'\n", inbuffer);

	// killough 8/98: allow hex numbers in input:
	ix = sscanf(inbuffer, "%s %i", key, &indexnum);
	deh_log("count=%d, Thing %d\n", ix, indexnum);

	// Note that the mobjinfo[] array is base zero, but object numbers
	// in the dehacked file start with one.  Grumble.
	internal_index = dsda_TranslateDehMobjIndex(indexnum) - 1;

	deh_mobjinfo = dsda_GetDehMobjInfo(internal_index);

	// now process the stuff
	// Note that for Things we can look up the key and use its offset
	// in the array of key strings as an int offset in the structure

	// get a line until a blank or end of file--it's not
	// blank now because it has our incoming key in it
	while(!dehfeof(fpin) && *inbuffer && (*inbuffer != ' '))
	{
		// e6y: Correction of wrong processing of Bits parameter if its value is equal to zero
		// No more desync on HACX demos.
		int bGetData;

		if(!dehfgets(inbuffer, sizeof(inbuffer), fpin)) break;
		lfstrip(inbuffer); // toss the end of line

		// killough 11/98: really bail out on blank lines (break != continue)
		if(!*inbuffer) break; // bail out with blank line between sections

		// e6y: Correction of wrong processing of Bits parameter if its value is equal to zero
		// No more desync on HACX demos.
		bGetData = deh_GetData(inbuffer, key, &value, &strval);
		if(!bGetData)
		{
			deh_log("Bad data pair in '%s'\n", inbuffer);
			continue;
		}

		for(ix = 0; deh_mobjinfo_fields[ix]; ix++)
		{
			if(deh_strcasecmp(key, deh_mobjinfo_fields[ix])) continue;

			if(!deh_strcasecmp(key, "MBF21 Bits"))
			{
				if(bGetData == 1)
				{
					value = deh_translate_bits(value, deh_mobjflags_mbf21);
				}
				else
				{
					value = std::to_underlying(deh_stringToMBF21MobjFlags(strval));
				}

				deh_mobjinfo.info->flags2 = static_cast<MobjFlag2>(value);
			}
			else if(deh_strcasecmp(key, "Bits"))
			{
				// standard value set

				// The old code here was the cause of a DEH-related bug in prboom.
				// When the mobjinfo_t.flags member was graduated to an int64, this
				// code was caught unawares and was indexing each property of the
				// mobjinfo as if it were still an int32. This caused sets of the
				// "raisestate" member to partially overwrite the "flags" member,
				// thus screwing everything up and making most DEH patches result in
				// unshootable enemy types. Moved to a separate function above
				// and stripped of all hairy struct address indexing. - POPE
				setMobjInfoValue(internal_index, ix, value);
			}
			else if(bGetData == 1)
			{
				// proff
				// bit set
				// e6y: Correction of wrong processing of Bits parameter if its value is equal to zero
				// No more desync on HACX demos.

				value = getConvertedDEHBits(value);
				deh_mobjinfo.info->flags = static_cast<MobjFlag>(value);
				*deh_mobjinfo.edited_bits = true; //e6y: changed by DEH
			}
			else
			{
				value = std::to_underlying(deh_stringToMobjFlags(strval));

				// Don't worry about conversion -- simply print values
				deh_log("Bits = 0x%08lX%08lX\n",
					(unsigned long)(value >> 32) & 0xffffffff,
					(unsigned long)value & 0xffffffff);
				deh_mobjinfo.info->flags = static_cast<MobjFlag>(value); // e6y
				*deh_mobjinfo.edited_bits = true; //e6y: changed by DEH
			}

			deh_log("Assigned 0x%08lx%08lx to %s(%d) at index %d\n",
				(unsigned long)(value >> 32) & 0xffffffff,
				(unsigned long)value & 0xffffffff, key, indexnum, ix);
		}
	}
}

// ====================================================================
// deh_procFrame
// Purpose: Handle DEH Frame block
// Args:    fpin  -- input file stream
//          line  -- current line in file to process
// Returns: void
//
static void deh_procFrame(DEHFILE* fpin, char* line)
{
	char key[DEH_MAXKEYLEN];
	char inbuffer[DEH_BUFFERMAX];
	uint64_t value; // All deh values are ints or longs
	int indexnum;
	char* strval;
	int bGetData;
	dsda_deh_state_t deh_state;

	strncpy(inbuffer, line, DEH_BUFFERMAX - 1);

	// killough 8/98: allow hex numbers in input:
	sscanf(inbuffer, "%s %i", key, &indexnum);
	deh_log("Processing Frame at index %d: %s\n", indexnum, key);
	if(indexnum < 0)
	{
		deh_log("Frame number must be positive (%d)\n", indexnum);
		return;
	}

	deh_state = dsda_GetDehState(indexnum);

	while(!dehfeof(fpin) && *inbuffer && (*inbuffer != ' '))
	{
		if(!dehfgets(inbuffer, sizeof(inbuffer), fpin)) break;
		lfstrip(inbuffer);
		if(!*inbuffer) break; // killough 11/98
		bGetData = deh_GetData(inbuffer, key, &value, &strval);
		if(!bGetData) // returns TRUE if ok
		{
			deh_log("Bad data pair in '%s'\n", inbuffer);
			continue;
		}

		if(!deh_strcasecmp(key, deh_state_fields[0])) // Sprite number
		{
			deh_log(" - sprite = %ld\n", (long)value);
			deh_state.state->sprite = (SpriteId)value;
		}
		else if(!deh_strcasecmp(key, deh_state_fields[1])) // Sprite subnumber
		{
			deh_log(" - frame = %ld\n", (long)value);
			deh_state.state->frame = (long)value; // long
		}
		else if(!deh_strcasecmp(key, deh_state_fields[2])) // Duration
		{
			deh_log(" - tics = %ld\n", (long)value);
			deh_state.state->tics = (long)value; // long
		}
		else if(!deh_strcasecmp(key, deh_state_fields[3])) // Next frame
		{
			deh_log(" - nextstate = %ld\n", (long)value);
			deh_state.state->nextstate = (StateId)value;
		}
		else if(!deh_strcasecmp(key, deh_state_fields[4])) // Codep frame (not set in Frame deh block)
		{
			deh_log(" - codep, should not be set in Frame section!\n");
			/* nop */
			;
		}
		else if(!deh_strcasecmp(key, deh_state_fields[5])) // Unknown 1
		{
			deh_log(" - misc1 = %ld\n", (long)value);
			deh_state.state->misc1 = (long)value; // long
		}
		else if(!deh_strcasecmp(key, deh_state_fields[6])) // Unknown 2
		{
			deh_log(" - misc2 = %ld\n", (long)value);
			deh_state.state->misc2 = (long)value; // long
		}
		else if(!deh_strcasecmp(key, deh_state_fields[7])) // Args1
		{
			deh_log(" - args[0] = %lld\n", (statearg_t)value);
			deh_state.state->args[0] = (statearg_t)value;
			*deh_state.defined_codeptr_args |= (1 << 0);
		}
		else if(!deh_strcasecmp(key, deh_state_fields[8])) // Args2
		{
			deh_log(" - args[1] = %lld\n", (statearg_t)value);
			deh_state.state->args[1] = (statearg_t)value;
			*deh_state.defined_codeptr_args |= (1 << 1);
		}
		else if(!deh_strcasecmp(key, deh_state_fields[9])) // Args3
		{
			deh_log(" - args[2] = %lld\n", (statearg_t)value);
			deh_state.state->args[2] = (statearg_t)value;
			*deh_state.defined_codeptr_args |= (1 << 2);
		}
		else if(!deh_strcasecmp(key, deh_state_fields[10])) // Args4
		{
			deh_log(" - args[3] = %lld\n", (statearg_t)value);
			deh_state.state->args[3] = (statearg_t)value;
			*deh_state.defined_codeptr_args |= (1 << 3);
		}
		else if(!deh_strcasecmp(key, deh_state_fields[11])) // Args5
		{
			deh_log(" - args[4] = %lld\n", (statearg_t)value);
			deh_state.state->args[4] = (statearg_t)value;
			*deh_state.defined_codeptr_args |= (1 << 4);
		}
		else if(!deh_strcasecmp(key, deh_state_fields[12])) // Args6
		{
			deh_log(" - args[5] = %lld\n", (statearg_t)value);
			deh_state.state->args[5] = (statearg_t)value;
			*deh_state.defined_codeptr_args |= (1 << 5);
		}
		else if(!deh_strcasecmp(key, deh_state_fields[13])) // Args7
		{
			deh_log(" - args[6] = %lld\n", (statearg_t)value);
			deh_state.state->args[6] = (statearg_t)value;
			*deh_state.defined_codeptr_args |= (1 << 6);
		}
		else if(!deh_strcasecmp(key, deh_state_fields[14])) // Args8
		{
			deh_log(" - args[7] = %lld\n", (statearg_t)value);
			deh_state.state->args[7] = (statearg_t)value;
			*deh_state.defined_codeptr_args |= (1 << 7);
		}
		else if(!deh_strcasecmp(key, deh_state_fields[15])) // MBF21 Bits
		{
			if(bGetData == 1)
			{
				value = deh_translate_bits(value, deh_stateflags_mbf21);
			}
			else
			{
				for(value = 0; (strval = strtok(strval, deh_getBitsDelims())); strval = nullptr)
				{
					const struct deh_flag_s* flag;

					for(flag = deh_stateflags_mbf21; flag->name; flag++)
					{
						if(deh_strcasecmp(strval, flag->name)) continue;

						value |= flag->value;
						break;
					}

					if(!flag->name)
					{
						deh_log("Could not find MBF21 frame bit mnemonic %s\n", strval);
					}
				}
			}

			deh_state.state->flags = value;
		}
		else
			deh_log("Invalid frame string index for '%s'\n", key);
	}
}

// ====================================================================
// deh_procPointer
// Purpose: Handle DEH Code pointer block, can use BEX [CODEPTR] instead
// Args:    fpin  -- input file stream
//          line  -- current line in file to process
// Returns: void
//
static void deh_procPointer(DEHFILE* fpin, char* line) // done
{
	char key[DEH_MAXKEYLEN];
	char inbuffer[DEH_BUFFERMAX];
	uint64_t value; // All deh values are ints or longs
	int indexnum;
	size_t i; // looper
	dsda_deh_state_t deh_state, ptr_state;

	strncpy(inbuffer, line, DEH_BUFFERMAX - 1);
	// NOTE: different format from normal

	// killough 8/98: allow hex numbers in input, fix error case:
	if(sscanf(inbuffer, "%*s %*i (%s %i)", key, &indexnum) != 2)
	{
		deh_log("Bad data pair in '%s'\n", inbuffer);
		return;
	}

	deh_log("Processing Pointer at index %d: %s\n", indexnum, key);
	if(indexnum < 0)
	{
		deh_log("Pointer number must be positive (%d)\n", indexnum);
		return;
	}

	deh_state = dsda_GetDehState(indexnum);

	while(!dehfeof(fpin) && *inbuffer && (*inbuffer != ' '))
	{
		if(!dehfgets(inbuffer, sizeof(inbuffer), fpin)) break;
		lfstrip(inbuffer);
		if(!*inbuffer) break;                         // killough 11/98
		if(!deh_GetData(inbuffer, key, &value, nullptr)) // returns TRUE if ok
		{
			deh_log("Bad data pair in '%s'\n", inbuffer);
			continue;
		}

		ptr_state = dsda_GetDehState(value);

		if(!deh_strcasecmp(key, deh_state_fields[4])) // Codep frame (not set in Frame deh block)
		{
			deh_state.state->action = *ptr_state.codeptr;
			deh_log(" - applied from codeptr[%ld] to states[%d]\n", (long)value, indexnum);
			// Write BEX-oriented line to match:
			for(i = 0; i < sizeof(deh_bexptrs) / sizeof(*deh_bexptrs); i++)
			{
				if(!memcmp(&deh_bexptrs[i].cptr, ptr_state.codeptr, sizeof(actionf_t)))
				{
					deh_log("BEX [CODEPTR] -> FRAME %d = %s\n", indexnum, &deh_bexptrs[i].lookup[2]);
					break;
				}
				if(deh_bexptrs[i].cptr == nullptr) // stop at null entry
					break;
			}
		}
		else
			deh_log("Invalid frame pointer index for '%s' at %ld\n", key, (long)value);
	}
}

// ====================================================================
// deh_procSounds
// Purpose: Handle DEH Sounds block
// Args:    fpin  -- input file stream
//          line  -- current line in file to process
// Returns: void
//
static void deh_procSounds(DEHFILE* fpin, char* line)
{
	char key[DEH_MAXKEYLEN];
	char inbuffer[DEH_BUFFERMAX];
	uint64_t value; // All deh values are ints or longs
	int indexnum;
	sfxinfo_t* deh_sfx;

	strncpy(inbuffer, line, DEH_BUFFERMAX - 1);

	// killough 8/98: allow hex numbers in input:
	sscanf(inbuffer, "%s %i", key, &indexnum);
	deh_log("Processing Sounds at index %d: %s\n", indexnum, key);
	if(indexnum < 0)
		deh_log("Sound number must be positive (%d)\n", indexnum);

	deh_sfx = dsda_GetDehSFX(indexnum);

	while(!dehfeof(fpin) && *inbuffer && (*inbuffer != ' '))
	{
		if(!dehfgets(inbuffer, sizeof(inbuffer), fpin)) break;
		lfstrip(inbuffer);
		if(!*inbuffer) break;                         // killough 11/98
		if(!deh_GetData(inbuffer, key, &value, nullptr)) // returns TRUE if ok
		{
			deh_log("Bad data pair in '%s'\n", inbuffer);
			continue;
		}

		if(!deh_strcasecmp(key, "Offset"));        // ignored
		else if(!deh_strcasecmp(key, "Zero/One")); // ignored
		else if(!deh_strcasecmp(key, "Value"))
			deh_sfx->priority = (int)value;
		else if(!deh_strcasecmp(key, "Zero 1")); // ignored
		else if(!deh_strcasecmp(key, "Zero 2"))
			deh_sfx->pitch = (int)value;
		else if(!deh_strcasecmp(key, "Zero 3"));
		else if(!deh_strcasecmp(key, "Zero 4"));     // ignored
		else if(!deh_strcasecmp(key, "Neg. One 1")); // ignored
		else if(!deh_strcasecmp(key, "Neg. One 2")); // ignored
		else
			deh_log("Invalid sound string index for '%s'\n", key);
	}
}

// ====================================================================
// deh_procAmmo
// Purpose: Handle DEH Ammo block
// Args:    fpin  -- input file stream
//          line  -- current line in file to process
// Returns: void
//
static void deh_procAmmo(DEHFILE* fpin, char* line)
{
	char key[DEH_MAXKEYLEN];
	char inbuffer[DEH_BUFFERMAX];
	uint64_t value; // All deh values are ints or longs
	int indexnum;

	strncpy(inbuffer, line, DEH_BUFFERMAX - 1);

	// killough 8/98: allow hex numbers in input:
	sscanf(inbuffer, "%s %i", key, &indexnum);
	deh_log("Processing Ammo at index %d: %s\n", indexnum, key);
	if(indexnum < 0 || indexnum >= std::to_underlying(AmmoType::Count))
		deh_log("Bad ammo number %d of %d\n", indexnum, AmmoType::Count);

	while(!dehfeof(fpin) && *inbuffer && (*inbuffer != ' '))
	{
		if(!dehfgets(inbuffer, sizeof(inbuffer), fpin)) break;
		lfstrip(inbuffer);
		if(!*inbuffer) break;                         // killough 11/98
		if(!deh_GetData(inbuffer, key, &value, nullptr)) // returns TRUE if ok
		{
			deh_log("Bad data pair in '%s'\n", inbuffer);
			continue;
		}
		if(!deh_strcasecmp(key, deh_ammo[0])) // Max ammo
			maxammo[indexnum] = (int)value;
		else if(!deh_strcasecmp(key, deh_ammo[1])) // Per ammo
			clipammo[indexnum] = (int)value;
		else
			deh_log("Invalid ammo string index for '%s'\n", key);
	}
}

// ====================================================================
// deh_procWeapon
// Purpose: Handle DEH Weapon block
// Args:    fpin  -- input file stream
//          line  -- current line in file to process
// Returns: void
//
static void deh_procWeapon(DEHFILE* fpin, char* line)
{
	char key[DEH_MAXKEYLEN];
	char inbuffer[DEH_BUFFERMAX];
	uint64_t value; // All deh values are ints or longs
	int indexnum;
	char* strval;
	int bGetData;

	strncpy(inbuffer, line, DEH_BUFFERMAX - 1);

	// killough 8/98: allow hex numbers in input:
	sscanf(inbuffer, "%s %i", key, &indexnum);
	deh_log("Processing Weapon at index %d: %s\n", indexnum, key);
	if(indexnum < 0 || indexnum >= std::to_underlying(WeaponType::Count))
		deh_log("Bad weapon number %d of %d\n", indexnum, AmmoType::Count);

	while(!dehfeof(fpin) && *inbuffer && (*inbuffer != ' '))
	{
		if(!dehfgets(inbuffer, sizeof(inbuffer), fpin)) break;
		lfstrip(inbuffer);
		if(!*inbuffer) break; // killough 11/98
		bGetData = deh_GetData(inbuffer, key, &value, &strval);
		if(!bGetData) // returns TRUE if ok
		{
			deh_log("Bad data pair in '%s'\n", inbuffer);
			continue;
		}
		if(!deh_strcasecmp(key, deh_weapon[0])) // Ammo type
		{
			if(!raven && value == 5) value = std::to_underlying(AmmoType::NoAmmo);
			weaponinfo[indexnum].ammo = (AmmoType)value;
		}
		else if(!deh_strcasecmp(key, deh_weapon[1])) // Deselect frame
			weaponinfo[indexnum].upstate = static_cast<StateId>(value);
		else if(!deh_strcasecmp(key, deh_weapon[2])) // Select frame
			weaponinfo[indexnum].downstate = static_cast<StateId>(value);
		else if(!deh_strcasecmp(key, deh_weapon[3])) // Bobbing frame
			weaponinfo[indexnum].readystate = static_cast<StateId>(value);
		else if(!deh_strcasecmp(key, deh_weapon[4])) // Shooting frame
			weaponinfo[indexnum].atkstate = static_cast<StateId>(value);
		else if(!deh_strcasecmp(key, deh_weapon[5])) // Firing frame
			weaponinfo[indexnum].flashstate = static_cast<StateId>(value);
		else if(!deh_strcasecmp(key, deh_weapon[6])) // Ammo per shot
		{
			weaponinfo[indexnum].ammopershot = (int)value;
			weaponinfo[indexnum].intflags |= WeaponIntFlag::EnableAps;
		}
		else if(!deh_strcasecmp(key, deh_weapon[7])) // MBF21 Bits
		{
			if(bGetData == 1)
			{
				value = deh_translate_bits(value, deh_weaponflags_mbf21);
			}
			else
			{
				for(value = 0; (strval = strtok(strval, deh_getBitsDelims())); strval = nullptr)
				{
					const struct deh_flag_s* flag;

					for(flag = deh_weaponflags_mbf21; flag->name; flag++)
					{
						if(deh_strcasecmp(strval, flag->name)) continue;

						value |= flag->value;
						break;
					}

					if(!flag->name)
					{
						deh_log("Could not find MBF21 weapon bit mnemonic %s\n", strval);
					}
				}
			}

			weaponinfo[indexnum].flags = static_cast<WeaponFlag>(value);
		}
		else
			deh_log("Invalid weapon string index for '%s'\n", key);
	}
}

// ====================================================================
// deh_procSprite
// Purpose: Dummy - we do not support the DEH Sprite block
// Args:    fpin  -- input file stream
//          line  -- current line in file to process
// Returns: void
//
static void deh_procSprite(DEHFILE* fpin, char* line) // Not supported
{
	char key[DEH_MAXKEYLEN];
	char inbuffer[DEH_BUFFERMAX];
	int indexnum;

	// Too little is known about what this is supposed to do, and
	// there are better ways of handling sprite renaming.  Not supported.

	strncpy(inbuffer, line, DEH_BUFFERMAX - 1);

	// killough 8/98: allow hex numbers in input:
	sscanf(inbuffer, "%s %i", key, &indexnum);
	deh_log("Ignoring Sprite offset change at index %d: %s\n", indexnum, key);
	while(!dehfeof(fpin) && *inbuffer && (*inbuffer != ' '))
	{
		if(!dehfgets(inbuffer, sizeof(inbuffer), fpin)) break;
		lfstrip(inbuffer);
		if(!*inbuffer) break; // killough 11/98
		// ignore line
		deh_log("- %s\n", inbuffer);
	}
}

// ====================================================================
// deh_procPars
// Purpose: Handle BEX extension for PAR times
// Args:    fpin  -- input file stream
//          line  -- current line in file to process
// Returns: void
//
static void deh_procPars(DEHFILE* fpin, char* line) // extension
{
	char key[DEH_MAXKEYLEN];
	char inbuffer[DEH_BUFFERMAX];
	int indexnum;
	int episode, level, partime, oldpar;

	// new item, par times
	// usage: After [PARS] Par 0 section identifier, use one or more of these
	// lines:
	//  par 3 5 120
	//  par 14 230
	// The first would make the par for E3M5 be 120 seconds, and the
	// second one makes the par for MAP14 be 230 seconds.  The number
	// of parameters on the line determines which group of par values
	// is being changed.  Error checking is done based on current fixed
	// array sizes of[4][10] and [32]

	strncpy(inbuffer, line, DEH_BUFFERMAX - 1);

	// killough 8/98: allow hex numbers in input:
	sscanf(inbuffer, "%s %i", key, &indexnum);
	deh_log("Processing Par value at index %d: %s\n", indexnum, key);
	// indexnum is a dummy entry
	while(!dehfeof(fpin) && *inbuffer && (*inbuffer != ' '))
	{
		if(!dehfgets(inbuffer, sizeof(inbuffer), fpin)) break;
		lfstrip(M_Strlwr(inbuffer)); // lowercase it
		if(!*inbuffer) break;        // killough 11/98
		if(3 != sscanf(inbuffer, "par %i %i %i", &episode, &level, &partime))
		{
			// not 3
			if(2 != sscanf(inbuffer, "par %i %i", &level, &partime))
			{
				// not 2
				deh_log("Invalid par time setting string: %s\n", inbuffer);
			}
			else
			{
				// is 2
				// Ty 07/11/98 - wrong range check, not zero-based
				if(level < 1 || level > 32) // base 0 array (but 1-based parm)
				{
					deh_log("Invalid MAPnn value MAP%d\n", level);
				}
				else
				{
					oldpar = cpars[level - 1];
					deh_log("Changed par time for MAP%02d from %d to %d\n", level, oldpar, partime);
					cpars[level - 1] = partime;
					deh_pars = TRUE;
				}
			}
		}
		else
		{
			// is 3
			// note that though it's a [4][10] array, the "left" and "top" aren't used,
			// effectively making it a base 1 array.
			// Ty 07/11/98 - level was being checked against max 3 - dumb error
			// Note that episode 4 does not have par times per original design
			// in Ultimate DOOM so that is not supported here.
			if(episode < 1 || episode > 3 || level < 1 || level > 9)
			{
				deh_log("Invalid ExMx values E%dM%d\n", episode, level);
			}
			else
			{
				oldpar = pars[episode][level];
				pars[episode][level] = partime;
				deh_log("Changed par time for E%dM%d from %d to %d\n", episode, level, oldpar, partime);
				deh_pars = TRUE;
			}
		}
	}
}

// ====================================================================
// deh_procCheat
// Purpose: Handle DEH Cheat block
// Args:    fpin  -- input file stream
//          line  -- current line in file to process
// Returns: void
//
static void deh_procCheat(DEHFILE* fpin, char* line) // done
{
	char key[DEH_MAXKEYLEN];
	char inbuffer[DEH_BUFFERMAX];
	uint64_t value;     // All deh values are ints or longs
	char ch = 0;        // CPhipps - `writable' null string to initialise...
	char* strval = &ch; // pointer to the value area
	int ix, iy;         // array indices
	char* p;            // utility pointer

	deh_log("Processing Cheat: %s\n", line);

	strncpy(inbuffer, line, DEH_BUFFERMAX - 1);
	while(!dehfeof(fpin) && *inbuffer && (*inbuffer != ' '))
	{
		if(!dehfgets(inbuffer, sizeof(inbuffer), fpin)) break;
		lfstrip(inbuffer);
		if(!*inbuffer) break;                            // killough 11/98
		if(!deh_GetData(inbuffer, key, &value, &strval)) // returns TRUE if ok
		{
			deh_log("Bad data pair in '%s'\n", inbuffer);
			continue;
		}
		// Otherwise we got a (perhaps valid) cheat name,
		// so look up the key in the array

		// killough 4/18/98: use main cheat code table in st_stuff.c now
		for(ix = 0; cheat[ix].cheat; ix++)
			if(cheat[ix].deh_cheat) // killough 4/18/98: skip non-deh
			{
				if(!stricmp(key, cheat[ix].deh_cheat)) // found the cheat, ignored case
				{
					// replace it but don't overflow it.  Use current length as limit.
					// Ty 03/13/98 - add 0xff code
					// Deal with the fact that the cheats in deh files are extended
					// with character 0xFF to the original cheat length, which we don't do.
					for(iy = 0; strval[iy]; iy++)
						strval[iy] = (strval[iy] == (char)0xff) ? '\0' : strval[iy];

					iy = ix; // killough 4/18/98

					// Ty 03/14/98 - skip leading spaces
					p = strval;
					while(*p == ' ') ++p;

					//e6y: ability to ignore cheats in dehacked files.
					if(dsda_IntConfig(ConfigId::DehApplyCheats) && !dsda_Flag(ArgId::Nocheats))
					{
						cheat[iy].cheat = Z_Strdup(p);
						deh_log("Assigned new cheat '%s' to cheat '%s'at index %d\n",
							p, cheat[ix].deh_cheat, iy); // killough 4/18/98
					}
				}
			}
		deh_log("- %s\n", inbuffer);
	}
}

// ====================================================================
// deh_procMisc
// Purpose: Handle DEH Misc block
// Args:    fpin  -- input file stream
//          line  -- current line in file to process
// Returns: void
//
static void deh_procMisc(DEHFILE* fpin, char* line) // done
{
	char key[DEH_MAXKEYLEN];
	char inbuffer[DEH_BUFFERMAX];
	uint64_t value; // All deh values are ints or longs

	strncpy(inbuffer, line, DEH_BUFFERMAX - 1);
	while(!dehfeof(fpin) && *inbuffer && (*inbuffer != ' '))
	{
		if(!dehfgets(inbuffer, sizeof(inbuffer), fpin)) break;
		lfstrip(inbuffer);
		if(!*inbuffer) break;                         // killough 11/98
		if(!deh_GetData(inbuffer, key, &value, nullptr)) // returns TRUE if ok
		{
			deh_log("Bad data pair in '%s'\n", inbuffer);
			continue;
		}
		// Otherwise it's ok
		deh_log("Processing Misc item '%s'\n", key);

		if(!deh_strcasecmp(key, deh_misc[0])) // Initial Health
			initial_health = (int)value;
		else if(!deh_strcasecmp(key, deh_misc[1])) // Initial Bullets
			initial_bullets = (int)value;
		else if(!deh_strcasecmp(key, deh_misc[2])) // Max Health
		{
			IsDehMaxHealth = true;
			deh_maxhealth = (int)value; //e6y
		}
		else if(!deh_strcasecmp(key, deh_misc[3])) // Max Armor
			max_armor = (int)value;
		else if(!deh_strcasecmp(key, deh_misc[4])) // Green Armor Class
			green_armor_class = (int)value;
		else if(!deh_strcasecmp(key, deh_misc[5])) // Blue Armor Class
			blue_armor_class = (int)value;
		else if(!deh_strcasecmp(key, deh_misc[6])) // Max Soulsphere
		{
			IsDehMaxSoul = true;
			deh_max_soul = (int)value; //e6y
		}
		else if(!deh_strcasecmp(key, deh_misc[7])) // Soulsphere Health
			soul_health = (int)value;
		else if(!deh_strcasecmp(key, deh_misc[8])) // Megasphere Health
		{
			IsDehMegaHealth = true;
			deh_mega_health = (int)value; //e6y
		}
		else if(!deh_strcasecmp(key, deh_misc[9])) // God Mode Health
			god_health = (int)value;
		else if(!deh_strcasecmp(key, deh_misc[10])) // IDFA Armor
			idfa_armor = (int)value;
		else if(!deh_strcasecmp(key, deh_misc[11])) // IDFA Armor Class
			idfa_armor_class = (int)value;
		else if(!deh_strcasecmp(key, deh_misc[12])) // IDKFA Armor
			idkfa_armor = (int)value;
		else if(!deh_strcasecmp(key, deh_misc[13])) // IDKFA Armor Class
			idkfa_armor_class = (int)value;
		else if(!deh_strcasecmp(key, deh_misc[14])) // BFG Cells/Shot
		{
			weaponinfo[std::to_underlying(WeaponType::Bfg)].ammopershot = bfgcells = (int)value;
			bfgcells_modified = true;
		}
		else if(!deh_strcasecmp(key, deh_misc[15])) // Monsters Infight
		{
			// e6y: Dehacked support - monsters infight
			if(value == 202) monsters_infight = 0;
			else if(value == 221) monsters_infight = 1;
			else deh_log("Invalid value for 'Monsters Infight': %i", (int)value);

			/* No such switch in DOOM - nop */ //e6y ;
		}
		else
			deh_log("Invalid misc item string index for '%s'\n", key);
	}
}

// ====================================================================
// deh_procText
// Purpose: Handle DEH Text block
// Notes:   We look things up in the current information and if found
//          we replace it.  At the same time we write the new and
//          improved BEX syntax to the log file for future use.
// Args:    fpin  -- input file stream
//          line  -- current line in file to process
// Returns: void
//
static void deh_procText(DEHFILE* fpin, char* line)
{
	char key[DEH_MAXKEYLEN];
	char inbuffer[DEH_BUFFERMAX * 2]; // can't use line -- double size buffer too.
	int i;                            // loop variable
	int fromlen, tolen;               // as specified on the text block line
	int usedlen;                      // shorter of fromlen and tolen if not matched
	dboolean found = FALSE;           // to allow early exit once found
	char* line2 = nullptr;               // duplicate line for rerouting

	// Ty 04/11/98 - Included file may have NOTEXT skip flag set
	if(includenotext) // flag to skip included deh-style text
	{
		deh_log("Skipped text block because of notext directive\n");
		strcpy(inbuffer, line);
		while(!dehfeof(fpin) && *inbuffer && (*inbuffer != ' '))
			dehfgets(inbuffer, sizeof(inbuffer), fpin); // skip block
		// Ty 05/17/98 - don't care if this fails
		return;                                         // ************** Early return
	}

	// killough 8/98: allow hex numbers in input:
	sscanf(line, "%s %i %i", key, &fromlen, &tolen);
	deh_log("Processing Text (key=%s, from=%d, to=%d)\n", key, fromlen, tolen);

	// killough 10/98: fix incorrect usage of feof
	{
		int c, totlen = 0;
		while(totlen < fromlen + tolen && (c = dehfgetc(fpin)) != EOF)
			if(c != '\r')
				inbuffer[totlen++] = c;
		inbuffer[totlen] = '\0';
	}

	// if the from and to are 4, this may be a sprite rename.  Check it
	// against the array and process it as such if it matches.  Remember
	// that the original names are (and should remain) uppercase.
	// Future: this will be from a separate [SPRITES] block.
	if(fromlen == 4 && tolen == 4)
	{
		i = dsda_GetDehSpriteIndex(inbuffer);

		if(i >= 0)
		{
			char* s;

			deh_log("Changing name of sprite at index %d from %s to %*s\n",
				i, sprnames[i], tolen, &inbuffer[fromlen]);

			// CPhipps - fix constness problem
			sprnames[i] = s = Z_Strdup(sprnames[i]);
			strncpy(s, &inbuffer[fromlen], tolen);

			found = TRUE;
		}
	}

	if(!found && fromlen < 7 && tolen < 7) // lengths of music and sfx are 6 or shorter
	{
		usedlen = (fromlen < tolen) ? fromlen : tolen;
		if(fromlen != tolen)
			deh_log("Warning: Mismatched lengths from=%d, to=%d, used %d\n", fromlen, tolen, usedlen);

		i = dsda_GetDehSFXIndex(inbuffer, (size_t)fromlen);
		if(i >= 0)
		{
			deh_log("Changing name of sfx from %s to %*s\n",
				S_sfx[i].name, usedlen, &inbuffer[fromlen]);

			S_sfx[i].name = deh_sfx_name(&inbuffer[fromlen]);

			found = TRUE;
		}
		else
		{
			i = dsda_GetDehMusicIndex(inbuffer, (size_t)fromlen);
			if(i >= 0)
			{
				deh_log("Changing name of music from %s to %*s\n",
					S_music[i].name, usedlen, &inbuffer[fromlen]);

				S_music[i].name = Z_Strdup(&inbuffer[fromlen]);

				found = TRUE;
			}
		}
	}

	if(!found) // Nothing we want to handle here--see if strings can deal with it.
	{
		deh_log("Checking text area through strings for '%.12s%s' from=%d to=%d\n",
			inbuffer, (strlen(inbuffer) > 12) ? "..." : "", fromlen, tolen);
		if((size_t)fromlen <= strlen(inbuffer))
		{
			line2 = Z_Strdup(&inbuffer[fromlen]);
			inbuffer[fromlen] = '\0';
		}

		deh_procStringSub(nullptr, inbuffer, line2);
	}
	Z_Free(line2); // may be nullptr, ignored by free()
}

static void deh_procError(DEHFILE* fpin, char* line)
{
	char inbuffer[DEH_BUFFERMAX];

	strncpy(inbuffer, line, DEH_BUFFERMAX - 1);
	deh_log("Unmatched Block: '%s'\n", inbuffer);
}

// ====================================================================
// deh_procStrings
// Purpose: Handle BEX [STRINGS] extension
// Args:    fpin  -- input file stream
//          line  -- current line in file to process
// Returns: void
//
static void deh_procStrings(DEHFILE* fpin, char* line)
{
	char key[DEH_MAXKEYLEN];
	char inbuffer[DEH_BUFFERMAX];
	uint64_t value;                // All deh values are ints or longs
	char* strval;                  // holds the string value of the line
	static size_t maxstrlen = 128; // maximum string length, bumped 128 at
	// a time as needed
	// holds the final result of the string after concatenation
	static char* holdstring = nullptr;
	dboolean found = false; // looking for string continuation

	deh_log("Processing extended string substitution\n");

	if(!holdstring) holdstring = static_cast<char*>(Z_Malloc(maxstrlen * sizeof(*holdstring)));

	*holdstring = '\0'; // empty string to start with
	strncpy(inbuffer, line, DEH_BUFFERMAX - 1);
	// Ty 04/24/98 - have to allow inbuffer to start with a blank for
	// the continuations of C1TEXT etc.
	while(!dehfeof(fpin) && *inbuffer) /* && (*inbuffer != ' ') */
	{
		if(!dehfgets(inbuffer, sizeof(inbuffer), fpin)) break;
		if(*inbuffer == '#') continue; // skip comment lines
		lfstrip(inbuffer);
		if(!*inbuffer && !*holdstring) break; // killough 11/98
		if(!*holdstring)                      // first one--get the key
		{
			if(!deh_GetData(inbuffer, key, &value, &strval)) // returns TRUE if ok
			{
				deh_log("Bad data pair in '%s'\n", inbuffer);
				continue;
			}
		}
		while(strlen(holdstring) + strlen(inbuffer) > maxstrlen) // Ty03/29/98 - fix stupid error
		{
			// killough 11/98: allocate enough the first time
			maxstrlen = strlen(holdstring) + strlen(inbuffer);
			deh_log("* increased buffer from to %ld for buffer size %d\n",
				(long)maxstrlen, (int)strlen(inbuffer));
			holdstring = static_cast<char*>(Z_Realloc(holdstring, maxstrlen * sizeof(*holdstring)));
		}
		// concatenate the whole buffer if continuation or the value iffirst
		strcat(holdstring, ptr_lstrip(((*holdstring) ? inbuffer : strval)));
		rstrip(holdstring);
		// delete any trailing blanks past the backslash
		// note that blanks before the backslash will be concatenated
		// but ones at the beginning of the next line will not, allowing
		// indentation in the file to read well without affecting the
		// string itself.
		if(holdstring[strlen(holdstring) - 1] == '\\')
		{
			holdstring[strlen(holdstring) - 1] = '\0';
			continue; // ready to concatenate
		}
		if(*holdstring) // didn't have a backslash, trap above would catch that
		{
			// go process the current string
			found = deh_procStringSub(key, nullptr, holdstring); // supply keyand not search string

			if(!found)
				deh_log("Invalid string key '%s', substitution skipped.\n", key);

			*holdstring = '\0'; // empty string for the next one
		}
	}
}

// ====================================================================
// deh_procStringSub
// Purpose: Common string parsing and handling routine for DEH and BEX
// Args:    key       -- place to put the mnemonic for the string if found
//          lookfor   -- original value string to look for
//          newstring -- string to put in its place if found
// Returns: dboolean: True if string found, false if not
//
// DEH replacements are never freed: pointers to them are kept (in messages, in tables) for the whole run.
static std::deque<std::string> deh_replacements;

// A copy of a DEH replacement, with each "\n" in it turned into a newline.
[[nodiscard]]
static const char* deh_storeReplacement(const char* newstring)
{
	std::string& stored = deh_replacements.emplace_back();
	for(const char* s = newstring; *s; ++s)
	{
		if(*s == '\\' && (s[1] == 'n' || s[1] == 'N')) // found one
		{
			++s; // skip one extra for second character
			stored += '\n';
		}
		else
		{
			stored += *s;
		}
	}
	return stored.c_str();
}

extern "C" dboolean deh_procStringSub(char* key, char* lookfor, char* newstring)
{
	auto replace = [&](const char*& target, const char* name)
	{
		target = deh_storeReplacement(newstring);

		if(key)
			deh_log("Assigned key %s => '%s'\n", key, newstring);

		if(!key)
			deh_log("Assigned '%.12s%s' to'%.12s%s' at key %s\n",
				lookfor, (strlen(lookfor) > 12) ? "..." : "",
				newstring, (strlen(newstring) > 12) ? "..." : "",
				name);

		if(!key) // must have passed an old style string so showBEX
			deh_log("*BEX FORMAT:\n%s = %s\n*END BEX\n",
				name, dehReformatStr(newstring));
	};

	// The first match wins; the static_asserts after deh_strlookup guarantee that the order does not matter.
	for(const GameTextId id : GameText::Keys())
	{
		const char* const name = DehNames[id];
		if(*name == '\0')
			continue; // DEH cannot replace this one

		if(lookfor ? !stricmp(English[id], lookfor) : !stricmp(name, key))
		{
			replace(current_game_text[id], name);
			return true;
		}
	}

	for(const deh_strs& row : deh_strlookup)
	{
		if(lookfor ? !stricmp(row.orig, lookfor) : !stricmp(row.lookup, key))
		{
			replace(*row.ppstr, row.lookup);
			return true;
		}
	}

	deh_log("Could not find '%.12s'\n", key ? key : lookfor);
	return false;
}

//========================================================================
// haleyjd 9/22/99
//
// deh_procHelperThing
//
// Allows handy substitution of any thing for helper dogs.  DEH patches
// are being made frequently for this purpose and it requires a complete
// rewiring of the DOG thing.  I feel this is a waste of effort, and so
// have added this new [HELPER] BEX block

static void deh_procHelperThing(DEHFILE* fpin, char* line)
{
	char key[DEH_MAXKEYLEN];
	char inbuffer[DEH_BUFFERMAX];
	uint64_t value; // All deh values are ints or longs

	strncpy(inbuffer, line, DEH_BUFFERMAX - 1);
	while(!dehfeof(fpin) && *inbuffer && (*inbuffer != ' '))
	{
		if(!dehfgets(inbuffer, sizeof(inbuffer), fpin)) break;
		lfstrip(inbuffer);
		if(!*inbuffer) break;
		if(!deh_GetData(inbuffer, key, &value, nullptr)) // returns TRUE if ok
		{
			deh_log("Bad data pair in '%s'\n", inbuffer);
			continue;
		}
		// Otherwise it's ok
		deh_log("Processing Helper Thing item '%s'\nvalue is %i", key, (int)value);
		if(!strncasecmp(key, "type", 4))
			HelperThing = dsda_TranslateDehMobjIndex((int)value);
	}
}

//
// deh_procBexSprites
//
// Supports sprite name substitutions without requiring use
// of the DeHackEd Text block
//
static void deh_procBexSprites(DEHFILE* fpin, char* line)
{
	char key[DEH_MAXKEYLEN];
	char inbuffer[DEH_BUFFERMAX];
	uint64_t value; // All deh values are ints or longs
	char* strval;   // holds the string value of the line
	char candidate[5];
	int match;

	deh_log("Processing sprite name substitution\n");

	strncpy(inbuffer, line, DEH_BUFFERMAX - 1);

	while(!dehfeof(fpin) && *inbuffer && (*inbuffer != ' '))
	{
		if(!dehfgets(inbuffer, sizeof(inbuffer), fpin))
			break;
		if(*inbuffer == '#')
			continue; // skip comment lines
		lfstrip(inbuffer);
		if(!*inbuffer)
			break;                                       // killough 11/98
		if(!deh_GetData(inbuffer, key, &value, &strval)) // returns TRUE if ok
		{
			deh_log("Bad data pair in '%s'\n", inbuffer);
			continue;
		}
		// do it
		memset(candidate, 0, sizeof(candidate));
		strncpy(candidate, ptr_lstrip(strval), 4);
		if(strlen(candidate) != 4)
		{
			deh_log("Bad length for sprite name '%s'\n", candidate);
			continue;
		}

		match = dsda_GetOriginalSpriteIndex(key);
		if(match >= 0)
		{
			deh_log("Substituting '%s' for sprite '%s'\n", candidate, key);
			sprnames[match] = Z_Strdup(candidate);
		}
	}
}

// ditto for sound names
static void deh_procBexSounds(DEHFILE* fpin, char* line)
{
	char key[DEH_MAXKEYLEN];
	char inbuffer[DEH_BUFFERMAX];
	uint64_t value; // All deh values are ints or longs
	char* strval;   // holds the string value of the line
	char candidate[7];
	int match;
	size_t len;

	deh_log("Processing sound name substitution\n");

	strncpy(inbuffer, line, DEH_BUFFERMAX - 1);

	while(!dehfeof(fpin) && *inbuffer && (*inbuffer != ' '))
	{
		if(!dehfgets(inbuffer, sizeof(inbuffer), fpin))
			break;
		if(*inbuffer == '#')
			continue; // skip comment lines
		lfstrip(inbuffer);
		if(!*inbuffer)
			break;                                       // killough 11/98
		if(!deh_GetData(inbuffer, key, &value, &strval)) // returns TRUE if ok
		{
			deh_log("Bad data pair in '%s'\n", inbuffer);
			continue;
		}
		// do it
		memset(candidate, 0, 7);
		strncpy(candidate, ptr_lstrip(strval), 6);
		len = strlen(candidate);
		if(len < 1 || len > 6)
		{
			deh_log("Bad length for sound name '%s'\n", candidate);
			continue;
		}

		match = dsda_GetOriginalSFXIndex(key);
		if(match >= 0)
		{
			deh_log("Substituting '%s' for sound '%s'\n", candidate, key);
			dsda_GetDehSFX(match)->name = deh_sfx_name(candidate);
		}
	}
}

// ditto for music names
static void deh_procBexMusic(DEHFILE* fpin, char* line)
{
	char key[DEH_MAXKEYLEN];
	char inbuffer[DEH_BUFFERMAX];
	uint64_t value; // All deh values are ints or longs
	char* strval;   // holds the string value of the line
	char candidate[7];
	int match;
	size_t len;

	deh_log("Processing music name substitution\n");

	strncpy(inbuffer, line, DEH_BUFFERMAX - 1);

	while(!dehfeof(fpin) && *inbuffer && (*inbuffer != ' '))
	{
		if(!dehfgets(inbuffer, sizeof(inbuffer), fpin))
			break;
		if(*inbuffer == '#')
			continue; // skip comment lines
		lfstrip(inbuffer);
		if(!*inbuffer)
			break;                                       // killough 11/98
		if(!deh_GetData(inbuffer, key, &value, &strval)) // returns TRUE if ok
		{
			deh_log("Bad data pair in '%s'\n", inbuffer);
			continue;
		}
		// do it
		memset(candidate, 0, 7);
		strncpy(candidate, ptr_lstrip(strval), 6);
		len = strlen(candidate);
		if(len < 1 || len > 6)
		{
			deh_log("Bad length for music name '%s'\n", candidate);
			continue;
		}

		match = dsda_GetOriginalMusicIndex(key);
		if(match >= 0)
		{
			deh_log("Substituting '%s' for music '%s'\n", candidate, key);
			S_music[match].name = Z_Strdup(candidate);
		}
	}
}

// ====================================================================
// General utility function(s)
// ====================================================================

// ====================================================================
// dehReformatStr
// Purpose: Convert a string into a continuous string with embedded
//          linefeeds for "\n" sequences in the source string
// Args:    string -- the string to convert
// Returns: the converted string (converted in a static buffer)
//
extern "C" char* dehReformatStr(char* string)
{
	static char buff[DEH_BUFFERMAX]; // only processing the changed string,
	//  don't need double buffer
	char *s, *t;

	s = string; // source
	t = buff;   // target
	// let's play...

	while(*s)
	{
		if(*s == '\n')
			++s, *t++ = '\\', *t++ = 'n', *t++ = '\\', *t++ = '\n';
		else
			*t++ = *s++;
	}
	*t = '\0';
	return buff;
}

// ====================================================================
// lfstrip
// Purpose: Strips CR/LF off the end of a string
// Args:    s -- the string to work on
// Returns: void -- the string is modified in place
//
// killough 10/98: only strip at end of line, not entire string

void lfstrip(char* s) // strip the \r and/or \n off of a line
{
	char* p = s + strlen(s);
	while(p > s && (*--p == '\r' || *p == '\n'))
		*p = 0;
}

// ====================================================================
// rstrip
// Purpose: Strips trailing blanks off a string
// Args:    s -- the string to work on
// Returns: void -- the string is modified in place
//
void rstrip(char* s) // strip trailing whitespace
{
	char* p = s + strlen(s);      // killough 4/4/98: same here
	while(p > s && isspace(*--p)) // break on first non-whitespace
		*p = '\0';
}

// ====================================================================
// ptr_lstrip
// Purpose: Points past leading whitespace in a string
// Args:    s -- the string to work on
// Returns: char * pointing to the first nonblank character in the
//          string.  The original string is not changed.
//
char* ptr_lstrip(char* p) // point past leading whitespace
{
	while(isspace(*p))
		p++;
	return p;
}

// ====================================================================
// deh_GetData
// Purpose: Get a key and data pair from a passed string
// Args:    s -- the string to be examined
//          k -- a place to put the key
//          l -- pointer to a long integer to store the number
//          strval -- a pointer to the place in s where the number
//                    value comes from.  Pass NULL to not use this.
// Notes:   Expects a key phrase, optional space, equal sign,
//          optional space and a value, mostly an int but treated
//          as a long just in case.  The passed pointer to hold
//          the key must be DEH_MAXKEYLEN in size.

extern "C" dboolean deh_GetData(char* s, char* k, uint64_t* l, char** strval)
{
	char* t;                    // current char
	int val;                    // to hold value of pair
	char buffer[DEH_MAXKEYLEN]; // to hold key in progress
	// e6y: Correction of wrong processing of Bits parameter if its value is equal to zero
	// No more desync on HACX demos.
	dboolean okrc = 1;          // assume good unless we have problems
	int i;                      // iterator

	*buffer = '\0';
	val = 0; // defaults in case not otherwise set
	for(i = 0, t = s; *t && i < DEH_MAXKEYLEN; t++, i++)
	{
		if(*t == '=') break;
		buffer[i] = *t; // copy it
	}
	buffer[--i] = '\0'; // terminate the key before the '='
	if(!*t)             // end of string with no equal sign
	{
		okrc = FALSE;
	}
	else
	{
		if(!*++t)
		{
			val = 0; // in case "thiskey =" with no value
			okrc = FALSE;
		}
		// we've incremented t
		// e6y: Correction of wrong processing of Bits parameter if its value is equal to zero
		// No more desync on HACX demos.
		// Old code: e6y val = strtol(t,NULL,0);  // killough 8/9/98: allow hex or octal input
		if(!M_StrToInt(t, &val))
		{
			val = 0;
			okrc = 2;
		}
	}

	// go put the results in the passed pointers
	*l = val; // may be a faked zero

	// if spaces between key and equal sign, strip them
	strcpy(k, ptr_lstrip(buffer)); // could be a zero-length string

	if(strval != nullptr) // pass NULL if you don't want this back
		*strval = t;   // pointer, has to be somewhere in s,
	// even if pointing at the zero byte.

	return (okrc);
}

static deh_bexptr null_bexptr = {nullptr, "(nullptr)"};

void PostProcessDeh()
{
	int i, j;
	const deh_bexptr* bexptr_match;

	// sanity-check bfgcells and bfg ammopershot
	if(
		bfgcells_modified &&
		(weaponinfo[std::to_underlying(WeaponType::Bfg)].intflags & WeaponIntFlag::EnableAps) != WeaponIntFlag{} &&
		bfgcells != weaponinfo[std::to_underlying(WeaponType::Bfg)].ammopershot
	)
		Log::Fatal("Mismatch between bfgcells and bfg ammo per shot modifications! Check your dehacked.");

	if(processed_dehacked)
	{
		extern byte* defined_codeptr_args;

		for(i = 0; i < num_states; i++)
		{
			bexptr_match = &null_bexptr;

			for(j = 0; deh_bexptrs[j].cptr != nullptr; ++j)
				if(states[i].action == deh_bexptrs[j].cptr)
				{
					bexptr_match = &deh_bexptrs[j];
					break;
				}

			// ensure states don't use more mbf21 args than their
			// action pointer expects, for future-proofing's sake
			for(j = MAXSTATEARGS - 1; j >= bexptr_match->argcount; j--)
				if(states[i].args[j] != 0)
					Log::Fatal("Action {} on state {} expects no more than {} nonzero args ({} found). Check your dehacked.",
						bexptr_match->lookup, i, bexptr_match->argcount, j + 1);

			// replace unset fields with default values
			for(; j >= 0; j--)
				if(!(defined_codeptr_args[i] & (1 << j)))
					states[i].args[j] = bexptr_match->default_args[j];

			// State arguments that refer to thing indices need to be translated
			if(bexptr_match->ti_flags != ThingIndexArg{})
			{
				const ThingIndexArg ti_flags = bexptr_match->ti_flags;

				if((ti_flags & ThingIndexArg::Misc1) != ThingIndexArg{})
					states[i].misc1 = dsda_TranslateDehMobjIndex(states[i].misc1);

				if((ti_flags & ThingIndexArg::Misc2) != ThingIndexArg{})
					states[i].misc2 = dsda_TranslateDehMobjIndex(states[i].misc2);

				for(int32_t args_i = 0; args_i < MAXSTATEARGS; ++args_i)
					if((ti_flags & ThingIndexArgOf(args_i)) != ThingIndexArg{})
						states[i].args[args_i] = dsda_TranslateDehMobjIndex(states[i].args[args_i]);
			}

			// Flags specifications aren't cross-port consistent -> must translate / mask bits
			if(bexptr_match->cptr == reinterpret_cast<actionf_t>(A_AddFlags) || bexptr_match->cptr == reinterpret_cast<actionf_t>(A_RemoveFlags))
			{
				states[i].args[0] = deh_translate_bits(states[i].args[0], deh_mobjflags_standard);
				states[i].args[1] = deh_translate_bits(states[i].args[1], deh_mobjflags_mbf21);
			}
			else if(bexptr_match->cptr == reinterpret_cast<actionf_t>(A_JumpIfFlagsSet))
			{
				states[i].args[1] = deh_translate_bits(states[i].args[1], deh_mobjflags_standard);
				states[i].args[2] = deh_translate_bits(states[i].args[2], deh_mobjflags_mbf21);
			}
		}
	}

	dsda_FreeDehStates();
	dsda_FreeDehSprites();
	dsda_FreeDehSFX();
	dsda_FreeDehMusic();
	dsda_FreeDehMobjInfo();
}

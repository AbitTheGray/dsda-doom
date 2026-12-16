// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *  Intermission screens.
 */

#include <cstdint>
#include <type_traits>
#include <utility>

#include "doomstat.hpp"
#include "m_random.hpp"
#include "w_wad.hpp"
#include "f_finale.hpp"
#include "g_game.hpp"
#include "r_main.hpp"
#include "v_video.hpp"
#include "wi_stuff.hpp"
#include "s_sound.hpp"
#include "sounds.hpp"
#include "lprintf.hpp"  // jff 08/03/98 - declaration of lprintf
#include "r_draw.hpp"
#include "hu_stuff.hpp"
#include "d_deh.hpp"

#include "dsda/exhud.hpp"
#include "dsda/font.hpp"
#include "dsda/mapinfo.hpp"

#include "heretic/in_lude.hpp"
#include "hexen/in_lude.hpp"

//
// Data needed to add patches to full screen intermission pics.
// Patches are statistics messages, and animations.
// Loads of by-pixel layout and placement, offsets etc.
//

//
// Different vetween registered DOOM (1994) and
//  Ultimate DOOM - Final edition (retail, 1995?).
// This is supposedly ignored for commercial
//  release (aka DOOM II), which had 34 maps
//  in one episode. So there.
static constexpr int32_t NumEpisodes = 4;
static constexpr int32_t NumMaps = 9;


// GLOBAL LOCATIONS
static constexpr int32_t TitleY = 2;
static constexpr int32_t SpacingY = 33;

// SINGLE-PLAYER STUFF
static constexpr int32_t SingleStatsX = 50;
static constexpr int32_t SingleStatsY = 50;

static constexpr int32_t SingleTimeX = 8;
// proff/nicolas 09/20/98 -- changed for hi-res
static constexpr int32_t SingleTimeY = 160;


// NET GAME STUFF
static constexpr int32_t NetgameStatsY = 50;

static constexpr int32_t NetgameSpacingX = 64;


// Used to display the frags matrix at endgame
// DEATHMATCH STUFF
static constexpr int32_t DeathmatchMatrixX = 42;
static constexpr int32_t DeathmatchMatrixY = 68;

static constexpr int32_t DeathmatchSpacingX = 40;

static constexpr int32_t DeathmatchTotalsX = 269;

static constexpr int32_t DeathmatchKillersX = 10;
static constexpr int32_t DeathmatchKillersY = 100;
static constexpr int32_t DeathmatchVictimsX = 5;
static constexpr int32_t DeathmatchVictimsY = 50;


// These animation variables, structures, etc. are used for the
// DOOM/Ultimate DOOM intermission screen animations.  This is
// totally different from any sprite or texture/flat animations
enum struct IntermissionAnimationType : int32_t
{
	Always, // determined by patch entry
	Random, // occasional
	Level   // continuous
};

typedef struct
{
	int x; // x/y coordinate pair structure
	int y;
} point_t;


//
// Animation.
//
typedef struct
{
	IntermissionAnimationType type;

	// period in tics between animations
	int period;

	// number of animation frames
	int nanims;

	// location of animation
	point_t loc;

	// ALWAYS: n/a,
	// RANDOM: period deviation (<256),
	// LEVEL: level
	int data1;

	// ALWAYS: n/a,
	// RANDOM: random base period,
	// LEVEL: n/a
	int data2;

	/* actual graphics for frames of animations
	* cphipps - const
	*/
	patchnum_t p[3];

	// following must be initialized to zero before use!

	// next value of bcnt (used in conjunction with period)
	int nexttic;

	// last drawn animation frame
	int lastdrawn;

	// next frame number to animate
	int ctr;

	// used by RANDOM and LEVEL when animating
	int state;
} wi_anim_t;


static point_t lnodes[NumEpisodes][NumMaps] =
{
	// Episode 0 World Map
	{
		{185, 164}, // location of level 0 (CJ)
		{148, 143}, // location of level 1 (CJ)
		{69, 122},  // location of level 2 (CJ)
		{209, 102}, // location of level 3 (CJ)
		{116, 89},  // location of level 4 (CJ)
		{166, 55},  // location of level 5 (CJ)
		{71, 56},   // location of level 6 (CJ)
		{135, 29},  // location of level 7 (CJ)
		{71, 24}    // location of level 8 (CJ)
	},

	// Episode 1 World Map should go here
	{
		{254, 25},  // location of level 0 (CJ)
		{97, 50},   // location of level 1 (CJ)
		{188, 64},  // location of level 2 (CJ)
		{128, 78},  // location of level 3 (CJ)
		{214, 92},  // location of level 4 (CJ)
		{133, 130}, // location of level 5 (CJ)
		{208, 136}, // location of level 6 (CJ)
		{148, 140}, // location of level 7 (CJ)
		{235, 158}  // location of level 8 (CJ)
	},

	// Episode 2 World Map should go here
	{
		{156, 168}, // location of level 0 (CJ)
		{48, 154},  // location of level 1 (CJ)
		{174, 95},  // location of level 2 (CJ)
		{265, 75},  // location of level 3 (CJ)
		{130, 48},  // location of level 4 (CJ)
		{279, 23},  // location of level 5 (CJ)
		{198, 48},  // location of level 6 (CJ)
		{140, 25},  // location of level 7 (CJ)
		{281, 136}  // location of level 8 (CJ)
	}
};


//
// Animation locations for episode 0 (1).
// Using patches saves a lot of space,
//  as they replace 320x200 full screen frames.
//
static wi_anim_t epsd0animinfo[] =
{
	{IntermissionAnimationType::Always, TicRate / 3, 3, {224, 104}},
	{IntermissionAnimationType::Always, TicRate / 3, 3, {184, 160}},
	{IntermissionAnimationType::Always, TicRate / 3, 3, {112, 136}},
	{IntermissionAnimationType::Always, TicRate / 3, 3, {72, 112}},
	{IntermissionAnimationType::Always, TicRate / 3, 3, {88, 96}},
	{IntermissionAnimationType::Always, TicRate / 3, 3, {64, 48}},
	{IntermissionAnimationType::Always, TicRate / 3, 3, {192, 40}},
	{IntermissionAnimationType::Always, TicRate / 3, 3, {136, 16}},
	{IntermissionAnimationType::Always, TicRate / 3, 3, {80, 16}},
	{IntermissionAnimationType::Always, TicRate / 3, 3, {64, 24}}
};

static wi_anim_t epsd1animinfo[] =
{
	{IntermissionAnimationType::Level, TicRate / 3, 1, {128, 136}, 1},
	{IntermissionAnimationType::Level, TicRate / 3, 1, {128, 136}, 2},
	{IntermissionAnimationType::Level, TicRate / 3, 1, {128, 136}, 3},
	{IntermissionAnimationType::Level, TicRate / 3, 1, {128, 136}, 4},
	{IntermissionAnimationType::Level, TicRate / 3, 1, {128, 136}, 5},
	{IntermissionAnimationType::Level, TicRate / 3, 1, {128, 136}, 6},
	{IntermissionAnimationType::Level, TicRate / 3, 1, {128, 136}, 7},
	{IntermissionAnimationType::Level, TicRate / 3, 3, {192, 144}, 8},
	{IntermissionAnimationType::Level, TicRate / 3, 1, {128, 136}, 8}
};

static wi_anim_t epsd2animinfo[] =
{
	{IntermissionAnimationType::Always, TicRate / 3, 3, {104, 168}},
	{IntermissionAnimationType::Always, TicRate / 3, 3, {40, 136}},
	{IntermissionAnimationType::Always, TicRate / 3, 3, {160, 96}},
	{IntermissionAnimationType::Always, TicRate / 3, 3, {104, 80}},
	{IntermissionAnimationType::Always, TicRate / 3, 3, {120, 32}},
	{IntermissionAnimationType::Always, TicRate / 4, 3, {40, 0}}
};

static int NUMANIMS[NumEpisodes] =
{
	sizeof(epsd0animinfo) / sizeof(wi_anim_t),
	sizeof(epsd1animinfo) / sizeof(wi_anim_t),
	sizeof(epsd2animinfo) / sizeof(wi_anim_t)
};

static wi_anim_t* anims[NumEpisodes] =
{
	epsd0animinfo,
	epsd1animinfo,
	epsd2animinfo
};


//
// GENERAL DATA
//

//
// Locally used stuff.
//
static constexpr int32_t FrameBuffer = 0;


// The stages of the three stats screens.
// Even values count something up, odd values are the pause before the next stage.
// The numbers are the ones the code has always stepped through (`Next...` adds to them), so keep them.

// Single-player stats (WI_updateStats).
enum struct SingleStatsState : int32_t
{
	StartPause = 1,
	Kills = 2,
	KillsPause = 3,
	Items = 4,
	ItemsPause = 5,
	Secrets = 6,
	SecretsPause = 7,
	Time = 8,
	TimePause = 9,
	Done = 10,
};

// Co-op stats (WI_updateNetgameStats); frags are counted only when `dofrags` is set.
enum struct NetgameStatsState : int32_t
{
	StartPause = 1,
	Kills = 2,
	KillsPause = 3,
	Items = 4,
	ItemsPause = 5,
	Secrets = 6,
	SecretsPause = 7,
	Frags = 8,
	FragsPause = 9,
	Done = 10,
};

// Deathmatch stats (WI_updateDeathmatchStats).
enum struct DeathmatchStatsState : int32_t
{
	StartPause = 1,
	Frags = 2,
	FragsPause = 3,
	Done = 4,
};

// Whether `state` is one of the pauses between stages.
template<typename T>
	requires std::is_enum_v<T>
[[nodiscard]]
static constexpr bool IsStatsPause(const T state)
{
	return (std::to_underlying(state) & 1) != 0;
}

// The stage after `state`.
template<typename T>
	requires std::is_enum_v<T>
[[nodiscard]]
static constexpr T NextStatsState(const T state)
{
	return static_cast<T>(std::to_underlying(state) + 1);
}

// in seconds
static constexpr int32_t ShowNextLocDelay = 4;


// used to accelerate or skip a stage
int acceleratestage; // killough 3/28/98: made global

// wbs->pnum
static int me;

// specifies current state
static WiState state;

// contains information passed into intermission
static wbstartstruct_t* wbs;

static wbplayerstruct_t* plrs; // wbs->plyr[]

// used for general timing
static int cnt;

// used for timing of background animation
static int bcnt;

static int cnt_time;
static int cnt_total_time;
static int cnt_par;
static int cnt_pause;

//
//  GRAPHICS
//

// You Are Here graphic
static const char* yah[3] = {"WIURH0", "WIURH1", nullptr};

// splat
static const char* splat[2] = {"WISPLAT", nullptr};

// %, : graphics
static const char percent[] = {"WIPCNT"};
static const char colon[] = {"WICOLON"};

// 0-9 graphic
static patchnum_t num[10];

// minus sign
static const char wiminus[] = {"WIMINUS"};

// "Finished!" graphics
static const char finished[] = {"WIF"};

// "Entering" graphic
static const char entering[] = {"WIENTER"};

// "secret"
static const char sp_secret[] = {"WISCRT2"};

// "Kills", "Scrt", "Items", "Frags"
static const char kills[] = {"WIOSTK"};
static const char secret[] = {"WIOSTS"};
static const char items[] = {"WIOSTI"};
static const char frags[] = {"WIFRGS"};

// Time sucks.
static const char time1[] = {"WITIME"};
static const char par[] = {"WIPAR"};
static const char sucks[] = {"WISUCKS"};

// "killers", "victims"
static const char killers[] = {"WIKILRS"};
static const char victims[] = {"WIVCTMS"};

// "Total", your face, your dead face
static const char total[] = {"WIMSTT"};
static const char star[] = {"STFST01"};
static const char bstar[] = {"STFDEAD0"};

// "red P[1..g_maxplayers]"
static const char facebackp[] = {"STPB0"};

const char *exitpic, *enterpic;

//
// CODE
//

static void WI_endDeathmatchStats();
static void WI_endNetgameStats();

/* ====================================================================
 * WI_levelNameLump
 * Purpore: Returns the name of the graphic lump containing the name of
 *          the given level.
 * Args:    Episode and level, and buffer (must by 9 chars) to write to
 * Returns: void
 */
static void WI_levelNameLump(int epis, int map, char* buf)
{
	if(gamemode == GameMode::Commercial)
	{
		snprintf(buf, 9, "CWILV%2.2d", map);
	}
	else
	{
		snprintf(buf, 9, "WILV%d%d", epis, map);
	}
}

static int WI_killPercent(int i)
{
	return wbs->maxkills
		? (plrs[i].skills * 100) / wbs->maxkills
		: MAX(1, plrs[i].skills) * 100;
}

static int WI_killLimit(int i)
{
	return wbs->maxkills
		? (plrs[i].skills * 100) / wbs->maxkills
		: (plrs[i].skills * 100);
}

static int WI_itemPercent(int i)
{
	return wbs->maxitems ? (plrs[i].sitems * 100) / wbs->maxitems : 100;
}

static int WI_itemLimit(int i)
{
	return wbs->maxitems
		? (plrs[i].sitems * 100) / wbs->maxitems
		: (plrs[i].sitems * 100);
}

static int WI_secretPercent(int i)
{
	return wbs->maxsecret ? (plrs[i].ssecret * 100) / wbs->maxsecret : 100;
}

static int WI_secretLimit(int i)
{
	return wbs->maxsecret
		? (plrs[i].ssecret * 100) / wbs->maxsecret
		: compatibility_level < CompLevel::Lxdoom1
		? 0
		: 100;
}

// ====================================================================
// WI_slamBackground
// Purpose: Put the full-screen background up prior to patches
// Args:    none
// Returns: void
//
static void WI_slamBackground()
{
	char name[9]; // limited to 8 characters

	if(state != WiState::StatCount && enterpic) strcpy(name, enterpic);
	else if(exitpic) strcpy(name, exitpic);
	else if(gamemode == GameMode::Commercial || wbs->epsd < 0 || (gamemode == GameMode::Retail && wbs->epsd >= 3))
		strcpy(name, "INTERPIC");
	else
		snprintf(name, sizeof(name), "WIMAP%d", wbs->epsd);

	// e6y: wide-res
	V_ClearBorder();

	// background
	V_DrawNamePatchFS(0, 0, FrameBuffer, name, ColorRange::Default, PatchTranslation::Stretch);
}

static constexpr int32_t SpaceWidth = 4;

static void WI_DrawString(int cx, int cy, const char* ch)
{
	int w;
	int c;
	const char* cc = ch;
	int width = 0;

	// center the text.
	while(*cc)
	{
		c = *cc++; // get next char
		c = toupper(c) - HU_FONTSTART;
		if(c < 0 || c > HU_FONTSIZE)
		{
			width += SpaceWidth; // space
			continue;
		}
		width += hud_font.font[c].width;
	}
	cx -= width / 2;
	if(cx < 0) cx = 0;


	while(*ch)
	{
		c = *ch++; // get next char
		c = toupper(c) - HU_FONTSTART;
		if(c < 0 || c > HU_FONTSIZE)
		{
			cx += SpaceWidth; // space
			continue;
		}
		w = hud_font.font[c].width;
		if(cx + w > 320)
			break;

		V_DrawNumPatch(cx, cy, 0, hud_font.font[c].lumpnum, ColorRange::Gray, PatchTranslation::Stretch | PatchTranslation::Trans);
		cx += w;
	}
}

// ====================================================================
// WI_drawLF
// Purpose: Draw the "Finished" level name before showing stats
// Args:    none
// Returns: void
//
const char* lf_levelname;
const char* lf_levelpic;
const char* lf_author;

static void WI_drawLF()
{
	int y = TitleY;
	char lname[9];

	dsda_PrepareFinished();

	if(lf_levelname)
	{
		// The level defines a new name but no texture for the name.
		WI_DrawString(160, y, lf_levelname);

		y += (5 * hud_font.height / 4);
	}
	else
	{
		// draw <LevelName>
		/* cph - get the graphic lump name and use it */
		if(lf_levelpic)
			strcpy(lname, lf_levelpic);
		else
			WI_levelNameLump(wbs->epsd, wbs->last, lname);

		if(!W_LumpNameExists(lname))
			return;

		// CPhipps - patch drawing updated
		V_DrawNamePatchFS((320 - V_NamePatchWidth(lname)) / 2, y,
			FrameBuffer, lname, ColorRange::Default, PatchTranslation::Stretch);

		y += (5 * V_NamePatchHeight(lname)) / 4;
	}

	if(lf_author)
	{
		WI_DrawString(160, y, lf_author);

		y += (5 * hud_font.height / 4);
	}

	// CPhipps - patch drawing updated
	// draw "Finished!"
	V_DrawNamePatch((320 - V_NamePatchWidth(finished))/2, y,
		FrameBuffer, finished, ColorRange::Default, PatchTranslation::Stretch);
}


// ====================================================================
// WI_drawEL
// Purpose: Draw introductory "Entering" and level name
// Args:    none
// Returns: void
//
const char* el_levelname;
const char* el_levelpic;
const char* el_author;

static void WI_drawEL()
{
	int y = TitleY;
	char lname[9];

	// draw "Entering"
	// CPhipps - patch drawing updated
	V_DrawNamePatch((320 - V_NamePatchWidth(entering)) / 2,
		y, FrameBuffer, entering, ColorRange::Default, PatchTranslation::Stretch);

	y += (5 * V_NamePatchHeight(entering)) / 4;

	dsda_PrepareEntering();

	if(el_levelname)
	{
		// The level defines a new name but no texture for the name.
		WI_DrawString(160, y, el_levelname);

		y += (5 * hud_font.height / 4);
	}
	else
	{
		/* cph - get the graphic lump name */
		if(el_levelpic)
			strcpy(lname, el_levelpic);
		else
			WI_levelNameLump(wbs->nextep, wbs->next, lname);

		if(!W_LumpNameExists(lname))
			return;

		// fullscreen cwilv graphic
		if(V_NamePatchHeight(lname) == 200)
			y = TitleY;

		// CPhipps - patch drawing updated
		// draw level
		V_DrawNamePatchFS((320 - V_NamePatchWidth(lname)) / 2, y, FrameBuffer,
			lname, ColorRange::Default, PatchTranslation::Stretch);

		y += (5 * V_NamePatchHeight(lname)) / 4;
	}

	if(el_author)
	{
		WI_DrawString(160, y, el_author);

		y += (5 * hud_font.height / 4);
	}
}

/* ====================================================================
 * WI_drawOnLnode
 * Purpose: Draw patches at a location based on episode/map
 * Args:    n   -- index to map# within episode
 *          c[] -- array of names of patches to be drawn
 * Returns: void
 */
static void
WI_drawOnLnode // draw stuff at a location by episode/map#
(int n,
	const char* const c[])
{
	int i;
	dboolean fits = false;

	i = 0;
	do
	{
		int left;
		int top;
		int right;
		int bottom;
		const rpatch_t* patch = R_PatchByName(c[i]);

		left = lnodes[wbs->epsd][n].x - patch->leftoffset;
		top = lnodes[wbs->epsd][n].y - patch->topoffset;
		right = left + patch->width;
		bottom = top + patch->height;

		if(left >= 0
			&& right < 320
			&& top >= 0
			&& bottom < 200)
		{
			fits = true;
		}
		else
		{
			i++;
		}
	}
	while(!fits && i != 2 && c[i]);

	if(fits && i < 2)
	{
		// CPhipps - patch drawing updated
		V_DrawNamePatch(lnodes[wbs->epsd][n].x, lnodes[wbs->epsd][n].y,
			FrameBuffer, c[i], ColorRange::Default, PatchTranslation::Stretch);
	}
	else
	{
		// DEBUG
		//jff 8/3/98 use logical output routine
		Log::Debug("Could not place patch on level {}\n", n + 1);
	}
}


// ====================================================================
// WI_initAnimatedBack
// Purpose: Initialize pointers and styles for background animation
// Args:    none
// Returns: void
//
static void WI_initAnimatedBack(int entering)
{
	int i;
	wi_anim_t* a;

	if(exitpic) return;
	if(enterpic && entering) return;

	if(gamemode == GameMode::Commercial) // no animation for DOOM2
		return;

	if(wbs->epsd < 0 || wbs->epsd > 2)
		return;


	for(i = 0; i < NUMANIMS[wbs->epsd]; i++)
	{
		a = &anims[wbs->epsd][i];

		// init variables
		// [crispy] Do not reset animation timers upon switching to "Entering" state
		// via WI_initShowNextLoc. Fixes notable blinking of Tower of Babel drawing
		// and the rest of animations from being restarted.
		if(!entering)
			a->ctr = -1;

		// specify the next time to draw it
		if(a->type == IntermissionAnimationType::Always)
			a->nexttic = bcnt + 1 + (M_Random() % a->period);
		else if(a->type == IntermissionAnimationType::Random)
			a->nexttic = bcnt + 1 + a->data2 + (M_Random() % a->data1);
		else if(a->type == IntermissionAnimationType::Level)
			a->nexttic = bcnt + 1;
	}
}


// ====================================================================
// WI_updateAnimatedBack
// Purpose: Figure out what animation we do on this iteration
// Args:    none
// Returns: void
//
static void WI_updateAnimatedBack()
{
	int i;
	wi_anim_t* a;

	if(exitpic) return;
	if(enterpic && state != WiState::StatCount) return;

	if(gamemode == GameMode::Commercial)
		return;

	if(wbs->epsd < 0 || wbs->epsd > 2)
		return;

	for(i = 0; i < NUMANIMS[wbs->epsd]; i++)
	{
		a = &anims[wbs->epsd][i];

		if(bcnt == a->nexttic)
		{
			switch(a->type)
			{
				case IntermissionAnimationType::Always:
					if(++a->ctr >= a->nanims) a->ctr = 0;
					a->nexttic = bcnt + a->period;
					break;

				case IntermissionAnimationType::Random:
					a->ctr++;
					if(a->ctr == a->nanims)
					{
						a->ctr = -1;
						a->nexttic = bcnt + a->data2 + (M_Random() % a->data1);
					}
					else
						a->nexttic = bcnt + a->period;
					break;

				case IntermissionAnimationType::Level:
					// gawd-awful hack for level anims
					if(!(state == WiState::StatCount && i == 7)
						&& wbs->next == a->data1)
					{
						a->ctr++;
						if(a->ctr == a->nanims) a->ctr--;
						a->nexttic = bcnt + a->period;
					}
					break;
			}
		}
	}
}


// ====================================================================
// WI_drawAnimatedBack
// Purpose: Actually do the animation (whew!)
// Args:    none
// Returns: void
//
static void WI_drawAnimatedBack()
{
	int i;
	wi_anim_t* a;

	if(exitpic) return;
	if(enterpic && state != WiState::StatCount) return;

	if(gamemode == GameMode::Commercial) //jff 4/25/98 Someone forgot commercial an enum
		return;

	if(wbs->epsd < 0 || wbs->epsd > 2)
		return;

	// [crispy] show Fortress of Mystery if it has been completed
	if(wbs->epsd == 1 && wbs->didsecret)
	{
		a = &anims[1][7];

		V_DrawNumPatch(a->loc.x, a->loc.y, FrameBuffer, a->p[2].lumpnum, ColorRange::Default, PatchTranslation::Stretch);
	}

	for(i = 0; i < NUMANIMS[wbs->epsd]; i++)
	{
		a = &anims[wbs->epsd][i];

		if(a->ctr >= 0)
			// CPhipps - patch drawing updated
			V_DrawNumPatch(a->loc.x, a->loc.y, FrameBuffer, a->p[a->ctr].lumpnum, ColorRange::Default, PatchTranslation::Stretch);
	}
}


// ====================================================================
// WI_drawNum
// Purpose: Draws a number.  If digits > 0, then use that many digits
//          minimum, otherwise only use as many as necessary
// Args:    x, y   -- location
//          n      -- the number to be drawn
//          digits -- number of digits minimum or zero
// Returns: new x position after drawing (note we are going to the left)
// CPhipps - static
static int WI_drawNum(int x, int y, int n, int digits)
{
	int fontwidth = num[0].width;
	int neg;
	int temp;

	if(digits < 0)
	{
		if(!n)
		{
			// make variable-length zeros 1 digit long
			digits = 1;
		}
		else
		{
			// figure out # of digits in #
			digits = 0;
			temp = n;

			while(temp)
			{
				temp /= 10;
				digits++;
			}
		}
	}

	neg = n < 0;
	if(neg)
		n = -n;

	// if non-number, do not draw it
	if(n == 1994)
		return 0;

	// draw the new number
	while(digits--)
	{
		x -= fontwidth;
		// CPhipps - patch drawing updated
		V_DrawNumPatch(x, y, FrameBuffer, num[ n % 10 ].lumpnum, ColorRange::Default, PatchTranslation::Stretch);
		n /= 10;
	}

	// draw a minus sign if necessary
	if(neg)
		// CPhipps - patch drawing updated
		V_DrawNamePatch(x-=8, y, FrameBuffer, wiminus, ColorRange::Default, PatchTranslation::Stretch);

	return x;
}


// ====================================================================
// WI_drawPercent
// Purpose: Draws a percentage, really just a call to WI_drawNum
//          after putting a percent sign out there
// Args:    x, y   -- location
//          p      -- the percentage value to be drawn, no negatives
// Returns: void
// CPhipps - static
static void WI_drawPercent(int x, int y, int p)
{
	if(p < 0)
		return;

	// CPhipps - patch drawing updated
	V_DrawNamePatch(x, y, FrameBuffer, percent, ColorRange::Default, PatchTranslation::Stretch);
	WI_drawNum(x, y, p, -1);
}


// ====================================================================
// WI_drawTime
// Purpose: Draws the level completion time or par time, or "Sucks"
//          if 1 hour or more
// Args:    x, y   -- location
//          t      -- the time value to be drawn
// Returns: void
//
// CPhipps - static
//         - largely rewritten to display hours and use slightly better algorithm

static void WI_drawTime(int x, int y, int t)
{
	int n;

	if(t < 0)
		return;

	if(t < 100 * 60 * 60)
		for(;;)
		{
			n = t % 60;
			t /= 60;
			x = WI_drawNum(x, y, n, (t || n > 9) ? 2 : 1) - V_NamePatchWidth(colon);

			// draw
			if(t)
				// CPhipps - patch drawing updated
				V_DrawNamePatch(x, y, FrameBuffer, colon, ColorRange::Default, PatchTranslation::Stretch);
			else break;
		}
	else // "sucks" (maybe should be "addicted", even I've never had a 100 hour game ;)
		V_DrawNamePatch(x - V_NamePatchWidth(sucks),
		y, FrameBuffer, sucks, ColorRange::Default, PatchTranslation::Stretch);
}


// ====================================================================
// WI_End
// Purpose: Unloads data structures (inverse of WI_Start)
// Args:    none
// Returns: void
//
void WI_End()
{
	if(heretic) return;

	if(deathmatch)
		WI_endDeathmatchStats();
	else if(netgame)
		WI_endNetgameStats();
	else
		WI_endNetgameStats(); // the single-player stats use the same buffers
}

// Doom II shows "Now entering" longer, outside demos and net games.
[[nodiscard]]
static bool LongerNowEntering()
{
	return allow_incompatibility && gamemode == GameMode::Commercial && !netgame;
}

static void WI_wait()
{
	if(LongerNowEntering() && !F_ShowCast())
		cnt = TicRate + 10;
	else
		cnt = 10;
}

// ====================================================================
// WI_initNoState
// Purpose: Clear state, ready for end of level activity
// Args:    none
// Returns: void
//
static void WI_initNoState()
{
	state = WiState::NoState;
	acceleratestage = 0;
	WI_wait();
}


// ====================================================================
// WI_drawTimeStats
// Purpose: Put the times on the screen
// Args:    time, total time, par time, in seconds
// Returns: void
//
// cph - pulled from WI_drawStats below

static void WI_drawTimeStats(int cnt_time, int cnt_total_time, int cnt_par)
{
	V_DrawNamePatch(SingleTimeX, SingleTimeY, FrameBuffer, time1, ColorRange::Default, PatchTranslation::Stretch);
	WI_drawTime(320 / 2 - SingleTimeX, SingleTimeY, cnt_time);

	V_DrawNamePatch(SingleTimeX, (SingleTimeY+200)/2, FrameBuffer, total, ColorRange::Default, PatchTranslation::Stretch);
	WI_drawTime(320 / 2 - SingleTimeX, (SingleTimeY + 200) / 2, cnt_total_time);

	// Ty 04/11/98: redid logic: should skip only if with pwad but
	// without deh patch
	// killough 2/22/98: skip drawing par times on pwads
	// Ty 03/17/98: unless pars changed with deh patch

	if(
		!(modifiedgame && !wbs->modified_partime)
		|| (gamemission == GameMission::PackNerve && allow_incompatibility)
	)
	{
		if(wbs->epsd < 4 || wbs->modified_partime)
		{
			int display_count;

			display_count =
				wbs->fake_partime && cnt_par >= 0 ? wbs->fake_partime / TicRate : cnt_par;

			V_DrawNamePatch(320/2 + SingleTimeX, SingleTimeY, FrameBuffer, par, ColorRange::Default, PatchTranslation::Stretch);
			WI_drawTime(320 - SingleTimeX, SingleTimeY, display_count);
		}
	}

	dsda_DrawExIntermission();
}

// ====================================================================
// WI_updateNoState
// Purpose: Cycle until end of level activity is done
// Args:    none
// Returns: void
//
static void WI_updateNoState()
{
	WI_updateAnimatedBack();

	if(!--cnt || (LongerNowEntering() && acceleratestage))
		G_WorldDone();
}

static dboolean snl_pointeron = false;


// ====================================================================
// WI_initShowNextLoc
// Purpose: Prepare to show the next level's location
// Args:    none
// Returns: void
//
static void WI_loadData();
static void WI_initShowNextLoc()
{
	ShowNextLocFlag behaviour;

	dsda_ShowNextLocBehaviour(&behaviour);

	if((behaviour & ShowNextLocFlag::Done) != ShowNextLocFlag{})
	{
		G_WorldDone();
		return;
	}

	if((behaviour & ShowNextLocFlag::Location) != ShowNextLocFlag{})
	{
		state = WiState::ShowNextLoc;
	}

	if((behaviour & ShowNextLocFlag::Episodal) != ShowNextLocFlag{})
	{
		// episode change possible
		if(wbs->epsd != wbs->nextep)
		{

			wbs->epsd = wbs->nextep;
			wbs->last = wbs->next - 1;
			WI_loadData();
		}
	}

	acceleratestage = 0;

	// e6y: That was pretty easy - only a HEX editor and luck
	// There is no more desync on ddt-tas.zip\e4tux231.lmp
	// --------- tasdoom.idb ---------
	// .text:00031194 loc_31194:      ; CODE XREF: WI_updateStats+3A9j
	// .text:00031194                 mov     ds:state, 1
	// .text:0003119E                 mov     ds:acceleratestage, 0
	// .text:000311A8                 mov     ds:cnt, 3Ch
	// nowhere no hide
	if(compatibility_level == CompLevel::Tasdoom)
		cnt = 60;
	else
		cnt = ShowNextLocDelay * TicRate;

	WI_initAnimatedBack(true);
}


// ====================================================================
// WI_updateShowNextLoc
// Purpose: Prepare to show the next level's location
// Args:    none
// Returns: void
//
static void WI_updateShowNextLoc()
{
	WI_updateAnimatedBack();

	if(!--cnt || acceleratestage)
		WI_initNoState();
	else
		snl_pointeron = (cnt & 31) < 20;
}


// ====================================================================
// WI_drawShowNextLoc
// Purpose: Show the next level's location on animated backgrounds
// Args:    none
// Returns: void
//
static void WI_drawShowNextLoc()
{
	int i;
	int last;

	if(dsda_SkipDrawShowNextLoc())
	{
		return;
	}

	WI_slamBackground();

	// draw animated background
	WI_drawAnimatedBack();

	// custom interpic.
	if(exitpic || (enterpic && state != WiState::StatCount))
	{
		WI_drawEL();
		return;
	}

	if(gamemode != GameMode::Commercial)
	{
		if(wbs->epsd < 0 || wbs->epsd > 2)
		{
			WI_drawEL(); // "Entering..." if not E1 or E2
			return;
		}

		last = (wbs->last == 8) ? wbs->next - 1 : wbs->last;

		// draw a splat on taken cities.
		for(i = 0; i <= last; i++)
			WI_drawOnLnode(i, splat);

		// splat the secret level?
		if(wbs->didsecret)
			WI_drawOnLnode(8, splat);

		// draw flashing ptr
		if(snl_pointeron)
			WI_drawOnLnode(wbs->next, yah);
	}

	if(gamemission == GameMission::PackNerve && allow_incompatibility && wbs->last == 7)
		return; // MAP08 end game

	// draws which level you are entering..
	if((gamemode != GameMode::Commercial) || (gamemap != 30)) // allows for MAP31 entering screen, if not MAP30
		WI_drawEL();
}

// ====================================================================
// WI_drawNoState
// Purpose: Draw the pointer and next location
// Args:    none
// Returns: void
//
static void WI_drawNoState()
{
	snl_pointeron = true;
	WI_drawShowNextLoc();
}

// ====================================================================
// WI_fragSum
// Purpose: Calculate frags for this player based on the current totals
//          of all the other players.  Subtract self-frags.
// Args:    playernum -- the player to be calculated
// Returns: the total frags for this player
//
static int WI_fragSum(int playernum)
{
	int i;
	int frags = 0;

	for(i = 0; i < g_maxplayers; i++)
	{
		if(playeringame[i]     // is this player playing?
			&& i != playernum) // and it's not the player we're calculating
		{
			frags += plrs[playernum].frags[i];
		}
	}


	// JDC hack - negative frags.
	frags -= plrs[playernum].frags[playernum];

	return frags;
}

static DeathmatchStatsState dm_state;
// CPhipps - short, dynamically allocated
static short int** dm_frags; // frags matrix
static short int* dm_totals; // totals by player

// ====================================================================
// WI_initDeathmatchStats
// Purpose: Set up to display DM stats at end of level.  Calculate
//          frags for all players.
// Args:    none
// Returns: void
//
static void WI_initDeathmatchStats()
{
	int i; // looping variables

	// CPhipps - allocate data structures needed
	dm_frags = static_cast<short int**>(Z_Calloc(g_maxplayers, sizeof(*dm_frags)));
	dm_totals = static_cast<short int*>(Z_Calloc(g_maxplayers, sizeof(*dm_totals)));

	state = WiState::StatCount; // We're doing stats
	acceleratestage = 0;
	dm_state = DeathmatchStatsState::StartPause; // count how many times we've done a complete stat

	cnt_pause = TicRate;

	for(i = 0; i < g_maxplayers; i++)
	{
		if(playeringame[i])
		{
			// CPhipps - allocate frags line
			dm_frags[i] = static_cast<short int*>(Z_Calloc(g_maxplayers, sizeof(**dm_frags))); // set all counts to zero

			dm_totals[i] = 0;
		}
	}
	WI_initAnimatedBack(false);
}

// ====================================================================
// CPhipps - WI_endDeathmatchStats
// Purpose: Deallocate dynamically allocated DM stats data
// Args:    none
// Returns: void
//

void WI_endDeathmatchStats()
{
	int i;
	for(i = 0; i < g_maxplayers; i++)
		Z_Free(dm_frags[i]);

	Z_Free(dm_frags);
	Z_Free(dm_totals);
}

// ====================================================================
// WI_updateDeathmatchStats
// Purpose: Advance Deathmatch stats screen animation.  Calculate
//          frags for all players.  Lots of noise and drama around
//          the presentation.
// Args:    none
// Returns: void
//
static void WI_updateDeathmatchStats()
{
	int i;
	int j;

	dboolean stillticking;

	WI_updateAnimatedBack();

	if(acceleratestage && dm_state != DeathmatchStatsState::Done) // still ticking
	{
		acceleratestage = 0;

		for(i = 0; i < g_maxplayers; i++)
		{
			if(playeringame[i])
			{
				for(j = 0; j < g_maxplayers; j++)
					if(playeringame[j])
						dm_frags[i][j] = plrs[i].frags[j];

				dm_totals[i] = WI_fragSum(i);
			}
		}

		S_StartOptionalSound(g_sfx_inttot, SfxId::Barexp, false);
		dm_state = DeathmatchStatsState::Done; // we're done with all 4 (or all we have to do)
	}


	if(dm_state == DeathmatchStatsState::Frags)
	{
		if(!(bcnt & 3))
			S_StartOptionalSound(g_sfx_inttic, SfxId::Pistol, false); // noise while counting

		stillticking = false;

		for(i = 0; i < g_maxplayers; i++)
		{
			if(playeringame[i])
			{
				for(j = 0; j < g_maxplayers; j++)
				{
					if(playeringame[j]
						&& dm_frags[i][j] != plrs[i].frags[j])
					{
						if(plrs[i].frags[j] < 0)
							dm_frags[i][j]--;
						else
							dm_frags[i][j]++;

						if(dm_frags[i][j] > 999) // Ty 03/17/98 3-digit frag count
							dm_frags[i][j] = 999;

						if(dm_frags[i][j] < -999)
							dm_frags[i][j] = -999;

						stillticking = true;
					}
				}
				dm_totals[i] = WI_fragSum(i);

				if(dm_totals[i] > 999)
					dm_totals[i] = 999;

				if(dm_totals[i] < -999)
					dm_totals[i] = -999; // Ty 03/17/98 end 3-digit frag count
			}
		}

		if(!stillticking)
		{
			S_StartOptionalSound(g_sfx_inttot, SfxId::Barexp, false);
			dm_state = DeathmatchStatsState::FragsPause;
		}
	}
	else if(dm_state == DeathmatchStatsState::Done)
	{
		if(acceleratestage)
		{
			S_StartOptionalSound(g_sfx_intdms, SfxId::Slop, false);

			if(gamemode == GameMode::Commercial)
				WI_initNoState();
			else
				WI_initShowNextLoc();
		}
	}
	else if(IsStatsPause(dm_state))
	{
		if(!--cnt_pause)
		{
			dm_state = NextStatsState(dm_state);
			cnt_pause = TicRate;
		}
	}
}


// ====================================================================
// WI_drawDeathmatchStats
// Purpose: Draw the stats on the screen in a matrix
// Args:    none
// Returns: void
//
// proff/nicolas 09/20/98 -- changed for hi-res
// CPhipps - patch drawing updated
static void WI_drawDeathmatchStats()
{
	int i;
	int j;
	int x;
	int y;
	int w;

	int halfface = V_NamePatchWidth(facebackp) / 2;

	WI_slamBackground();

	// draw animated background
	WI_drawAnimatedBack();
	WI_drawLF();

	// draw stat titles (top line)
	V_DrawNamePatch(DeathmatchTotalsX-V_NamePatchWidth(total)/2,
		DeathmatchMatrixY-SpacingY+10, FrameBuffer, total, ColorRange::Default, PatchTranslation::Stretch);

	V_DrawNamePatch(DeathmatchKillersX, DeathmatchKillersY, FrameBuffer, killers, ColorRange::Default, PatchTranslation::Stretch);
	V_DrawNamePatch(DeathmatchVictimsX, DeathmatchVictimsY, FrameBuffer, victims, ColorRange::Default, PatchTranslation::Stretch);

	// draw P?
	x = DeathmatchMatrixX + DeathmatchSpacingX;
	y = DeathmatchMatrixY;

	for(i = 0; i < g_maxplayers; i++)
	{
		if(playeringame[i])
		{
			//int trans = playernumtotrans[i];
			V_DrawNamePatch(x-halfface, DeathmatchMatrixY - SpacingY,
				FrameBuffer, facebackp, i ? static_cast<ColorRange>(std::to_underlying(ColorRange::Limit) + i) : ColorRange::Default,
				(i ? PatchTranslation::Stretch | PatchTranslation::Trans : PatchTranslation::Stretch));
			V_DrawNamePatch(DeathmatchMatrixX-halfface, y,
				FrameBuffer, facebackp, i ? static_cast<ColorRange>(std::to_underlying(ColorRange::Limit) + i) : ColorRange::Default,
				(i ? PatchTranslation::Stretch | PatchTranslation::Trans : PatchTranslation::Stretch));

			if(i == me)
			{
				V_DrawNamePatch(x-halfface, DeathmatchMatrixY - SpacingY,
					FrameBuffer, bstar, ColorRange::Default, PatchTranslation::Stretch);
				V_DrawNamePatch(DeathmatchMatrixX-halfface, y,
					FrameBuffer, star, ColorRange::Default, PatchTranslation::Stretch);
			}
		}
		x += DeathmatchSpacingX;
		y += SpacingY;
	}

	// draw stats
	y = DeathmatchMatrixY + 10;
	w = num[0].width;

	for(i = 0; i < g_maxplayers; i++)
	{
		x = DeathmatchMatrixX + DeathmatchSpacingX;

		if(playeringame[i])
		{
			for(j = 0; j < g_maxplayers; j++)
			{
				if(playeringame[j])
					WI_drawNum(x + w, y, dm_frags[i][j], 2);

				x += DeathmatchSpacingX;
			}
			WI_drawNum(DeathmatchTotalsX + w, y, dm_totals[i], 2);
		}
		y += SpacingY;
	}
}


//
// Note: The term "Netgame" means a coop game
//

static int* cnt_kills;
static int* cnt_items;
static int* cnt_secret;
static int* cnt_frags;
static int dofrags;

// The x of the net game stats' first column: past the face (`star`), and further right without a frags column.
[[nodiscard]]
static int32_t NetgameStatsX()
{
	return 32 + V_NamePatchWidth(star) / 2 + 32 * !dofrags;
}
static NetgameStatsState ng_state;

// ====================================================================
// CPhipps - WI_endNetgameStats
// Purpose: Clean up coop game stats
// Args:    none
// Returns: void
//
static void WI_endNetgameStats()
{
	Z_Free(cnt_frags);
	cnt_frags = nullptr;
	Z_Free(cnt_secret);
	cnt_secret = nullptr;
	Z_Free(cnt_items);
	cnt_items = nullptr;
	Z_Free(cnt_kills);
	cnt_kills = nullptr;
}

// ====================================================================
// WI_initNetgameStats
// Purpose: Prepare for coop game stats
// Args:    none
// Returns: void
//
static void WI_initNetgameStats()
{
	int i;

	state = WiState::StatCount;
	acceleratestage = 0;
	ng_state = NetgameStatsState::StartPause;

	cnt_pause = TicRate;

	// CPhipps - allocate these dynamically, blank with calloc
	cnt_kills = static_cast<int*>(Z_Calloc(g_maxplayers, sizeof(*cnt_kills)));
	cnt_items = static_cast<int*>(Z_Calloc(g_maxplayers, sizeof(*cnt_items)));
	cnt_secret = static_cast<int*>(Z_Calloc(g_maxplayers, sizeof(*cnt_secret)));
	cnt_frags = static_cast<int*>(Z_Calloc(g_maxplayers, sizeof(*cnt_frags)));

	for(i = 0; i < g_maxplayers; i++)
		if(playeringame[i])
			dofrags += WI_fragSum(i);

	dofrags = !!dofrags; // set to true or false - did we have frags?

	WI_initAnimatedBack(false);
}


// ====================================================================
// WI_updateNetgameStats
// Purpose: Calculate coop stats as we display them with noise and fury
// Args:    none
// Returns: void
// Comment: This stuff sure is complicated for what it does
//
static void WI_updateNetgameStats()
{
	int i;
	int fsum;

	dboolean stillticking;

	WI_updateAnimatedBack();

	if(acceleratestage && ng_state != NetgameStatsState::Done)
	{
		acceleratestage = 0;

		for(i = 0; i < g_maxplayers; i++)
		{
			if(!playeringame[i])
				continue;

			cnt_kills[i] = WI_killPercent(i);
			cnt_items[i] = WI_itemPercent(i);
			cnt_secret[i] = WI_secretPercent(i);

			if(dofrags)
				cnt_frags[i] = WI_fragSum(i); // we had frags
		}
		S_StartOptionalSound(g_sfx_inttot, SfxId::Barexp, false);
		ng_state = NetgameStatsState::Done;
	}

	if(ng_state == NetgameStatsState::Kills)
	{
		if(!(bcnt & 3))
			S_StartOptionalSound(g_sfx_inttic, SfxId::Pistol, false);

		stillticking = false;

		for(i = 0; i < g_maxplayers; i++)
		{
			if(!playeringame[i])
				continue;

			cnt_kills[i] += 2;

			if(cnt_kills[i] >= WI_killLimit(i))
				cnt_kills[i] = WI_killPercent(i);
			else
				stillticking = true; // still got stuff to tally
		}

		if(!stillticking)
		{
			S_StartOptionalSound(g_sfx_inttot, SfxId::Barexp, false);
			ng_state = NetgameStatsState::KillsPause;
		}
	}
	else if(ng_state == NetgameStatsState::Items)
	{
		if(!(bcnt & 3))
			S_StartOptionalSound(g_sfx_inttic, SfxId::Pistol, false);

		stillticking = false;

		for(i = 0; i < g_maxplayers; i++)
		{
			if(!playeringame[i])
				continue;

			cnt_items[i] += 2;
			if(cnt_items[i] >= WI_itemLimit(i))
				cnt_items[i] = WI_itemPercent(i);
			else
				stillticking = true;
		}

		if(!stillticking)
		{
			S_StartOptionalSound(g_sfx_inttot, SfxId::Barexp, false);
			ng_state = NetgameStatsState::ItemsPause;
		}
	}
	else if(ng_state == NetgameStatsState::Secrets)
	{
		if(!(bcnt & 3))
			S_StartOptionalSound(g_sfx_inttic, SfxId::Pistol, false);

		stillticking = false;

		for(i = 0; i < g_maxplayers; i++)
		{
			if(!playeringame[i])
				continue;

			cnt_secret[i] += 2;

			if(cnt_secret[i] >= WI_secretLimit(i))
				cnt_secret[i] = WI_secretPercent(i);
			else
				stillticking = true;
		}

		if(!stillticking)
		{
			S_StartOptionalSound(g_sfx_inttot, SfxId::Barexp, false);
			ng_state = dofrags ? NetgameStatsState::SecretsPause : NetgameStatsState::FragsPause; // without frags, skip their stage
		}
	}
	else if(ng_state == NetgameStatsState::Frags)
	{
		if(!(bcnt & 3))
			S_StartOptionalSound(g_sfx_inttic, SfxId::Pistol, false);

		stillticking = false;

		for(i = 0; i < g_maxplayers; i++)
		{
			if(!playeringame[i])
				continue;

			cnt_frags[i] += 1;

			if(cnt_frags[i] >= (fsum = WI_fragSum(i)))
				cnt_frags[i] = fsum;
			else
				stillticking = true;
		}

		if(!stillticking)
		{
			S_StartOptionalSound(g_sfx_intnet, SfxId::Pldeth, false);
			ng_state = NetgameStatsState::FragsPause;
		}
	}
	else if(ng_state == NetgameStatsState::Done)
	{
		if(acceleratestage)
		{
			S_StartOptionalSound(g_sfx_intnex, SfxId::Sgcock, false);
			if(gamemode == GameMode::Commercial)
				WI_initNoState();
			else
				WI_initShowNextLoc();
		}
	}
	else if(IsStatsPause(ng_state))
	{
		if(!--cnt_pause)
		{
			ng_state = NextStatsState(ng_state);
			cnt_pause = TicRate;
		}
	}
}


// ====================================================================
// WI_drawNetgameStats
// Purpose: Put the coop stats on the screen
// Args:    none
// Returns: void
//
// proff/nicolas 09/20/98 -- changed for hi-res
// CPhipps - patch drawing updated
static void WI_drawNetgameStats()
{
	int i;
	int x;
	int y;
	int pwidth = V_NamePatchWidth(percent);
	int fwidth = V_NamePatchWidth(facebackp);

	WI_slamBackground();

	// draw animated background
	WI_drawAnimatedBack();

	WI_drawLF();

	// draw stat titles (top line)
	V_DrawNamePatch(NetgameStatsX()+NetgameSpacingX-V_NamePatchWidth(kills),
		NetgameStatsY, FrameBuffer, kills, ColorRange::Default, PatchTranslation::Stretch);

	V_DrawNamePatch(NetgameStatsX()+2*NetgameSpacingX-V_NamePatchWidth(items),
		NetgameStatsY, FrameBuffer, items, ColorRange::Default, PatchTranslation::Stretch);

	V_DrawNamePatch(NetgameStatsX()+3*NetgameSpacingX-V_NamePatchWidth(secret),
		NetgameStatsY, FrameBuffer, secret, ColorRange::Default, PatchTranslation::Stretch);

	if(dofrags)
		V_DrawNamePatch(NetgameStatsX()+4*NetgameSpacingX-V_NamePatchWidth(frags),
		NetgameStatsY, FrameBuffer, frags, ColorRange::Default, PatchTranslation::Stretch);

	// draw stats
	y = NetgameStatsY + V_NamePatchHeight(kills);

	for(i = 0; i < g_maxplayers; i++)
	{
		//int trans = playernumtotrans[i];
		if(!playeringame[i])
			continue;

		x = NetgameStatsX();
		V_DrawNamePatch(x-fwidth, y, FrameBuffer, facebackp,
			i ? static_cast<ColorRange>(std::to_underlying(ColorRange::Limit) + i) : ColorRange::Default,
			(i ? PatchTranslation::Stretch | PatchTranslation::Trans : PatchTranslation::Stretch));

		if(i == me)
			V_DrawNamePatch(x-fwidth, y, FrameBuffer, star, ColorRange::Default, PatchTranslation::Stretch);

		x += NetgameSpacingX;
		if(cnt_kills)
			WI_drawPercent(x - pwidth, y + 10, cnt_kills[i]);
		x += NetgameSpacingX;
		if(cnt_items)
			WI_drawPercent(x - pwidth, y + 10, cnt_items[i]);
		x += NetgameSpacingX;
		if(cnt_secret)
			WI_drawPercent(x - pwidth, y + 10, cnt_secret[i]);
		x += NetgameSpacingX;

		if(dofrags && cnt_frags)
			WI_drawNum(x, y + 10, cnt_frags[i], -1);

		y += SpacingY;
	}

	if(y <= SingleTimeY)
		// cph - show times in coop on the entering screen
		WI_drawTimeStats(plrs[me].stime / TicRate, wbs->totaltimes / TicRate, wbs->partime / TicRate);
}

static SingleStatsState sp_state;

// ====================================================================
// WI_initStats
// Purpose: Get ready for single player stats
// Args:    none
// Returns: void
// Comment: Seems like we could do all these stats in a more generic
//          set of routines that weren't duplicated for dm, coop, sp
//
static void WI_initStats()
{
	state = WiState::StatCount;
	acceleratestage = 0;
	sp_state = SingleStatsState::StartPause;

	// CPhipps - allocate (awful code, I know, but saves changing it all) and initialise
	*(cnt_kills = static_cast<int*>(Z_Malloc(sizeof(*cnt_kills)))) =
		*(cnt_items = static_cast<int*>(Z_Malloc(sizeof(*cnt_items)))) =
		*(cnt_secret = static_cast<int*>(Z_Malloc(sizeof(*cnt_secret)))) = -1;
	cnt_time = cnt_par = cnt_total_time = -1;
	cnt_pause = TicRate;

	WI_initAnimatedBack(false);
}

// ====================================================================
// WI_updateStats
// Purpose: Calculate solo stats
// Args:    none
// Returns: void
//
static void WI_updateStats()
{
	//e6y
	static dboolean play_early_explosion = true;

	WI_updateAnimatedBack();

	if(acceleratestage && sp_state != SingleStatsState::Done)
	{
		acceleratestage = 0;
		cnt_kills[0] = WI_killPercent(me);
		cnt_items[0] = WI_itemPercent(me);
		cnt_secret[0] = WI_secretPercent(me);

		cnt_total_time = wbs->totaltimes / TicRate;
		cnt_time = plrs[me].stime / TicRate;
		cnt_par = wbs->partime / TicRate;
		S_StartOptionalSound(g_sfx_inttot, SfxId::Barexp, false);
		sp_state = SingleStatsState::Done;
	}

	if(sp_state == SingleStatsState::Kills)
	{
		cnt_kills[0] += 2;

		if(!(bcnt & 3))
			S_StartOptionalSound(g_sfx_inttic, SfxId::Pistol, false);

		if(cnt_kills[0] >= WI_killLimit(me))
		{
			cnt_kills[0] = WI_killPercent(me);
			S_StartOptionalSound(g_sfx_inttot, SfxId::Barexp, false);
			sp_state = SingleStatsState::KillsPause;
		}
	}
	else if(sp_state == SingleStatsState::Items)
	{
		cnt_items[0] += 2;

		if(!(bcnt & 3))
			S_StartOptionalSound(g_sfx_inttic, SfxId::Pistol, false);

		if(cnt_items[0] >= WI_itemLimit(me))
		{
			cnt_items[0] = WI_itemPercent(me);
			S_StartOptionalSound(g_sfx_inttot, SfxId::Barexp, false);
			sp_state = SingleStatsState::ItemsPause;
		}
	}
	else if(sp_state == SingleStatsState::Secrets)
	{
		cnt_secret[0] += 2;

		if(!(bcnt & 3))
			S_StartOptionalSound(g_sfx_inttic, SfxId::Pistol, false);

		if(cnt_secret[0] >= WI_secretLimit(me))
		{
			cnt_secret[0] = WI_secretPercent(me);
			S_StartOptionalSound(g_sfx_inttot, SfxId::Barexp, false);
			sp_state = SingleStatsState::SecretsPause;
		}
	}
	else if(sp_state == SingleStatsState::Time)
	{
		if(!(bcnt & 3) && play_early_explosion) //e6y: do not play count sound after explosion sound
			S_StartOptionalSound(g_sfx_inttic, SfxId::Pistol, false);

		cnt_time += 3;

		if(cnt_time >= plrs[me].stime / TicRate)
			cnt_time = plrs[me].stime / TicRate;

		cnt_total_time += 3;

		if(cnt_total_time >= wbs->totaltimes / TicRate)
			cnt_total_time = wbs->totaltimes / TicRate;

		cnt_par += 3;

		// e6y
		// if par time is hidden (if modifiedgame is true)
		// the game should play explosion sound immediately after
		// the counter will reach level time instead of par time
		if(modifiedgame && play_early_explosion)
		{
			if((cnt_time >= plrs[me].stime / TicRate) && (compatibility_level < CompLevel::Lxdoom1 || cnt_total_time >= wbs->totaltimes / TicRate))
			{
				// for ExM8 levels if the player won't have pressed <Use>
				if(compatibility_level < CompLevel::Lxdoom1)
					cnt_total_time = wbs->totaltimes / TicRate;

				S_StartOptionalSound(g_sfx_inttot, SfxId::Barexp, false);
				play_early_explosion = false; // do not play it twice or more
			}
		}

		if(cnt_par >= wbs->partime / TicRate)
		{
			cnt_par = wbs->partime / TicRate;

			if((cnt_time >= plrs[me].stime / TicRate) && (compatibility_level < CompLevel::Lxdoom1 || cnt_total_time >= wbs->totaltimes / TicRate))
			{
				//e6y: for ExM8 levels
				if(compatibility_level < CompLevel::Lxdoom1)
					cnt_total_time = wbs->totaltimes / TicRate;

				if(!modifiedgame) //e6y: do not play explosion sound if it was already played
					S_StartOptionalSound(g_sfx_inttot, SfxId::Barexp, false);
				sp_state = SingleStatsState::TimePause;
			}
		}
	}
	else if(sp_state == SingleStatsState::Done)
	{
		if(acceleratestage)
		{
			S_StartOptionalSound(g_sfx_intnex, SfxId::Sgcock, false);

			if(gamemode == GameMode::Commercial)
				WI_initNoState();
			else
				WI_initShowNextLoc();
		}
	}
	else if(IsStatsPause(sp_state))
	{
		play_early_explosion = true; //e6y
		if(!--cnt_pause)
		{
			sp_state = NextStatsState(sp_state);
			cnt_pause = TicRate;
		}
	}
}

// ====================================================================
// WI_drawStats
// Purpose: Put the solo stats on the screen
// Args:    none
// Returns: void
//
// proff/nicolas 09/20/98 -- changed for hi-res
// CPhipps - patch drawing updated
static void WI_drawStats()
{
	// line height
	int lh;

	lh = (3 * num[0].height) / 2;

	WI_slamBackground();

	// draw animated background
	WI_drawAnimatedBack();

	WI_drawLF();

	V_DrawNamePatch(SingleStatsX, SingleStatsY, FrameBuffer, kills, ColorRange::Default, PatchTranslation::Stretch);
	if(cnt_kills)
		WI_drawPercent(320 - SingleStatsX, SingleStatsY, cnt_kills[0]);

	V_DrawNamePatch(SingleStatsX, SingleStatsY+lh, FrameBuffer, items, ColorRange::Default, PatchTranslation::Stretch);
	if(cnt_items)
		WI_drawPercent(320 - SingleStatsX, SingleStatsY + lh, cnt_items[0]);

	V_DrawNamePatch(SingleStatsX, SingleStatsY+2*lh, FrameBuffer, sp_secret, ColorRange::Default, PatchTranslation::Stretch);
	if(cnt_secret)
		WI_drawPercent(320 - SingleStatsX, SingleStatsY + 2 * lh, cnt_secret[0]);

	WI_drawTimeStats(cnt_time, cnt_total_time, cnt_par);
}

// ====================================================================
// WI_checkForAccelerate
// Purpose: See if the player has hit either the attack or use key
//          or mouse button.  If so we set acceleratestage to 1 and
//          all those display routines above jump right to the end.
// Args:    none
// Returns: void
//
void WI_checkForAccelerate()
{
	int i;
	player_t* player;

	// check for button presses to skip delays
	for(i = 0, player = players; i < g_maxplayers; i++, player++)
	{
		if(playeringame[i])
		{
			if((player->cmd.buttons & ButtonCode::Attack) != ButtonCode{})
			{
				if(!player->attackdown)
					acceleratestage = 1;
				player->attackdown = true;
			}
			else
				player->attackdown = false;

			if((player->cmd.buttons & ButtonCode::Use) != ButtonCode{})
			{
				if(!player->usedown)
					acceleratestage = 1;
				player->usedown = true;
			}
			else
				player->usedown = false;
		}
	}
}

// ====================================================================
// WI_Ticker
// Purpose: Do various updates every gametic, for stats, animation,
//          checking that intermission music is running, etc.
// Args:    none
// Returns: void
//
void WI_Ticker()
{
	if(heretic) return IN_Ticker();
	if(hexen) return Hexen_IN_Ticker();

	// counter for general background animation
	bcnt++;

	if(bcnt == 1)
	{
		int mnum;
		int muslump;

		dsda_IntermissionMusic(&mnum, &muslump);

		if(muslump >= 0)
		{
			S_ChangeMusInfoMusic(muslump, true);
		}
		else
		{
			S_ChangeMusic(static_cast<MusicId>(mnum), true);
		}
	}

	WI_checkForAccelerate();

	switch(state)
	{
		case WiState::StatCount:
			if(deathmatch) WI_updateDeathmatchStats();
			else if(netgame) WI_updateNetgameStats();
			else WI_updateStats();
			break;

		case WiState::ShowNextLoc:
			WI_updateShowNextLoc();
			break;

		case WiState::NoState:
			WI_updateNoState();
			break;
	}
}

/* ====================================================================
 * WI_loadData
 * Purpose: Initialize intermission data such as background graphics,
 *          patches, map names, etc.
 * Args:    none
 * Returns: void
 *
 * CPhipps - modified for new wad lump handling.
 *         - no longer preload most graphics, other funcs can use
 *           them by name
 */

static void WI_loadData()
{
	int i;
	int j;
	char name[9]; // limited to 8 characters
	wi_anim_t* a;

	if(gamemode != GameMode::Commercial)
	{
		if(wbs->epsd < 3)
		{
			for(j = 0; j < NUMANIMS[wbs->epsd]; j++)
			{
				a = &anims[wbs->epsd][j];
				for(i = 0; i < a->nanims; i++)
				{
					// MONDO HACK!
					if(wbs->epsd != 1 || j != 8)
					{
						// animations
						snprintf(name, sizeof(name), "WIA%d%.2d%.2d", wbs->epsd, j, i);
						R_SetPatchNum(&a->p[i], name);
					}
					else
					{
						// HACK ALERT!
						if(gamemap == 8)
							a->p[i] = anims[1][6].p[i]; // if map is E2M8, use E2M7 data
						else
							a->p[i] = anims[1][4].p[i]; // E2M5 data (for E2M9)
					}
				}
			}
		}
	}

	for(i = 0; i < 10; i++)
	{
		// numbers 0-9
		snprintf(name, sizeof(name), "WINUM%d", i);
		R_SetPatchNum(&num[i], name);
	}
}


// ====================================================================
// WI_Drawer
// Purpose: Call the appropriate stats drawing routine depending on
//          what kind of game is being played (DM, coop, solo)
// Args:    none
// Returns: void
//
void WI_Drawer()
{
	if(heretic) return IN_Drawer();
	if(hexen) return Hexen_IN_Drawer();

	switch(state)
	{
		case WiState::StatCount:
			if(deathmatch)
				WI_drawDeathmatchStats();
			else if(netgame)
				WI_drawNetgameStats();
			else
				WI_drawStats();
			break;

		case WiState::ShowNextLoc:
			WI_drawShowNextLoc();
			break;

		case WiState::NoState:
			WI_drawNoState();
			break;
	}
}


// ====================================================================
// WI_initVariables
// Purpose: Initialize the intermission information structure
//          Note: wbstartstruct_t is defined in d_player.h
// Args:    wbstartstruct -- pointer to the structure with the data
// Returns: void
//
static void WI_initVariables(wbstartstruct_t* wbstartstruct)
{
	wbs = wbstartstruct;

#ifdef RANGECHECKING
	if(gamemode != std::to_underlying(GameMode::Commercial))
	{
		if(gamemode == std::to_underlying(GameMode::Retail))
			RNGCHECK(wbs->epsd, 0, 3);
		else
			RNGCHECK(wbs->epsd, 0, 2);
	}
	else
	{
		RNGCHECK(wbs->last, 0, 8);
		RNGCHECK(wbs->next, 0, 8);
	}
	RNGCHECK(wbs->pnum, 0, g_maxplayers);
	RNGCHECK(wbs->pnum, 0, g_maxplayers);
#endif

	acceleratestage = 0;
	cnt = bcnt = 0;
	me = wbs->pnum;
	plrs = wbs->plyr;

	if(gamemode != GameMode::Retail)
		if(wbs->epsd > 2)
			wbs->epsd -= 3;
}

// ====================================================================
// WI_Start
// Purpose: Call the various init routines
//          Note: wbstartstruct_t is defined in d_player.h
// Args:    wbstartstruct -- pointer to the structure with the
//          intermission data
// Returns: void
//
void WI_Start(wbstartstruct_t* wbstartstruct)
{
	exitpic = dsda_ExitPic();
	enterpic = dsda_EnterPic();

	if(heretic) return IN_Start(wbstartstruct);
	if(hexen) return Hexen_IN_Start(wbstartstruct);

	WI_initVariables(wbstartstruct);
	WI_loadData();

	if(deathmatch)
		WI_initDeathmatchStats();
	else if(netgame)
		WI_initNetgameStats();
	else
		WI_initStats();
}

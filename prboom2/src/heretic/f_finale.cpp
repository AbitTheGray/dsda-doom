// SPDX-License-Identifier: GPL-2.0-or-later

// F_finale.c

#include <utility>

#include "doomstat.hpp"
#include "../f_finale.hpp"
#include "w_wad.hpp"
#include "v_video.hpp"
#include "m_menu.hpp"
#include "s_sound.hpp"
#include "sounds.hpp"
#include "umapinfo.hpp"

#include "dsda/palette.hpp"
#include "dsda/mapinfo.hpp"

#include "heretic/def.hpp"
#include "heretic/dstrings.hpp"

#include "heretic/f_finale.hpp"

#define TEXTSPEED       3
#define TEXTWAIT        250
#define NEWTEXTWAIT     1000

// Stuff needed to advance forward
extern "C" void WI_checkForAccelerate();
extern "C" float Get_TextSpeed();
extern int acceleratestage;
extern int midstage;

extern int finalecount;
extern const char* finaletext;
extern const char* finaleflat;
extern const char* finalepatch;
extern const char* endpic;
extern const char* endpalette;
extern dboolean finalintermission;
extern UMapinfoFlags endgameflags;

static int FontABaseLump;

/*
=======================
=
= F_StartFinale
=
=======================
*/

void Heretic_F_StartFinale()
{
	int mnum, muslump;

	gameaction = GameAction::Nothing;
	gamestate = GameState::Finale;
	automap_full = false;

	switch(gameepisode)
	{
		case 1:
			finaleflat = "FLOOR25";
			finaletext = HereticEpisode1Text;
			break;
		case 2:
			finaleflat = "FLATHUH1";
			finaletext = HereticEpisode2Text;
			break;
		case 3:
			finaleflat = "FLTWAWA2";
			finaletext = HereticEpisode3Text;
			break;
		case 4:
			finaleflat = "FLOOR28";
			finaletext = HereticEpisode4Text;
			break;
		case 5:
			finaleflat = "FLOOR08";
			finaletext = HereticEpisode5Text;
			break;
	}

	FontABaseLump = W_GetNumForName("FONTA_S") + 1;

	dsda_InterMusic(&mnum, &muslump);
	if(muslump >= 0)
	{
		S_ChangeMusInfoMusic(muslump, true);
	}
	else
	{
		S_ChangeMusic(MusicId::HereticCptd, true);
	}

	dsda_StartFinale();

	acceleratestage = midstage = 0;
	finalestage = FinaleScreen::Text;
	finalecount = 0;
}

static dboolean Heretic_F_BlockingInput() // Avoid bringing up menu when loading Heretic's custom E2 palette
{
	return (finalestage == FinaleScreen::Art) &&
		(((endgameflags & (UMapinfoFlags::EndGameClear | UMapinfoFlags::EndGameAny)) != UMapinfoFlags{}) ? (endpalette && endpalette[0]) : gameepisode == 2);
}

dboolean Heretic_F_Responder(event_t* event)
{
	if(event->type != EventType::KeyDown)
	{
		return false;
	}

	if(Heretic_F_BlockingInput())
	{
		// we're showing the water pic, make any key kick to demo mode
		finalestage = FinaleScreen::Cast; // Heretic has no cast: stage 2 shows the title screen (was finalestage++ from 1)
		S_StartVoidSound(g_sfx_swtchx);
		V_SetPlayPal(PlaypalIndex::Default);
		V_DrawRawScreen("TITLE");
		return true;
	}

	return false;
}

/*
=======================
=
= F_Ticker
=
=======================
*/

void Heretic_F_Ticker()
{
	if(allow_incompatibility)
		WI_checkForAccelerate();

	finalecount++;
	if(finalestage == FinaleScreen::Text)
	{
		if(finalecount > strlen(finaletext) * TEXTSPEED + (midstage ? NEWTEXTWAIT : TEXTWAIT) || (midstage && acceleratestage))
		{
			finalecount = 0;
			finalestage = FinaleScreen::Art;
		}
	}
}

/*
=======================
=
= F_TextWrite
=
=======================
*/

void Heretic_F_TextWrite()
{
	int count;
	const char* ch;
	int c;
	int cx, cy;
	int lump;
	int width;

	// e6y: wide-res
	V_ClearBorder();

	//
	// erase the entire screen to a tiled background
	//
	if(finalepatch)
	{
		V_DrawNamePatch(0, 0, 0, finalepatch, ColorRange::Default, PatchTranslation::Stretch);
	}
	else
	{
		V_DrawBackground(finaleflat, 0);
	}

	//
	// draw some of the text onto the screen
	//
	cx = 20;
	cy = 5;
	ch = finaletext;

	count = (int)((float)(finalecount - 10) / Get_TextSpeed());
	if(count < 0)
		count = 0;
	for(; count; count--)
	{
		c = *ch++;
		if(!c)
			break;
		if(c == '\n')
		{
			cx = 20;
			cy += 9;
			continue;
		}

		c = toupper(c);
		if(c < 33)
		{
			cx += 5;
			continue;
		}

		lump = FontABaseLump + c - 33;
		width = R_NumPatchWidth(lump);
		if(cx + width > SCREENWIDTH)
			break;
		V_DrawNumPatch(cx, cy, 0, lump, ColorRange::Default, PatchTranslation::Stretch);
		cx += width;
	}
}

/*
==================
=
= F_DemonScroll
=
==================
*/

void F_DemonScroll()
{
	static int yval = 0;
	static int nextscroll = 0;
	int lump_width = W_LumpLength(W_CheckNumForName("FINAL2")) / 200;

	if(finalecount < 70)
	{
		V_DrawRawScreen("FINAL1");
		nextscroll = finalecount;
	}
	else if(yval < 200)
	{
		V_DrawRawScreenSection("FINAL2", (200 - yval) * lump_width, 0, yval);
		V_DrawRawScreenSection("FINAL1", 0, yval, 200 - yval);
		if(finalecount >= nextscroll)
		{
			yval++;
			nextscroll = finalecount + 3;
		}
	}
	else
	{
		//else, we'll just sit here and wait, for now
		V_DrawRawScreen("FINAL2");
	}
}

/*
==================
=
= F_DrawUnderwater
=
==================
*/

void F_DrawUnderwater()
{
	if(menuactive != MenuActive::Inactive) // Force menu off to avoid bad palette on menu
	{
		M_LeaveSetupMenu();
		M_ClearMenus();
		S_StartVoidSound(g_sfx_swtchx);
	}

	V_SetPlayPal(PlaypalIndex::HereticE2End);
	V_DrawRawScreen("E2END");
}

/*
=======================
=
= F_Drawer
=
=======================
*/

void Heretic_F_Drawer()
{
	switch(finalestage)
	{
		case FinaleScreen::Text:
			Heretic_F_TextWrite();
			break;
		case FinaleScreen::Art:
			if(endpalette && endpalette[0] && playpal_index != PlaypalIndex::Custom)
			{
				V_SetPlayPal(PlaypalIndex::Custom);
			}

			if((endgameflags & UMapinfoFlags::EndGameScroll) != UMapinfoFlags{})
			{
				F_DemonScroll();
				return;
			}

			if(endpic && endpic[0])
			{
				V_DrawRawScreen(endpic);
				return;
			}
			if(!finalintermission)
			{
				gameaction = GameAction::WorldDone;
				return;
			}

			if((endgameflags & UMapinfoFlags::EndGameClear) != UMapinfoFlags{})
				return;

			switch(gameepisode)
			{
				case 1:
					if(gamemode == GameMode::Shareware)
					{
						V_DrawRawScreen("ORDER");
					}
					else
					{
						V_DrawRawScreen("CREDIT");
					}
					break;
				case 2:
					F_DrawUnderwater();
					break;
				case 3:
					F_DemonScroll();
					break;
				case 4: // Just show credits screen for extended episodes
				case 5:
					V_DrawRawScreen("CREDIT");
					break;
			}

			break;
		case FinaleScreen::Cast: // Heretic has no cast: its stage 2 (Doom's cast stage) shows the title screen
			V_DrawRawScreen("TITLE");
			break;
	}
}

// SPDX-License-Identifier: GPL-2.0-or-later

#include <utility>

#include "am_map.hpp"
#include "doomstat.hpp"
#include "d_event.hpp"
#include "s_sound.hpp"
#include "sounds.hpp"
#include "i_system.hpp"
#include "i_video.hpp"
#include "v_video.hpp"
#include "lprintf.hpp"
#include "w_wad.hpp"
#include "g_game.hpp"
#include "p_setup.hpp"
#include "m_menu.hpp"
#include "hexen/in_lude.hpp"

#include "dsda/exhud.hpp"
#include "dsda/mapinfo.hpp"

#include "heretic/mn_menu.hpp"
#include "heretic/sb_bar.hpp"

#include "hexen/sn_sonix.hpp"

#include "in_lude.hpp"

static constexpr int32_t TextSpeed = 3;
static constexpr int32_t TextWait = 140;

enum struct HexenIntermissionGameType : int32_t
{
	Single,
	Cooperative,
	Deathmatch
};

static void WaitStop();
static void Stop();
static void LoadPics();
static void CheckForSkip();
static void InitStats();
static void DrDeathTally();
static void DrNumber(int val, int x, int y, int wrapThresh);
static void DrNumberBold(int val, int x, int y, int wrapThresh);
static void DrawHubText();

static dboolean intermission;
char ClusterMessage[MaxIntermissionMessageSize];

static dboolean skipintermission;
static int interstate = 0;
static int intertime = -1;
static HexenIntermissionGameType gametype;
static int cnt;
static int slaughterboy; // in DM, the player with the most kills
static int FontABaseLump;

static signed int totalFrags[MaxMaxPlayers];

static int HubCount;
static char* HubText;

void Hexen_IN_Start(wbstartstruct_t* wbstartstruct)
{
	V_SetPalette(0);
	InitStats();
	LoadPics();
	intermission = true;
	interstate = 0;
	skipintermission = false;
	intertime = 0;
	AM_Stop(false);
	SN_StopAllSequences();
}

static void WaitStop()
{
	if(!--cnt)
	{
		Stop();
		gameaction = GameAction::LeaveMap;
	}
}

static void Stop()
{
	intermission = false;
	SB_Start();
	BorderNeedRefresh = true;
}

static const char* ClusMsgLumpNames[] = {
	"clus1msg",
	"clus2msg",
	"clus3msg",
	"clus4msg",
	"clus5msg"
};

static void InitStats()
{
	int i;
	int j;
	int oldCluster;
	signed int slaughterfrags;
	int slaughtercount;
	int playercount;
	const char* msgLumpName;
	int msgSize;
	int msgLump;

	if(!deathmatch)
	{
		gametype = HexenIntermissionGameType::Single;
		HubCount = 0;
		oldCluster = dsda_MapCluster(gamemap);
		if(oldCluster != dsda_MapCluster(leave_data.map))
		{
			if(oldCluster >= 1 && oldCluster <= 5)
			{
				msgLumpName = ClusMsgLumpNames[oldCluster - 1];
				msgLump = W_GetNumForName(msgLumpName);
				msgSize = W_LumpLength(msgLump);
				if(msgSize >= MaxIntermissionMessageSize)
				{
					Log::Fatal("Cluster message too long ({})", msgLumpName);
				}
				memcpy(ClusterMessage, W_LumpByNum(msgLump), msgSize);
				ClusterMessage[msgSize] = '\0'; // Append terminator
				HubText = ClusterMessage;
				HubCount = strlen(HubText) * TextSpeed + TextWait;
				S_ChangeMusic(MusicId::HexenHub, true);
			}
		}
	}
	else
	{
		gametype = HexenIntermissionGameType::Deathmatch;
		slaughterboy = 0;
		slaughterfrags = -9999;
		playercount = 0;
		slaughtercount = 0;
		for(i = 0; i < g_maxplayers; i++)
		{
			totalFrags[i] = 0;
			if(playeringame[i])
			{
				playercount++;
				for(j = 0; j < g_maxplayers; j++)
				{
					if(playeringame[j])
					{
						totalFrags[i] += players[i].frags[j];
					}
				}
			}
			if(totalFrags[i] > slaughterfrags)
			{
				slaughterboy = 1 << i;
				slaughterfrags = totalFrags[i];
				slaughtercount = 1;
			}
			else if(totalFrags[i] == slaughterfrags)
			{
				slaughterboy |= 1 << i;
				slaughtercount++;
			}
		}
		if(playercount == slaughtercount)
		{
			// don't do the slaughter stuff if everyone is equal
			slaughterboy = 0;
		}
		S_ChangeMusic(MusicId::HexenHub, true);
	}
}

static void LoadPics()
{
	if(HubCount || gametype == HexenIntermissionGameType::Deathmatch)
	{
		FontABaseLump = W_GetNumForName("FONTA_S") + 1;
	}
}

void Hexen_IN_Ticker()
{
	if(!intermission)
	{
		return;
	}
	if(interstate)
	{
		WaitStop();
		return;
	}
	skipintermission = false;
	CheckForSkip();
	intertime++;
	if(skipintermission || (gametype == HexenIntermissionGameType::Single && !HubCount))
	{
		interstate = 1;
		cnt = 10;
		skipintermission = false;
	}
}

static void CheckForSkip()
{
	int i;
	player_t* player;
	static dboolean triedToSkip;

	for(i = 0, player = players; i < g_maxplayers; i++, player++)
	{
		if(playeringame[i])
		{
			if((player->cmd.buttons & ButtonCode::Attack) != ButtonCode{})
			{
				if(!player->attackdown)
				{
					skipintermission = 1;
				}
				player->attackdown = true;
			}
			else
			{
				player->attackdown = false;
			}
			if((player->cmd.buttons & ButtonCode::Use) != ButtonCode{})
			{
				if(!player->usedown)
				{
					skipintermission = 1;
				}
				player->usedown = true;
			}
			else
			{
				player->usedown = false;
			}
		}
	}
	if(deathmatch && intertime < 140)
	{
		// wait for 4 seconds before allowing a skip
		if(skipintermission == 1)
		{
			triedToSkip = true;
			skipintermission = 0;
		}
	}
	else
	{
		if(triedToSkip)
		{
			skipintermission = 1;
			triedToSkip = false;
		}
	}
}

void Hexen_IN_Drawer()
{
	if(!intermission)
	{
		return;
	}
	if(interstate)
	{
		return;
	}

	V_DrawRawScreen("INTERPIC");

	if(gametype == HexenIntermissionGameType::Single)
	{
		if(HubCount)
		{
			DrawHubText();
		}
		dsda_DrawExIntermission();
	}
	else
	{
		DrDeathTally();
	}
}

static constexpr int32_t TallyEffectTicks = 20;
static constexpr fixed_t TallyFinalXDelta = 23 * FRACUNIT;
static constexpr fixed_t TallyFinalYDelta = 13 * FRACUNIT;
static constexpr fixed_t TallyStartXPos = 178 * FRACUNIT;
static constexpr fixed_t TallyStopXPos = 90 * FRACUNIT;
static constexpr fixed_t TallyStartYPos = 132 * FRACUNIT;
static constexpr fixed_t TallyStopYPos = 83 * FRACUNIT;
static constexpr int32_t TallyTopX = 85;
static constexpr int32_t TallyTopY = 9;
static constexpr int32_t TallyLeftX = 7;
static constexpr int32_t TallyLeftY = 71;
static constexpr int32_t TallyTotalsX = 291;

static void DrDeathTally()
{
	int i, j;
	fixed_t xPos, yPos;
	fixed_t xDelta, yDelta;
	fixed_t xStart, scale;
	int x, y;
	dboolean bold;
	static dboolean showTotals;
	int temp;

	V_DrawNamePatch(TallyTopX, TallyTopY, 0, "tallytop", ColorRange::Default, PatchTranslation::Stretch);
	V_DrawNamePatch(TallyLeftX, TallyLeftY, 0, "tallylft", ColorRange::Default, PatchTranslation::Stretch);
	if(intertime < TallyEffectTicks)
	{
		showTotals = false;
		scale = (intertime * FRACUNIT) / TallyEffectTicks;
		xDelta = FixedMul(scale, TallyFinalXDelta);
		yDelta = FixedMul(scale, TallyFinalYDelta);
		xStart = TallyStartXPos - FixedMul(scale,
			TallyStartXPos -
			TallyStopXPos);
		yPos =
			TallyStartYPos - FixedMul(scale,
				TallyStartYPos - TallyStopYPos);
	}
	else
	{
		xDelta = TallyFinalXDelta;
		yDelta = TallyFinalYDelta;
		xStart = TallyStopXPos;
		yPos = TallyStopYPos;
	}
	if(intertime >= TallyEffectTicks && showTotals == false)
	{
		showTotals = true;
		S_StartVoidSound(SfxId::HexenPlatformStop);
	}
	y = yPos >> FRACBITS;
	for(i = 0; i < g_maxplayers; i++)
	{
		xPos = xStart;
		for(j = 0; j < g_maxplayers; j++, xPos += xDelta)
		{
			x = xPos >> FRACBITS;
			bold = (i == consoleplayer || j == consoleplayer);
			if(playeringame[i] && playeringame[j])
			{
				if(bold)
				{
					DrNumberBold(players[i].frags[j], x, y, 100);
				}
				else
				{
					DrNumber(players[i].frags[j], x, y, 100);
				}
			}
			else
			{
				temp = MN_TextAWidth("--") / 2;
				if(bold)
				{
					MN_DrTextAYellow("--", x - temp, y);
				}
				else
				{
					MN_DrTextA("--", x - temp, y);
				}
			}
		}
		if(showTotals && playeringame[i]
			&& !((slaughterboy & (1 << i)) && !(intertime & 16)))
		{
			DrNumber(totalFrags[i], TallyTotalsX, y, 1000);
		}
		yPos += yDelta;
		y = yPos >> FRACBITS;
	}
}

static void DrNumber(int val, int x, int y, int wrapThresh)
{
	char buff[8] = "XX";

	if(!(val < -9 && wrapThresh < 1000))
	{
		snprintf(buff, sizeof(buff), "%d", val >= wrapThresh ? val % wrapThresh : val);
	}
	MN_DrTextA(buff, x - MN_TextAWidth(buff) / 2, y);
}

static void DrNumberBold(int val, int x, int y, int wrapThresh)
{
	char buff[8] = "XX";

	if(!(val < -9 && wrapThresh < 1000))
	{
		snprintf(buff, sizeof(buff), "%d", val >= wrapThresh ? val % wrapThresh : val);
	}
	MN_DrTextAYellow(buff, x - MN_TextAWidth(buff) / 2, y);
}

static void DrawHubText()
{
	int count;
	char* ch;
	int c;
	int cx, cy;
	int lump;
	int width;

	cy = 5;
	cx = 10;
	ch = HubText;
	count = (intertime - 10) / TextSpeed;
	if(count < 0)
	{
		count = 0;
	}
	for(; count; count--)
	{
		c = *ch++;
		if(!c)
		{
			break;
		}
		if(c == '\n')
		{
			cx = 10;
			cy += 9;
			continue;
		}
		if(c < 32)
		{
			continue;
		}
		c = toupper(c);
		if(c == 32)
		{
			cx += 5;
			continue;
		}
		lump = FontABaseLump + c - 33;
		width = R_NumPatchWidth(lump);
		if(cx + width > SCREENWIDTH)
		{
			break;
		}
		V_DrawNumPatch(cx, cy, 0, lump, ColorRange::Default, PatchTranslation::Stretch);
		cx += width;
	}
}

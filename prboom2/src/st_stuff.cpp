// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *      Status bar code.
 *      Does the face/direction indicator animatin.
 *      Does palette indicators as well (red pain/berserk, bright pickup)
 */

#include <utility>

#include "doomdef.hpp"
#include "doomstat.hpp"
#include "m_random.hpp"
#include "i_video.hpp"
#include "w_wad.hpp"
#include "st_stuff.hpp"
#include "hu_stuff.hpp"
#include "st_lib.hpp"
#include "r_main.hpp"
#include "am_map.hpp"
#include "m_cheat.hpp"
#include "m_menu.hpp"
#include "s_sound.hpp"
#include "sounds.hpp"
#include "dstrings.hpp"
#include "p_pspr.hpp"
#include "r_draw.hpp"
#include "e6y.hpp"//e6y

#include "dsda/settings.hpp"
#include "dsda/stretch.hpp"
#include "dsda/text_color.hpp"

#include "heretic/sb_bar.hpp"

//
// STATUS BAR DATA
//

int ST_SCALED_HEIGHT;
int ST_SCALED_WIDTH;
int ST_SCALED_OFFSETX;

// Palette indices.
// Radiation suit, green shift.
static constexpr int32_t RadiationPalette = 13;

// Location of status bar
// proff 08/18/98: Changed for high-res - the positions below are relative to StatusBarX and StatusBarY;
// before, they were absolute screen coordinates (e.g. 143 and 169 for the face background).
static constexpr int32_t StatusBarX = 0;
[[maybe_unused]] static constexpr int32_t StatusBarX2 = 104;

static constexpr int32_t StatusFaceBackgroundX = StatusBarX + 143;
[[maybe_unused]] static constexpr int32_t StatusFaceBackgroundY = StatusBarY + 1;

// Number of status faces.
static constexpr int32_t StatusNumPainFaces = 5;
static constexpr int32_t StatusNumStraightFaces = 3;
static constexpr int32_t StatusNumTurnFaces = 2;
static constexpr int32_t StatusNumSpecialFaces = 3;

static constexpr int32_t StatusFaceStride = StatusNumStraightFaces + StatusNumTurnFaces + StatusNumSpecialFaces;

static constexpr int32_t StatusNumExtraFaces = 2;

static constexpr int32_t StatusNumFaces = StatusFaceStride * StatusNumPainFaces + StatusNumExtraFaces;

static constexpr int32_t StatusTurnOffset = StatusNumStraightFaces;
static constexpr int32_t StatusOuchOffset = StatusTurnOffset + StatusNumTurnFaces;
static constexpr int32_t StatusEvilGrinOffset = StatusOuchOffset + 1;
static constexpr int32_t StatusRampageOffset = StatusEvilGrinOffset + 1;
static constexpr int32_t StatusGodFace = StatusNumPainFaces * StatusFaceStride;
static constexpr int32_t StatusDeadFace = StatusGodFace + 1;

static constexpr int32_t StatusFacesX = StatusBarX + 143;
static constexpr int32_t StatusFacesY = StatusBarY;

static constexpr int32_t StatusEvilGrinCount = 2 * TicRate;
static constexpr int32_t StatusStraightFaceCount = TicRate / 2;
static constexpr int32_t StatusTurnCount = 1 * TicRate;
[[maybe_unused]] static constexpr int32_t StatusOuchCount = 1 * TicRate;
static constexpr int32_t StatusRampageDelay = 2 * TicRate;

static constexpr int32_t StatusMuchPain = 20;

// Location and size of statistics,
//  justified according to widget type.
// Problem is, within which space? STbar? Screen?
// Note: this could be read in by a lump.
//       Problem is, is the stuff rendered
//       into a buffer,
//       or into the frame buffer?
// I dunno, why don't you go and find out!!!  killough

// AMMO number pos.
static constexpr int32_t StatusAmmoWidth = 3;
static constexpr int32_t StatusAmmoX = StatusBarX + 44;
static constexpr int32_t StatusAmmoY = StatusBarY + 3;

// HEALTH number pos.
[[maybe_unused]] static constexpr int32_t StatusHealthWidth = 3;
static constexpr int32_t StatusHealthX = StatusBarX + 90;
static constexpr int32_t StatusHealthY = StatusBarY + 3;

// Weapon pos.
static constexpr int32_t StatusArmsX = StatusBarX + 111;
static constexpr int32_t StatusArmsY = StatusBarY + 4;
static constexpr int32_t StatusArmsBackgroundX = StatusBarX + 104;
[[maybe_unused]] static constexpr int32_t StatusArmsBackgroundY = StatusBarY;
static constexpr int32_t StatusArmsXSpace = 12;
static constexpr int32_t StatusArmsYSpace = 10;

// Frags pos.
static constexpr int32_t StatusFragsX = StatusBarX + 138;
static constexpr int32_t StatusFragsY = StatusBarY + 3;
static constexpr int32_t StatusFragsWidth = 2;

// ARMOR number pos.
[[maybe_unused]] static constexpr int32_t StatusArmorWidth = 3;
static constexpr int32_t StatusArmorX = StatusBarX + 221;
static constexpr int32_t StatusArmorY = StatusBarY + 3;

// Key icon positions.
[[maybe_unused]] static constexpr int32_t StatusKey0Width = 8;
[[maybe_unused]] static constexpr int32_t StatusKey0Height = 5;
static constexpr int32_t StatusKey0X = StatusBarX + 239;
static constexpr int32_t StatusKey0Y = StatusBarY + 3;
[[maybe_unused]] static constexpr int32_t StatusKey1Width = StatusKey0Width;
static constexpr int32_t StatusKey1X = StatusBarX + 239;
static constexpr int32_t StatusKey1Y = StatusBarY + 13;
[[maybe_unused]] static constexpr int32_t StatusKey2Width = StatusKey0Width;
static constexpr int32_t StatusKey2X = StatusBarX + 239;
static constexpr int32_t StatusKey2Y = StatusBarY + 23;

// Ammunition counter.
static constexpr int32_t StatusAmmo0Width = 3;
[[maybe_unused]] static constexpr int32_t StatusAmmo0Height = 6;
static constexpr int32_t StatusAmmo0X = StatusBarX + 288;
static constexpr int32_t StatusAmmo0Y = StatusBarY + 5;
static constexpr int32_t StatusAmmo1Width = StatusAmmo0Width;
static constexpr int32_t StatusAmmo1X = StatusBarX + 288;
static constexpr int32_t StatusAmmo1Y = StatusBarY + 11;
static constexpr int32_t StatusAmmo2Width = StatusAmmo0Width;
static constexpr int32_t StatusAmmo2X = StatusBarX + 288;
static constexpr int32_t StatusAmmo2Y = StatusBarY + 23;
static constexpr int32_t StatusAmmo3Width = StatusAmmo0Width;
static constexpr int32_t StatusAmmo3X = StatusBarX + 288;
static constexpr int32_t StatusAmmo3Y = StatusBarY + 17;

// Indicate maximum ammunition.
// Only needed because backpack exists.
static constexpr int32_t StatusMaxAmmo0Width = 3;
[[maybe_unused]] static constexpr int32_t StatusMaxAmmo0Height = 5;
static constexpr int32_t StatusMaxAmmo0X = StatusBarX + 314;
static constexpr int32_t StatusMaxAmmo0Y = StatusBarY + 5;
static constexpr int32_t StatusMaxAmmo1Width = StatusMaxAmmo0Width;
static constexpr int32_t StatusMaxAmmo1X = StatusBarX + 314;
static constexpr int32_t StatusMaxAmmo1Y = StatusBarY + 11;
static constexpr int32_t StatusMaxAmmo2Width = StatusMaxAmmo0Width;
static constexpr int32_t StatusMaxAmmo2X = StatusBarX + 314;
static constexpr int32_t StatusMaxAmmo2Y = StatusBarY + 23;
static constexpr int32_t StatusMaxAmmo3Width = StatusMaxAmmo0Width;
static constexpr int32_t StatusMaxAmmo3X = StatusBarX + 314;
static constexpr int32_t StatusMaxAmmo3Y = StatusBarY + 17;

// killough 2/8/98: weapon info position macros UNUSED, removed here

// main player in game
static player_t* plyr;

// ST_Start() has just been called
static dboolean st_firsttime;

// used to execute ST_Init() only once
static int veryfirsttime = 1;

// CPhipps - no longer do direct PLAYPAL handling here

// used for timing
static unsigned int st_clock;

// whether left-side main status bar is active
static dboolean st_statusbaron;

// !deathmatch
static dboolean st_notdeathmatch;

// !deathmatch && st_statusbaron
static dboolean st_armson;

// !deathmatch
static dboolean st_fragson;

// 0-9, tall numbers
static patchnum_t tallnum[10];

// Should be set to patch width
//  for tall numbers later on
[[nodiscard]]
[[maybe_unused]] static int32_t StatusTallNumWidth()
{
	return tallnum[0].width;
}

// tall % sign
static patchnum_t tallpercent;

// 0-9, short, yellow (,different!) numbers
static patchnum_t shortnum[10];

// 3 key-cards, 3 skulls, 3 card/skull combos
// jff 2/24/98 extend number of patches by three skull/card combos
static patchnum_t keys[std::to_underlying(Card::DoomCount) + 3];

// face status patches
static patchnum_t faces[StatusNumFaces];

// face background
static patchnum_t faceback; // CPhipps - single background, translated for different players

//e6y: status bar background
patchnum_t stbarbg;
patchnum_t grnrock;
patchnum_t brdr_b;

// main bar right
static patchnum_t armsbg;

// weapon ownership patches
static patchnum_t arms[6][2];

// ready-weapon widget
static st_number_t w_ready;

// in deathmatch only, summary of frags stats
static st_number_t w_frags;

// health widget
static st_percent_t w_health;

// weapon ownership widgets
static st_multicon_t w_arms[6];

// face status widget
static st_multicon_t w_faces;

// keycard widgets
static st_multicon_t w_keyboxes[3];

// armor widget
static st_percent_t w_armor;

// ammo widgets
static st_number_t w_ammo[4];

// max ammo widgets
static st_number_t w_maxammo[4];

// number of frags so far in deathmatch
static int st_fragscount;

// used to use appopriately pained face
static int st_oldhealth = -1;

// used for evil grin
static dboolean oldweaponsowned[std::to_underlying(WeaponType::Count)];

// count until face changes
static int st_facecount = 0;

// current face index, used by w_faces
static int st_faceindex = 0;

// holds key-type for each key box on bar
static int keyboxes[3];

// a random number per tick
static int st_randomnumber;

extern char* mapnames[];

static ColorRange cr_health_bad;
static ColorRange cr_health_warning;
static ColorRange cr_health_ok;
static ColorRange cr_health_super;
static ColorRange cr_armor_zero;
static ColorRange cr_armor_one;
static ColorRange cr_armor_two;
static ColorRange cr_ammo_bad;
static ColorRange cr_ammo_warning;
static ColorRange cr_ammo_ok;
static ColorRange cr_ammo_full;

//
// STATUS BAR CODE
//

static void ST_Stop();

void ST_LoadTextColors()
{
	cr_health_bad = dsda_TextCR(TextColorIndex::StbarHealthBad);
	cr_health_warning = dsda_TextCR(TextColorIndex::StbarHealthWarning);
	cr_health_ok = dsda_TextCR(TextColorIndex::StbarHealthOk);
	cr_health_super = dsda_TextCR(TextColorIndex::StbarHealthSuper);
	cr_armor_zero = dsda_TextCR(TextColorIndex::StbarArmorZero);
	cr_armor_one = dsda_TextCR(TextColorIndex::StbarArmorOne);
	cr_armor_two = dsda_TextCR(TextColorIndex::StbarArmorTwo);
	cr_ammo_bad = dsda_TextCR(TextColorIndex::StbarAmmoBad);
	cr_ammo_warning = dsda_TextCR(TextColorIndex::StbarAmmoWarning);
	cr_ammo_ok = dsda_TextCR(TextColorIndex::StbarAmmoOk);
	cr_ammo_full = dsda_TextCR(TextColorIndex::StbarAmmoFull);
}

// [FG] support widescreen status bar backgrounds

void ST_SetScaledWidth()
{
	int width = stbarbg.width;

	if(width == 0)
		width = StatusBarWidth;

	switch(stretch_hud(static_cast<PatchStretch>(render_stretch_hud)))
	{
		case PatchStretch::NotAdjusted:
			ST_SCALED_WIDTH = width * patches_scalex;
			break;
		case PatchStretch::DoomFormat:
			ST_SCALED_WIDTH = width * WIDE_SCREENWIDTH / 320;
			break;
		case PatchStretch::FitToWidth:
			ST_SCALED_WIDTH = width * SCREENWIDTH / 320;
			break;
	}

	ST_SCALED_WIDTH = (ST_SCALED_WIDTH + 3) & (int)~3;

	if(ST_SCALED_WIDTH > SCREENWIDTH)
		ST_SCALED_WIDTH = SCREENWIDTH;

	ST_SCALED_OFFSETX = (SCREENWIDTH - ST_SCALED_WIDTH) / 2;
}

static void ST_refreshBackground()
{
	int y = StatusBarY;
	PatchTranslation flags = PatchTranslation::AlignLeftTop;

	if(st_statusbaron)
	{
		flags = PatchTranslation::AlignBottom;

		V_DrawNumPatchFS(StatusBarX, y, BG, stbarbg.lumpnum, ColorRange::Default, flags);
		if(!deathmatch)
		{
			V_DrawNumPatch(StatusArmsBackgroundX, y, BG, armsbg.lumpnum, ColorRange::Default, static_cast<PatchTranslation>(flags));
		}

		// killough 3/7/98: make face background change with displayplayer
		if(netgame)
		{
			V_DrawNumPatch(StatusFaceBackgroundX, y, BG, faceback.lumpnum,
				displayplayer ? static_cast<ColorRange>(std::to_underlying(ColorRange::Limit) + displayplayer) : ColorRange::Default,
				static_cast<PatchTranslation>(displayplayer ? (PatchTranslation::Trans | PatchTranslation::AlignBottom) : flags));
		}
		V_CopyRect(BG, FG, StatusBarX + ST_SCALED_OFFSETX, SCREENHEIGHT - ST_SCALED_HEIGHT, ST_SCALED_WIDTH, ST_SCALED_HEIGHT, PatchTranslation::None);
	}
}


// Respond to keyboard input events,
//  intercept cheats.
dboolean ST_Responder(event_t* ev)
{
	return M_CheatResponder(ev);
}

static int ST_calcPainOffset()
{
	static int lastcalc;
	static int oldhealth = -1;
	int health = plyr->health > 100 ? 100 : plyr->health;

	if(health != oldhealth)
	{
		lastcalc = StatusFaceStride * (((100 - health) * StatusNumPainFaces) / 101);
		oldhealth = health;
	}
	return lastcalc;
}

//
// This is a not-very-pretty routine which handles
//  the face states and their timing.
// the precedence of expressions is:
//  dead > evil grin > turned head > straight ahead
//

// [crispy] fix status bar face hysteresis
static int faceindex;

static void ST_updateFaceWidget()
{
	int i;
	angle_t badguyangle;
	angle_t diffang;
	static int lastattackdown = -1;
	static int priority = 0;
	dboolean doevilgrin;

	// [crispy] fix status bar face hysteresis
	int painoffset;

	painoffset = ST_calcPainOffset();

	if(priority < 10)
	{
		// dead
		if(!plyr->health)
		{
			priority = 9;
			painoffset = 0;
			faceindex = StatusDeadFace;
			st_facecount = 1;
		}
	}

	if(priority < 9)
	{
		if(plyr->bonuscount)
		{
			// picking up bonus
			doevilgrin = false;

			for(i = 0; i < std::to_underlying(WeaponType::Count); i++)
			{
				if(oldweaponsowned[i] != plyr->weaponowned[i])
				{
					doevilgrin = true;
					oldweaponsowned[i] = plyr->weaponowned[i];
				}
			}
			if(doevilgrin)
			{
				// evil grin if just picked up weapon
				priority = 8;
				st_facecount = StatusEvilGrinCount;
				faceindex = StatusEvilGrinOffset;
			}
		}
	}

	if(priority < 8)
	{
		if(plyr->damagecount && plyr->attacker && plyr->attacker != plyr->mo)
		{
			// being attacked
			priority = 7;

			// haleyjd 10/12/03: classic DOOM problem of missing OUCH face
			// was due to inversion of this test:
			// if(plyr->health - st_oldhealth > StatusMuchPain)
			// e6y: compatibility optioned
			if((comp[std::to_underlying(CompOption::OuchFace)] ? (plyr->health - st_oldhealth) : (st_oldhealth - plyr->health)) > StatusMuchPain)
			{
				// e6y
				// There are TWO bugs in the ouch face code.
				// Not only was the condition reversed, but the priority system is
				// broken in a way that makes the face not work with monster damage.
				if(!comp[std::to_underlying(CompOption::OuchFace)])
					priority = 8;

				st_facecount = StatusTurnCount;
				faceindex = StatusOuchOffset;
			}
			else
			{
				badguyangle = R_PointToAngle2(plyr->mo->x,
					plyr->mo->y,
					plyr->attacker->x,
					plyr->attacker->y);

				if(badguyangle > plyr->mo->angle)
				{
					// whether right or left
					diffang = badguyangle - plyr->mo->angle;
					i = diffang > ANG180;
				}
				else
				{
					// whether left or right
					diffang = plyr->mo->angle - badguyangle;
					i = diffang <= ANG180;
				} // confusing, aint it?


				st_facecount = StatusTurnCount;

				if(diffang < ANG45)
				{
					// head-on
					faceindex = StatusRampageOffset;
				}
				else if(i)
				{
					// turn face right
					faceindex = StatusTurnOffset;
				}
				else
				{
					// turn face left
					faceindex = StatusTurnOffset + 1;
				}
			}
		}
	}

	if(priority < 7)
	{
		// getting hurt because of your own damn stupidity
		if(plyr->damagecount)
		{
			// haleyjd 10/12/03: classic DOOM problem of missing OUCH face
			// was due to inversion of this test:
			// if(plyr->health - st_oldhealth > StatusMuchPain)
			// e6y: compatibility optioned
			if((comp[std::to_underlying(CompOption::OuchFace)] ? (plyr->health - st_oldhealth) : (st_oldhealth - plyr->health)) > StatusMuchPain)
			{
				priority = 7;
				st_facecount = StatusTurnCount;
				faceindex = StatusOuchOffset;
			}
			else
			{
				priority = 6;
				st_facecount = StatusTurnCount;
				faceindex = StatusRampageOffset;
			}
		}
	}

	if(priority < 6)
	{
		// rapid firing
		if(plyr->attackdown)
		{
			if(lastattackdown == -1)
				lastattackdown = StatusRampageDelay;
			else if(!--lastattackdown)
			{
				priority = 5;
				faceindex = StatusRampageOffset;
				st_facecount = 1;
				lastattackdown = 1;
			}
		}
		else
			lastattackdown = -1;
	}

	if(priority < 5)
	{
		// invulnerability
		if(((plyr->cheats & CheatFlag::GodMode) != CheatFlag{})
			|| plyr->powers[std::to_underlying(PowerType::Invulnerability)])
		{
			priority = 4;

			painoffset = 0;
			faceindex = StatusGodFace;
			st_facecount = 1;
		}
	}

	// look left or look right if the facecount has timed out
	if(!st_facecount)
	{
		faceindex = st_randomnumber % 3;
		st_facecount = StatusStraightFaceCount;
		priority = 0;
	}

	st_facecount--;

	// [crispy] fix status bar face hysteresis
	st_faceindex = painoffset + faceindex;
}

int sts_traditional_keys; // killough 2/28/98: traditional status bar keys

static void ST_updateWidgets()
{
	static int largeammo = 1994; // means "n/a"
	int i;

	// must redirect the pointer if the ready weapon has changed.
	//  if (w_ready.data != plyr->readyweapon)
	//  {
	if(weaponinfo[std::to_underlying(plyr->readyweapon)].ammo == AmmoType::NoAmmo)
		w_ready.num = &largeammo;
	else
		w_ready.num = &plyr->ammo[std::to_underlying(weaponinfo[std::to_underlying(plyr->readyweapon)].ammo)];
	//{
	// static int tic=0;
	// static int dir=-1;
	// if (!(tic&15))
	//   plyr->ammo[weaponinfo[plyr->readyweapon].ammo]+=dir;
	// if (plyr->ammo[weaponinfo[plyr->readyweapon].ammo] == -100)
	//   dir = 1;
	// tic++;
	// }
	w_ready.data = std::to_underlying(plyr->readyweapon);

	// if (*w_ready.on)
	//  STlib_updateNum(&w_ready, true);
	// refresh weapon change
	//  }

	// update keycard multiple widgets
	for(i = 0; i < 3; i++)
	{
		keyboxes[i] = plyr->cards[i] ? i : -1;

		//jff 2/24/98 select double key
		//killough 2/28/98: preserve traditional keys by config option

		if(plyr->cards[i + 3])
			keyboxes[i] = keyboxes[i] == -1 || sts_traditional_keys ? i + 3 : i + 6;
	}

	// refresh everything if this is him coming back to life
	ST_updateFaceWidget();

	// used by the w_armsbg widget
	st_notdeathmatch = !deathmatch;

	// used by w_arms[] widgets
	st_armson = st_statusbaron && !deathmatch;

	// used by w_frags widget
	st_fragson = deathmatch && st_statusbaron;
	st_fragscount = 0;

	for(i = 0; i < g_maxplayers; i++)
	{
		if(i != displayplayer) // killough 3/7/98
			st_fragscount += plyr->frags[i];
		else
			st_fragscount -= plyr->frags[i];
	}
}

void ST_Ticker()
{
	if(raven) return SB_Ticker();

	st_clock++;
	st_randomnumber = M_Random();
	ST_updateWidgets();
	st_oldhealth = plyr->health;
}

int st_palette = 0;

static void ST_doPaletteStuff()
{
	int palette;
	int cnt = dsda_PainPalette() ? plyr->damagecount : 0;

	if(dsda_PowerPalette() && plyr->powers[std::to_underlying(PowerType::Strength)])
	{
		// slowly fade the berzerk out
		int bzc = 12 - (plyr->powers[std::to_underlying(PowerType::Strength)] >> 6);
		if(bzc > cnt)
			cnt = bzc;
	}

	if(cnt)
	{
		// In Chex Quest, the player never sees red.  Instead, the
		// radiation suit palette is used to tint the screen green,
		// as though the player is being covered in goo by an
		// attacking flemoid.
		if(gamemission == GameMission::TcChex)
		{
			palette = RadiationPalette;
		}
		else
		{
			palette = (cnt + 7) >> 3;
			if(palette >= NumRedPalettes)
				palette = NumRedPalettes - 1;

			/* cph 2006/08/06 - if in the menu, reduce the red tint - navigating to
			* load a game can be tricky if the screen is all red */
			if(menuactive != MenuActive::Inactive) palette >>= 1;

			palette += StartRedPalettes;
		}
	}
	else if(dsda_BonusPalette() && plyr->bonuscount)
	{
		palette = (plyr->bonuscount + 7) >> 3;
		if(palette >= NumBonusPalettes)
			palette = NumBonusPalettes - 1;
		palette += StartBonusPalettes;
	}
	else if(dsda_PowerPalette() && (plyr->powers[std::to_underlying(PowerType::IronFeet)] > 4 * 32 || plyr->powers[std::to_underlying(PowerType::IronFeet)] & 8))
		palette = RadiationPalette;
	else
		palette = 0;

	if(palette != st_palette)
	{
		V_SetPalette(st_palette = palette); // CPhipps - use new palette function
	}
}

extern "C" void M_ChangeApplyPalette()
{
	st_palette = -1;

	if(in_game && gamestate == GameState::Level)
	{
		if(raven)
			SB_PaletteFlash(true);
		else
			ST_doPaletteStuff();
	}
	else
		V_SetPalette(0);
}

ColorRange ST_HealthColor(int health)
{
	if(health < hud_health_red)
		return cr_health_bad;
	else if(health < hud_health_yellow)
		return cr_health_warning;
	else if(health <= hud_health_green)
		return cr_health_ok;
	else
		return cr_health_super;
}

static void ST_drawWidgets(dboolean refresh)
{
	int i;

	// used by w_arms[] widgets
	st_armson = st_statusbaron && !deathmatch;

	// used by w_frags widget
	st_fragson = deathmatch && st_statusbaron;

	//jff 2/16/98 make color of ammo depend on amount
	if(*w_ready.num == plyr->maxammo[std::to_underlying(weaponinfo[w_ready.data].ammo)])
		STlib_updateNum(&w_ready, cr_ammo_full, refresh);
	else
	{
		int ammopct = P_AmmoPercent(plyr, static_cast<WeaponType>(w_ready.data));

		if(ammopct < hud_ammo_red)
			STlib_updateNum(&w_ready, cr_ammo_bad, refresh);
		else if(ammopct < hud_ammo_yellow)
			STlib_updateNum(&w_ready, cr_ammo_warning, refresh);
		else
			STlib_updateNum(&w_ready, cr_ammo_ok, refresh);
	}

	for(i = 0; i < 4; i++)
	{
		STlib_updateNum(&w_ammo[i], ColorRange::Default, refresh); //jff 2/16/98 no xlation
		STlib_updateNum(&w_maxammo[i], ColorRange::Default, refresh);
	}

	//jff 2/16/98 make color of health depend on amount
	STlib_updatePercent(&w_health, ST_HealthColor(*w_health.n.num), refresh);

	// armor color dictated by type (Status Bar)
	if(plyr->armortype >= 2)
		STlib_updatePercent(&w_armor, cr_armor_two, refresh);
	else if(plyr->armortype == 1)
		STlib_updatePercent(&w_armor, cr_armor_one, refresh);
	else if(plyr->armortype == 0)
		STlib_updatePercent(&w_armor, cr_armor_zero, refresh);

	for(i = 0; i < 6; i++)
		STlib_updateMultIcon(&w_arms[i], refresh);

	STlib_updateMultIcon(&w_faces, refresh);

	for(i = 0; i < 3; i++)
		STlib_updateMultIcon(&w_keyboxes[i], refresh);

	STlib_updateNum(&w_frags, ColorRange::Default, refresh);
}

void ST_SetResolution()
{
	st_firsttime = true;
	R_FillBackScreen();
}

void ST_Refresh()
{
	st_firsttime = true;
}

void ST_Drawer(dboolean refresh)
{
	dboolean statusbaron = R_StatusBarVisible();

	V_BeginUIDraw();

	if(raven)
	{
		SB_Drawer(statusbaron, refresh);
		V_EndUIDraw();
		return;
	}

	/* cph - let status bar on be controlled
	* completely by the call from D_Display
	* proff - really do it
	*/
	st_firsttime = st_firsttime || refresh;

	ST_doPaletteStuff(); // Do red-/gold-shifts from damage/items

	if(statusbaron)
	{
		if(st_firsttime || (V_IsOpenGLMode() || fadeBG()))
		{
			/* If just after ST_Start(), refresh all */
			st_firsttime = false;
			ST_refreshBackground(); // draw status bar background to off-screen buff
			ST_drawWidgets(true);   // and refresh all widgets
		}
		else
		{
			/* Otherwise, update as little as possible */
			ST_drawWidgets(false); // update all widgets
		}
	}

	V_EndUIDraw();
}



//
// ST_loadGraphics
//
// CPhipps - Loads graphics needed for status bar
//
static void ST_loadGraphics()
{
	int i, facenum;
	char namebuf[9];
	// cph - macro that either acquires a pointer and lock for a lump, or
	// unlocks it. var is referenced exactly once in either case, so ++ in arg works

	// Load the numbers, tall and short
	for(i = 0; i < 10; i++)
	{
		snprintf(namebuf, sizeof(namebuf), "STTNUM%d", i);
		R_SetPatchNum(&tallnum[i], namebuf);
		snprintf(namebuf, sizeof(namebuf), "STYSNUM%d", i);
		R_SetPatchNum(&shortnum[i], namebuf);
	}

	// Load percent key.
	R_SetPatchNum(&tallpercent, "STTPRCNT");

	// key cards
	for(i = 0; i < std::to_underlying(Card::DoomCount) + 3; i++) //jff 2/23/98 show both keys too
	{
		snprintf(namebuf, sizeof(namebuf), "STKEYS%d", i);
		R_SetPatchNum(&keys[i], namebuf);
	}

	//e6y: status bar background
	R_SetPatchNum(&stbarbg, "STBAR");
	R_SetPatchNum(&brdr_b, "brdr_b");

	// arms background
	R_SetPatchNum(&armsbg, "STARMS");

	// arms ownership widgets
	for(i = 0; i < 6; i++)
	{
		snprintf(namebuf, sizeof(namebuf), "STGNUM%d", i + 2);

		// gray #
		R_SetPatchNum(&arms[i][0], namebuf);

		// yellow #
		arms[i][1] = shortnum[i + 2];
	}

	// face backgrounds for different color players
	// killough 3/7/98: add better support for spy mode by loading all
	// player face backgrounds and using displayplayer to choose them:
	R_SetPatchNum(&faceback, "STFB0");

	// face states
	facenum = 0;
	for(i = 0; i < StatusNumPainFaces; i++)
	{
		int j;
		for(j = 0; j < StatusNumStraightFaces; j++)
		{
			snprintf(namebuf, sizeof(namebuf), "STFST%d%d", i, j);
			R_SetPatchNum(&faces[facenum++], namebuf);
		}
		snprintf(namebuf, sizeof(namebuf), "STFTR%d0", i); // turn right
		R_SetPatchNum(&faces[facenum++], namebuf);
		snprintf(namebuf, sizeof(namebuf), "STFTL%d0", i); // turn left
		R_SetPatchNum(&faces[facenum++], namebuf);
		snprintf(namebuf, sizeof(namebuf), "STFOUCH%d", i); // ouch!
		R_SetPatchNum(&faces[facenum++], namebuf);
		snprintf(namebuf, sizeof(namebuf), "STFEVL%d", i); // evil grin ;)
		R_SetPatchNum(&faces[facenum++], namebuf);
		snprintf(namebuf, sizeof(namebuf), "STFKILL%d", i); // pissed off
		R_SetPatchNum(&faces[facenum++], namebuf);
	}
	R_SetPatchNum(&faces[facenum++], "STFGOD0");
	R_SetPatchNum(&faces[facenum++], "STFDEAD0");

	// [FG] support widescreen status bar backgrounds
	ST_SetScaledWidth();

	ST_LoadTextColors();
}

static void ST_initData()
{
	int i;

	st_firsttime = true;
	plyr = &players[displayplayer]; // killough 3/7/98

	st_clock = 0;

	st_statusbaron = true;

	faceindex = 0; // [crispy] fix status bar face hysteresis across level changes
	st_faceindex = 0;
	st_palette = -1;

	st_oldhealth = -1;

	for(i = 0; i < std::to_underlying(WeaponType::Count); i++)
		oldweaponsowned[i] = plyr->weaponowned[i];

	for(i = 0; i < 3; i++)
		keyboxes[i] = -1;

	STlib_init();
}

static void ST_createWidgets()
{
	int i;

	// ready weapon ammo
	STlib_initNum(&w_ready,
		StatusAmmoX,
		StatusAmmoY,
		tallnum,
		&plyr->ammo[std::to_underlying(weaponinfo[std::to_underlying(plyr->readyweapon)].ammo)],
		&st_statusbaron,
		StatusAmmoWidth);

	// the last weapon type
	w_ready.data = std::to_underlying(plyr->readyweapon);

	// health percentage
	STlib_initPercent(&w_health,
		StatusHealthX,
		StatusHealthY,
		tallnum,
		&plyr->health,
		&st_statusbaron,
		&tallpercent);

	// weapons owned
	for(i = 0; i < 6; i++)
	{
		STlib_initMultIcon(&w_arms[i],
			StatusArmsX + (i % 3) * StatusArmsXSpace,
			StatusArmsY + (i / 3) * StatusArmsYSpace,
			arms[i], (int*)&plyr->weaponowned[i + 1],
			&st_armson);
	}

	// frags sum
	STlib_initNum(&w_frags,
		StatusFragsX,
		StatusFragsY,
		tallnum,
		&st_fragscount,
		&st_fragson,
		StatusFragsWidth);

	// faces
	STlib_initMultIcon(&w_faces,
		StatusFacesX,
		StatusFacesY,
		faces,
		&st_faceindex,
		&st_statusbaron);

	// armor percentage - should be colored later
	STlib_initPercent(&w_armor,
		StatusArmorX,
		StatusArmorY,
		tallnum,
		&plyr->armorpoints[std::to_underlying(ArmorType::Armor)],
		&st_statusbaron, &tallpercent);

	// keyboxes 0-2
	STlib_initMultIcon(&w_keyboxes[0],
		StatusKey0X,
		StatusKey0Y,
		keys,
		&keyboxes[0],
		&st_statusbaron);

	STlib_initMultIcon(&w_keyboxes[1],
		StatusKey1X,
		StatusKey1Y,
		keys,
		&keyboxes[1],
		&st_statusbaron);

	STlib_initMultIcon(&w_keyboxes[2],
		StatusKey2X,
		StatusKey2Y,
		keys,
		&keyboxes[2],
		&st_statusbaron);

	// ammo count (all four kinds)
	STlib_initNum(&w_ammo[0],
		StatusAmmo0X,
		StatusAmmo0Y,
		shortnum,
		&plyr->ammo[0],
		&st_statusbaron,
		StatusAmmo0Width);

	STlib_initNum(&w_ammo[1],
		StatusAmmo1X,
		StatusAmmo1Y,
		shortnum,
		&plyr->ammo[1],
		&st_statusbaron,
		StatusAmmo1Width);

	STlib_initNum(&w_ammo[2],
		StatusAmmo2X,
		StatusAmmo2Y,
		shortnum,
		&plyr->ammo[2],
		&st_statusbaron,
		StatusAmmo2Width);

	STlib_initNum(&w_ammo[3],
		StatusAmmo3X,
		StatusAmmo3Y,
		shortnum,
		&plyr->ammo[3],
		&st_statusbaron,
		StatusAmmo3Width);

	// max ammo count (all four kinds)
	STlib_initNum(&w_maxammo[0],
		StatusMaxAmmo0X,
		StatusMaxAmmo0Y,
		shortnum,
		&plyr->maxammo[0],
		&st_statusbaron,
		StatusMaxAmmo0Width);

	STlib_initNum(&w_maxammo[1],
		StatusMaxAmmo1X,
		StatusMaxAmmo1Y,
		shortnum,
		&plyr->maxammo[1],
		&st_statusbaron,
		StatusMaxAmmo1Width);

	STlib_initNum(&w_maxammo[2],
		StatusMaxAmmo2X,
		StatusMaxAmmo2Y,
		shortnum,
		&plyr->maxammo[2],
		&st_statusbaron,
		StatusMaxAmmo2Width);

	STlib_initNum(&w_maxammo[3],
		StatusMaxAmmo3X,
		StatusMaxAmmo3Y,
		shortnum,
		&plyr->maxammo[3],
		&st_statusbaron,
		StatusMaxAmmo3Width);
}

static dboolean st_stopped = true;

void ST_Start()
{
	if(raven) return SB_Start();

	if(!st_stopped)
		ST_Stop();
	ST_initData();
	ST_createWidgets();
	st_stopped = false;
}

static void ST_Stop()
{
	if(st_stopped)
		return;
	V_SetPalette(0);
	st_stopped = true;
}

void ST_Init()
{
	if(raven) return SB_Init();

	veryfirsttime = 0;
	ST_loadGraphics();
}

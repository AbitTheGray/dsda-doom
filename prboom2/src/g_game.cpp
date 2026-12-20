// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:  none
 *  The original Doom description was none, basically because this file
 *  has everything. This ties up the game logic, linking the menu and
 *  input code to the underlying game by creating & respawning players,
 *  building game tics, calling the underlying thing logic.
 */

#include <math.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>

#include <array>
#include <string_view>
#include <utility>
#ifdef _MSC_VER
#include <io.h>
#else
#include <unistd.h>
#endif

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "doomstat.hpp"
#include "d_net.hpp"
#include "f_finale.hpp"
#include "i_video.hpp"
#include "m_file.hpp"
#include "m_misc.hpp"
#include "m_menu.hpp"
#include "m_cheat.hpp"
#include "m_random.hpp"
#include "p_setup.hpp"
#include "p_saveg.hpp"
#include "p_tick.hpp"
#include "p_map.hpp"
#include "d_main.hpp"
#include "wi_stuff.hpp"
#include "hu_stuff.hpp"
#include "st_stuff.hpp"
#include "am_map.hpp"
#include "w_wad.hpp"
#include "r_main.hpp"
#include "r_draw.hpp"
#include "p_map.hpp"
#include "s_sound.hpp"
#include "s_advsound.hpp"
#include "dstrings.hpp"
#include "sounds.hpp"
#include "r_data.hpp"
#include "r_sky.hpp"
#include "d_deh.hpp"              // Ty 3/27/98 deh declarations
#include "p_inter.hpp"
#include "g_game.hpp"
#include "lprintf.hpp"
#include "i_main.hpp"
#include "i_system.hpp"
#include "smooth.hpp"
#include "r_fps.hpp"
#include "e6y.hpp"//e6y
#include "p_enemy.hpp"
#include "heretic/mn_menu.hpp"
#include "p_pspr.hpp"

#include "dsda.hpp"
#include "cpp/Util.hpp"

#include "dsda/aim.hpp"
#include "dsda/args.hpp"
#include "dsda/brute_force.hpp"
#include "dsda/build.hpp"
#include "dsda/configuration.hpp"
#include "dsda/console.hpp"
#include "dsda/death.hpp"
#include "dsda/demo.hpp"
#include "dsda/excmd.hpp"
#include "dsda/exdemo.hpp"
#include "dsda/features.hpp"
#include "dsda/key_frame.hpp"
#include "dsda/mapinfo.hpp"
#include "dsda/messenger.hpp"
#include "dsda/save.hpp"
#include "dsda/settings.hpp"
#include "dsda/input.hpp"
#include "dsda/map_format.hpp"
#include "dsda/mapinfo.hpp"
#include "dsda/mouse.hpp"
#include "dsda/options.hpp"
#include "dsda/pause.hpp"
#include "dsda/playback.hpp"
#include "dsda/skill_info.hpp"
#include "dsda/skip.hpp"
#include "dsda/time.hpp"
#include "dsda/tracker.hpp"
#include "dsda/split_tracker.hpp"
#include "dsda/utility.hpp"

// Allows use of HELP2 screen for PWADs under DOOM 1
int pwad_help2_check;

struct
{
	MobjType type;
	int speed[2];
} MonsterMissileInfo[] = {
	{MobjType::HereticImpball, {10, 20}},
	{MobjType::HereticMummyfx1, {9, 18}},
	{MobjType::HereticKnightaxe, {9, 18}},
	{MobjType::HereticRedaxe, {9, 18}},
	{MobjType::HereticBeastball, {12, 20}},
	{MobjType::HereticWizfx1, {18, 24}},
	{MobjType::HereticSnakeproA, {14, 20}},
	{MobjType::HereticSnakeproB, {14, 20}},
	{MobjType::HereticHeadfx1, {13, 20}},
	{MobjType::HereticHeadfx3, {10, 18}},
	{MobjType::HereticMntrfx1, {20, 26}},
	{MobjType::HereticMntrfx2, {14, 20}},
	{MobjType::HereticSrcrfx1, {20, 28}},
	{MobjType::HereticSor2fx1, {20, 28}},
	{MobjType::Null, {-1, -1}} // Terminator
};

// e6y
// It is signature for new savegame format with continuous numbering.
// Now it is not necessary to add a new level of compatibility in case
// of need to savegame format change from one minor version to another.
// The old format is still supported.
#define NEWFORMATSIG "\xff\xff\xff\xff"

static const byte* demobuffer; /* cph - only used for playback */
static int demolength;         // check for overrun (missing DemoMarker)

GameAction gameaction;
GameState gamestate;
dboolean in_game;
int gameskill;
int gameepisode;
int gamemap;
// CPhipps - moved *_loadgame vars here
static dboolean forced_loadgame = false;
static dboolean commandline_loadgame = false;
static dboolean load_via_cmd = false;

dboolean timingdemo; // if true, exit with report on completion
dboolean fastdemo;   // if true, run at full speed -- killough
dboolean nodrawers;  // for comparative timing purposes
static int starttime;       // for comparative timing purposes
dboolean deathmatch; // only if started as net death
dboolean netgame;    // only true if packets are broadcast
dboolean playeringame[MaxMaxPlayers];
player_t players[MaxMaxPlayers];
PClass PlayerClass[MaxMaxPlayers];
int upmove;
int consoleplayer; // player taking events and displaying
int displayplayer; // view being displayed
int gametic;
int boom_basetic; /* killough 9/29/98: for demo sync */
int true_basetic;
int totalkills, totallive, totalitems, totalsecret; // for intermission
dboolean demorecording;
wbstartstruct_t wminfo;         // parms for world map / intermission
dboolean haswolflevels = false; // jff 4/18/98 wolf levels present
int totalleveltimes;            // CPhipps - total time for all completed levels
int levels_completed;
int longtics;

dboolean coop_spawns;

// e6y
// There is a new command-line switch "-shorttics".
// This makes it possible to practice routes and tricks
// (e.g. glides, where this makes a significant difference)
// with the same mouse behaviour as when recording,
// but without having to be recording every time.
int shorttics;

// The level is restarted with what the player carries, instead of a pistol start (`G_RestartWithLoadout`).
static bool skill_loadout;

//
// controls (have defaults)
//

static constexpr int32_t SlowTurnTics = 6;
// phares: 180 degree reverse. A turn of 180 degrees is 32768 of the 65536 angleturn units; that does not fit in
// 16 bits, so it is stored as -32768, which is the same angle.
static constexpr int16_t QuickReverse = -32768;

static fixed_t forwardmove[2] = {0x19, 0x32};

// the largest forward or side move of a player: the running speed
[[nodiscard]]
static fixed_t MaxPlayerMove()
{
	return forwardmove[1];
}

static fixed_t sidemove[2] = {0x18, 0x28};
static fixed_t angleturn[3] = {640, 1280, 320}; // + slow turn
static fixed_t flyspeed[2] = {1 * 256, 3 * 256};

static int turnheld; // for accelerative turning

// Set to -1 or +1 to switch to the previous or next weapon.

static int next_weapon = 0;

// Used for prev/next weapon keys.

static const struct
{
	WeaponType weapon;
	WeaponType weapon_num;
} weapon_order_table[] = {
	{WeaponType::Fist, WeaponType::Fist},
	{WeaponType::Chainsaw, WeaponType::Fist},
	{WeaponType::Pistol, WeaponType::Pistol},
	{WeaponType::Shotgun, WeaponType::Shotgun},
	{WeaponType::Supershotgun, WeaponType::Shotgun},
	{WeaponType::Chaingun, WeaponType::Chaingun},
	{WeaponType::Missile, WeaponType::Missile},
	{WeaponType::Plasma, WeaponType::Plasma},
	{WeaponType::Bfg, WeaponType::Bfg}
};

// HERETIC_TODO: dynamically set these
// static const struct
// {
//     weapontype_t weapon;
//     weapontype_t weapon_num;
// } heretic_weapon_order_table[] = {
//     { wp_staff,       wp_staff },
//     { wp_gauntlets,   wp_staff },
//     { wp_goldwand,    wp_goldwand },
//     { wp_crossbow,    wp_crossbow },
//     { wp_blaster,     wp_blaster },
//     { wp_skullrod,    wp_skullrod },
//     { wp_phoenixrod,  wp_phoenixrod },
//     { wp_mace,        wp_mace },
//     { wp_beak,        wp_beak },
// };

// mouse values are used once
static int mousex;
static int mousey;
static int dclicktime;
static int dclickstate;
static int dclicks;
static int dclicktime2;
static int dclickstate2;
static int dclicks2;

static int left_analog_x;
static int left_analog_y;

// Game events info
static ButtonCode special_event; // Event triggered by local player, to send
static int savegameslot;           // Slot to load if gameaction == ga_loadgame
char savedescription[SaveDescriptionLength]; // Description to save in savegame if gameaction == ga_savegame

// heretic
#include "p_user.hpp"
#include "heretic/def.hpp"

static int inventoryTics;
static int lookheld;

static dboolean InventoryMoveLeft();
static dboolean InventoryMoveRight();
// end heretic

// hexen
#include "heretic/sb_bar.hpp"
#include "hexen/a_action.hpp"
#include "hexen/p_acs.hpp"
#include "hexen/sn_sonix.hpp"
#include "hexen/sv_save.hpp"

// Position indicator for cooperative net-play reborn
int RebornPosition;

leave_data_t leave_data;

static void G_DoTeleportNewMap();
static void Hexen_G_DoReborn(int playernum);
// end hexen

enum struct DoubleCarry : int32_t
{
	VertMouse,
	MouseX,
	MouseY,
	Count
};

static std::array<double, std::to_underlying(DoubleCarry::Count)> double_carry;

static int G_CarryDouble(DoubleCarry c, double value)
{
	int truncated_result;
	double true_result;

	true_result = double_carry[std::to_underlying(c)] + value;
	truncated_result = (int)true_result;
	double_carry[std::to_underlying(c)] = true_result - truncated_result;

	return truncated_result;
}

static void G_DoSaveGame(dboolean via_cmd);

//
// G_BuildTiccmd
// Builds a ticcmd from all of the available inputs
// or reads it from the demo buffer.
// If recording a demo, write it out
//
static inline signed char fudgef(signed char b)
{
	/*e6y
	static int c;
	if (!b || !demo_compatibility || longtics) return b;
	if (++c & 0x1f) return b;
	b |= 1; if (b>2) b-=2;*/
	return b;
}

void G_SetSpeed(dboolean reset)
{
	dsda_pclass_t* player_class;
	static dsda_pclass_t* last_player_class = nullptr;

	player_class = &pclass[players[consoleplayer].pclass];

	if(last_player_class == player_class && !reset)
		return;

	last_player_class = player_class;

	forwardmove[0] = player_class->forwardmove[0];
	forwardmove[1] = player_class->forwardmove[1];

	if(dsda_AlwaysSR50())
	{
		sidemove[0] = player_class->forwardmove[0];
		sidemove[1] = player_class->forwardmove[1];
	}
	else
	{
		sidemove[0] = player_class->sidemove[0];
		sidemove[1] = player_class->sidemove[1];
	}

	{
		int turbo_scale = dsda_TurboScale();

		if(turbo_scale)
		{
			forwardmove[0] = player_class->forwardmove[0] * turbo_scale / 100;
			forwardmove[1] = player_class->forwardmove[1] * turbo_scale / 100;
			sidemove[0] = sidemove[0] * turbo_scale / 100;
			sidemove[1] = sidemove[1] * turbo_scale / 100;

			if(forwardmove[0] > 127)
				forwardmove[0] = 127;

			if(forwardmove[1] > 127)
				forwardmove[1] = 127;

			if(sidemove[0] > 127)
				sidemove[0] = 127;

			if(sidemove[1] > 127)
				sidemove[1] = 127;
		}
	}
}

static dboolean WeaponSelectable(WeaponType weapon)
{
	if(heretic)
	{
		return weapon != WeaponType::Beak && players[consoleplayer].weaponowned[std::to_underlying(weapon)];
	}
	else if(hexen)
	{
		return weapon < WeaponType::HexenCount && players[consoleplayer].weaponowned[std::to_underlying(weapon)];
	}

	if(gamemode == GameMode::Shareware)
	{
		if(weapon == WeaponType::Plasma || weapon == WeaponType::Bfg)
			return false;
	}

	// Can't select the super shotgun in Doom 1.
	if(weapon == WeaponType::Supershotgun && gamemission == GameMission::Doom)
	{
		return false;
	}

	// Can't select a weapon if we don't own it.
	if(!players[consoleplayer].weaponowned[std::to_underlying(weapon)])
	{
		return false;
	}

	// Can't select the fist if we have the chainsaw, unless
	// we also have the berserk pack.
	if((demo_compatibility)
		&& weapon == WeaponType::Fist
		&& players[consoleplayer].weaponowned[std::to_underlying(WeaponType::Chainsaw)]
		&& !players[consoleplayer].powers[std::to_underlying(PowerType::Strength)])
	{
		return false;
	}

	return true;
}

static WeaponType G_NextWeapon(int direction)
{
	WeaponType weapon;
	int start_i, i, arrlen;

	// Find index in the table.
	if(players[consoleplayer].pendingweapon == WeaponType::Nochange)
	{
		weapon = players[consoleplayer].readyweapon;
	}
	else
	{
		weapon = players[consoleplayer].pendingweapon;
	}

	arrlen = sizeof(weapon_order_table) / sizeof(*weapon_order_table);
	for(i = 0; i < arrlen; i++)
	{
		if(weapon_order_table[i].weapon == weapon)
		{
			break;
		}
	}

	// Switch weapon. Don't loop forever.
	start_i = i;
	do
	{
		i += direction;
		i = (i + arrlen) % arrlen;
	}
	while(i != start_i && !WeaponSelectable(weapon_order_table[i].weapon));

	return weapon_order_table[i].weapon_num;
}

static double mouse_sensitivity_horiz;
static double mouse_sensitivity_vert;
static double mouse_sensitivity_mlook;
static double mouse_strafe_divisor;

void G_UpdateMouseSensitivity()
{
	double horizontal_sensitivity, fine_sensitivity;

	horizontal_sensitivity = dsda_IntConfig(ConfigId::MouseSensitivityHoriz);
	fine_sensitivity = dsda_IntConfig(ConfigId::FineSensitivity);

	mouse_sensitivity_horiz = horizontal_sensitivity + fine_sensitivity / 100;
	mouse_sensitivity_vert = dsda_IntConfig(ConfigId::MouseSensitivityVert);
	mouse_sensitivity_mlook = dsda_IntConfig(ConfigId::MouseSensitivityMlook);
	mouse_strafe_divisor = dsda_IntConfig(ConfigId::MovementMousestrafedivisor);
}

static void G_ResetMotion()
{
	mousex = mousey = 0;
	left_analog_x = left_analog_y = 0;
}

static void G_ConvertAnalogMotion(int speed, int* forward, int* side)
{
	if(left_analog_x || left_analog_y)
	{
		if(left_analog_x > sidemove[speed])
			left_analog_x = sidemove[speed];
		else if(left_analog_x < -sidemove[speed])
			left_analog_x = -sidemove[speed];

		if(left_analog_y > forwardmove[speed])
			left_analog_y = forwardmove[speed];
		else if(left_analog_y < -forwardmove[speed])
			left_analog_y = -forwardmove[speed];

		*forward += left_analog_y;
		*side += left_analog_x;
	}
}

void G_BuildTiccmd(ticcmd_t* cmd)
{
	int strafe;
	int bstrafe;
	int speed;
	int tspeed;
	int forward;
	int side;
	WeaponType newweapon; // phares
	dboolean strict_input;

	dsda_pclass_t* player_class = &pclass[players[consoleplayer].pclass];

	strict_input = dsda_StrictMode();

	G_SetSpeed(false);
	dsda_EvaluateSkipModeBuildTiccmd();

	memset(cmd, 0, sizeof(*cmd));

	if(demoplayback && demorecording)
	{
		G_ResetMotion();
		return;
	}

	strafe = dsda_InputActive(InputId::Strafe);
	//e6y: the "RUN" key inverts the autorun state
	speed = (dsda_InputActive(InputId::Speed) ? !dsda_AutoRun() : dsda_AutoRun()); // phares

	forward = side = 0;

	// use two stage accelerative turning on the keyboard
	if(dsda_InputActive(InputId::Turnright) || dsda_InputActive(InputId::Turnleft))
		++turnheld;
	else
		turnheld = 0;

	if(turnheld < SlowTurnTics)
		tspeed = 2; // slow turn
	else
		tspeed = speed;

	// turn 180 degrees in one keystroke?
	if(dsda_InputTickActivated(InputId::Reverse))
	{
		if(!strafe)
		{
			if(strict_input)
				Message::Add("180 key disabled by strict mode");
			else
				cmd->angleturn += QuickReverse;
		}
	}

	// let movement keys cancel each other out

	if(strafe)
	{
		if(dsda_InputActive(InputId::Turnright))
			side += sidemove[speed];
		if(dsda_InputActive(InputId::Turnleft))
			side -= sidemove[speed];
	}
	else
	{
		if(dsda_InputActive(InputId::Turnright))
			cmd->angleturn -= angleturn[tspeed];
		if(dsda_InputActive(InputId::Turnleft))
			cmd->angleturn += angleturn[tspeed];
	}

	if(dsda_InputActive(InputId::Forward))
		forward += forwardmove[speed];
	if(dsda_InputActive(InputId::Backward))
		forward -= forwardmove[speed];
	if(dsda_InputActive(InputId::Straferight))
		side += sidemove[speed];
	if(dsda_InputActive(InputId::Strafeleft))
		side -= sidemove[speed];

	if(raven)
	{
		int lspeed;
		int look, arti;
		int flyheight;

		look = arti = flyheight = 0;

		if(dsda_InputActive(InputId::Lookdown) || dsda_InputActive(InputId::Lookup))
		{
			++lookheld;
		}
		else
		{
			lookheld = 0;
		}
		if(lookheld < SlowTurnTics)
		{
			lspeed = 1;
		}
		else
		{
			lspeed = 2;
		}

		// Look up/down/center keys
		if(dsda_InputActive(InputId::Lookup))
		{
			look = lspeed;
		}
		if(dsda_InputActive(InputId::Lookdown))
		{
			look = -lspeed;
		}

		if(dsda_InputActive(InputId::Lookcenter))
		{
			look = ToCenter;
		}

		// Fly up/down/drop keys
		if(dsda_InputActive(InputId::Flyup))
		{
			flyheight = 5; // note that the actual flyheight will be twice this
		}
		if(dsda_InputActive(InputId::Flydown))
		{
			flyheight = -5;
		}
		if(dsda_InputActive(InputId::Flycenter))
		{
			flyheight = ToCenter;
			look = ToCenter;
		}

		// Use artifact key
		if(dsda_InputTickActivated(InputId::UseArtifact))
		{
			if(inventory)
			{
				players[consoleplayer].readyArtifact = static_cast<ArtiType>(players[consoleplayer].inventory[inv_ptr].type);
				inventory = false;
				cmd->arti = 0;
			}
			else
			{
				cmd->arti |= players[consoleplayer].inventory[inv_ptr].type & ArtiCommandArtifactMask;
			}
		}

		if(hexen)
		{
			if(dsda_InputActive(InputId::Jump))
			{
				cmd->arti |= std::to_underlying(ArtiCommandFlag::Jump);
			}

			if(mn_SuicideConsole)
			{
				cmd->arti |= std::to_underlying(ArtiCommandFlag::Suicide);
				mn_SuicideConsole = false;
			}

			if(!cmd->arti)
			{
				if(dsda_InputTickActivated(InputId::ArtiRing))
				{
					cmd->arti = std::to_underlying(ArtiType::HexenInvulnerability);
				}
				else if(dsda_InputTickActivated(InputId::ArtiQuartz) &&
					players[consoleplayer].mo &&
					players[consoleplayer].mo->health < maxhealth)
				{
					cmd->arti = std::to_underlying(ArtiType::HexenHealth);
				}
				else if(dsda_InputTickActivated(InputId::ArtiUrn))
				{
					cmd->arti = std::to_underlying(ArtiType::HexenSuperhealth);
				}
				else if(dsda_InputTickActivated(InputId::HexenArtiIncant))
				{
					cmd->arti = std::to_underlying(ArtiType::HexenHealingradius);
				}
				else if(dsda_InputTickActivated(InputId::HexenArtiSummon))
				{
					cmd->arti = std::to_underlying(ArtiType::HexenSummon);
				}
				else if(dsda_InputTickActivated(InputId::ArtiTorch))
				{
					cmd->arti = std::to_underlying(ArtiType::HexenTorch);
				}
				else if(dsda_InputTickActivated(InputId::ArtiMorph))
				{
					cmd->arti = std::to_underlying(ArtiType::HexenEgg);
				}
				else if(dsda_InputTickActivated(InputId::ArtiWings))
				{
					cmd->arti = std::to_underlying(ArtiType::HexenFly);
				}
				else if(dsda_InputTickActivated(InputId::HexenArtiDisk))
				{
					cmd->arti = std::to_underlying(ArtiType::HexenBlastradius);
				}
				else if(dsda_InputTickActivated(InputId::HexenArtiFlechette))
				{
					cmd->arti = std::to_underlying(ArtiType::HexenPoisonbag);
				}
				else if(dsda_InputTickActivated(InputId::HexenArtiBanishment))
				{
					cmd->arti = std::to_underlying(ArtiType::HexenTeleportother);
				}
				else if(dsda_InputTickActivated(InputId::HexenArtiBoots))
				{
					cmd->arti = std::to_underlying(ArtiType::HexenSpeed);
				}
				else if(dsda_InputTickActivated(InputId::HexenArtiKrater))
				{
					cmd->arti = std::to_underlying(ArtiType::HexenBoostmana);
				}
				else if(dsda_InputTickActivated(InputId::HexenArtiBracers))
				{
					cmd->arti = std::to_underlying(ArtiType::HexenBoostarmor);
				}
				else if(dsda_InputTickActivated(InputId::ArtiChaosdevice))
				{
					cmd->arti = std::to_underlying(ArtiType::HexenTeleport);
				}
			}
		}
		else
		{
			if(dsda_InputTickActivated(InputId::ArtiTome) && !cmd->arti
				&& !players[consoleplayer].powers[std::to_underlying(PowerType::WeaponLevel2)])
			{
				cmd->arti = std::to_underlying(ArtiType::TomeOfPower);
			}
			else if(dsda_InputTickActivated(InputId::ArtiQuartz) && !cmd->arti &&
				players[consoleplayer].mo &&
				players[consoleplayer].mo->health < maxhealth)
			{
				cmd->arti = std::to_underlying(ArtiType::Health);
			}
			else if(dsda_InputTickActivated(InputId::ArtiUrn) && !cmd->arti)
			{
				cmd->arti = std::to_underlying(ArtiType::SuperHealth);
			}
			else if(dsda_InputTickActivated(InputId::ArtiBomb) && !cmd->arti)
			{
				cmd->arti = std::to_underlying(ArtiType::Firebomb);
			}
			else if(dsda_InputTickActivated(InputId::ArtiRing) && !cmd->arti)
			{
				cmd->arti = std::to_underlying(ArtiType::Invulnerability);
			}
			else if(dsda_InputTickActivated(InputId::ArtiChaosdevice) && !cmd->arti)
			{
				cmd->arti = std::to_underlying(ArtiType::Teleport);
			}
			else if(dsda_InputTickActivated(InputId::ArtiShadowsphere) && !cmd->arti)
			{
				cmd->arti = std::to_underlying(ArtiType::Invisibility);
			}
			else if(dsda_InputTickActivated(InputId::ArtiWings) && !cmd->arti)
			{
				cmd->arti = std::to_underlying(ArtiType::Fly);
			}
			else if(dsda_InputTickActivated(InputId::ArtiTorch) && !cmd->arti)
			{
				cmd->arti = std::to_underlying(ArtiType::Torch);
			}
			else if(dsda_InputTickActivated(InputId::ArtiMorph) && !cmd->arti)
			{
				cmd->arti = std::to_underlying(ArtiType::Egg);
			}
		}

		if(players[consoleplayer].playerstate == PlayerState::Live && !dsda_FreeAim())
		{
			if(look < 0)
			{
				look += 16;
			}
			cmd->lookfly = look;
		}
		if(flyheight < 0)
		{
			flyheight += 16;
		}
		cmd->lookfly |= flyheight << 4;
	}

	if(dsda_AllowJumping())
	{
		if(!hexen && dsda_InputActive(InputId::Jump))
		{
			dsda_QueueExCmdJump();
		}
	}

	if(players[consoleplayer].mo && players[consoleplayer].mo->pitch && !dsda_FreeAim())
		dsda_QueueExCmdLook(k_ExCmdLookReset);

	if(dsda_FreeAim())
	{
		short look;

		look = mlooky;

		if(look)
		{
			if(players[consoleplayer].mo && !V_IsOpenGLMode())
			{
				int target_look = players[consoleplayer].mo->pitch + (look << 16);

				if(target_look < (int)raven_angle_up_limit)
					look = (raven_angle_up_limit - players[consoleplayer].mo->pitch) >> 16;

				if(target_look > (int)raven_angle_down_limit)
					look = (raven_angle_down_limit - players[consoleplayer].mo->pitch) >> 16;
			}

			dsda_QueueExCmdLook(look);
		}
	}

	// Track freelook status
	if(dsda_ExCmdDemo() && dsda_IntConfig(ConfigId::Freelook))
		dsda_QueueExCmdFreeLook();

	if(dsda_InputActive(InputId::Fire))
		cmd->buttons |= ButtonCode::Attack;

	if(dsda_InputActive(InputId::Use) || dsda_InputTickActivated(InputId::Use))
	{
		cmd->buttons |= ButtonCode::Use;
		// clear double clicks if hit use button
		dclicks = 0;
	}

	{
		static dboolean done_autoswitch = false;

		if(!players[consoleplayer].attackdown)
		{
			done_autoswitch = false;
		}

		// Toggle between the top 2 favorite weapons.                   // phares
		// If not currently aiming one of these, switch to              // phares
		// the favorite. Only switch if you possess the weapon.         // phares

		// killough 3/22/98:
		//
		// Perform automatic weapons switch here rather than in p_pspr.c,
		// except in demo_compatibility mode.
		//
		// killough 3/26/98, 4/2/98: fix autoswitch when no weapons are left

		// Make Boom insert only a single weapon change command on autoswitch.
		if(
			(
				!demo_compatibility &&
				players[consoleplayer].attackdown && // killough
				!P_CheckAmmo(&players[consoleplayer]) &&
				(
					(
						(
							dsda_SwitchWhenAmmoRunsOut() ||
							boom_weapon_state_injection
						) &&
						!done_autoswitch
					) || (
						(cmd->buttons & ButtonCode::Attack) != ButtonCode{} &&
						players[consoleplayer].pendingweapon == WeaponType::Nochange
					)
				)
			) || (!hexen && dsda_InputActive(InputId::Toggleweapon))
		)
		{
			done_autoswitch = true;
			boom_weapon_state_injection = false;
			newweapon = P_SwitchWeapon(&players[consoleplayer]); // phares
		}
		else
		{
			// phares 02/26/98: Added gamemode checks
			if(next_weapon && players[consoleplayer].morphTics == 0)
			{
				newweapon = G_NextWeapon(next_weapon);
			}
			else if(hexen)
			{
				newweapon =
					dsda_InputActive(InputId::Weapon1)
					? WeaponType::First
					: // killough 5/2/98: reformatted
					dsda_InputActive(InputId::Weapon2)
					? WeaponType::Second
					: dsda_InputActive(InputId::Weapon3)
					? WeaponType::Third
					: dsda_InputActive(InputId::Weapon4)
					? WeaponType::Fourth
					: WeaponType::Nochange;
			}
			else
			{
				// HERETIC_TODO: fix this
				newweapon =
					dsda_InputTickActivated(InputId::Weapon1)
					? WeaponType::Fist
					: // killough 5/2/98: reformatted
					dsda_InputTickActivated(InputId::Weapon2)
					? WeaponType::Pistol
					: dsda_InputTickActivated(InputId::Weapon3)
					? WeaponType::Shotgun
					: dsda_InputTickActivated(InputId::Weapon4)
					? WeaponType::Chaingun
					: dsda_InputTickActivated(InputId::Weapon5)
					? WeaponType::Missile
					: dsda_InputTickActivated(InputId::Weapon6) && gamemode != GameMode::Shareware
					? WeaponType::Plasma
					: dsda_InputTickActivated(InputId::Weapon7) && gamemode != GameMode::Shareware
					? WeaponType::Bfg
					: dsda_InputTickActivated(InputId::Weapon8)
					? WeaponType::Chainsaw
					: (!demo_compatibility && dsda_InputTickActivated(InputId::Weapon9) && gamemode == GameMode::Commercial)
					? WeaponType::Supershotgun
					: WeaponType::Nochange;
			}

			// killough 3/22/98: For network and demo consistency with the
			// new weapons preferences, we must do the weapons switches here
			// instead of in p_user.c. But for old demos we must do it in
			// p_user.c according to the old rules. Therefore demo_compatibility
			// determines where the weapons switch is made.

			// killough 2/8/98:
			// Allow user to switch to fist even if they have chainsaw.
			// Switch to fist or chainsaw based on preferences.
			// Switch to shotgun or SSG based on preferences.

			if(!demo_compatibility)
			{
				const player_t* player = &players[consoleplayer];

				// only select chainsaw from '1' if it's owned, it's
				// not already in use, and the player prefers it or
				// the fist is already in use, or the player does not
				// have the berserker strength.

				if(newweapon == WeaponType::Fist && player->weaponowned[std::to_underlying(WeaponType::Chainsaw)] &&
					player->readyweapon != WeaponType::Chainsaw &&
					(player->readyweapon == WeaponType::Fist ||
						!player->powers[std::to_underlying(PowerType::Strength)] ||
						P_WeaponPreferred(WeaponType::Chainsaw, WeaponType::Fist)))
					newweapon = WeaponType::Chainsaw;

				// Select SSG from '3' only if it's owned and the player
				// does not have a shotgun, or if the shotgun is already
				// in use, or if the SSG is not already in use and the
				// player prefers it.

				if(newweapon == WeaponType::Shotgun && gamemode == GameMode::Commercial &&
					player->weaponowned[std::to_underlying(WeaponType::Supershotgun)] &&
					(!player->weaponowned[std::to_underlying(WeaponType::Shotgun)] ||
						player->readyweapon == WeaponType::Shotgun ||
						(player->readyweapon != WeaponType::Supershotgun &&
							P_WeaponPreferred(WeaponType::Supershotgun, WeaponType::Shotgun))))
					newweapon = WeaponType::Supershotgun;
			}
		}
	}

	next_weapon = 0;

	if(newweapon != WeaponType::Nochange && players[consoleplayer].chickenTics == 0)
	{
		cmd->buttons |= ButtonCode::Change;
		cmd->buttons |= static_cast<ButtonCode>(std::to_underlying(newweapon) << std::to_underlying(ButtonCode::WeaponShift));
	}

	// mouse

	if(dsda_IntConfig(ConfigId::MouseDoubleclickAsUse))
	{
		//e6y
		// forward double click
		if(dsda_InputMouseBActive(InputId::Forward) != dclickstate && dclicktime > 1)
		{
			dclickstate = dsda_InputMouseBActive(InputId::Forward);
			if(dclickstate)
				dclicks++;
			if(dclicks == 2)
			{
				cmd->buttons |= ButtonCode::Use;
				dclicks = 0;
			}
			else
				dclicktime = 0;
		}
		else if(++dclicktime > 20)
		{
			dclicks = 0;
			dclickstate = 0;
		}

		// strafe double click
		bstrafe = dsda_InputMouseBActive(InputId::Strafe) || dsda_InputJoyBActive(InputId::Strafe);
		if(bstrafe != dclickstate2 && dclicktime2 > 1)
		{
			dclickstate2 = bstrafe;
			if(dclickstate2)
				dclicks2++;
			if(dclicks2 == 2)
			{
				cmd->buttons |= ButtonCode::Use;
				dclicks2 = 0;
			}
			else
				dclicktime2 = 0;
		}
		else if(++dclicktime2 > 20)
		{
			dclicks2 = 0;
			dclickstate2 = 0;
		}
	}

	if(dsda_VertMouse())
	{
		forward += mousey;
	}

	dsda_ApplyQuickstartMouseCache(&mousex);

	if(strafe)
	{
		static double mousestrafe_carry = 0;
		int delta;
		double true_delta;

		true_delta = mousestrafe_carry +
			(double)mousex / mouse_strafe_divisor;

		delta = (int)true_delta;
		delta = (delta / 2) * 2;
		mousestrafe_carry = true_delta - delta;

		side += delta;
		side = (side / 2) * 2; // only even values are possible
	}
	else
		cmd->angleturn -= mousex; /* mead now have enough dynamic range 2-10-00 */

	G_ConvertAnalogMotion(speed, &forward, &side);

	if(!walkcamera.type || menuactive != MenuActive::Inactive) //e6y
		G_ResetMotion();

	if(forward > MaxPlayerMove())
		forward = MaxPlayerMove();
	else if(forward < -MaxPlayerMove())
		forward = -MaxPlayerMove();

	if(side > MaxPlayerMove())
		side = MaxPlayerMove();
	else if(side < -MaxPlayerMove())
		side = -MaxPlayerMove();

	//e6y
	if(dsda_AlwaysSR50())
	{
		if(!speed)
		{
			if(side > player_class->forwardmove[0])
				side = player_class->forwardmove[0];
			else if(side < -player_class->forwardmove[0])
				side = -player_class->forwardmove[0];
		}
		else if(!dsda_IntConfig(ConfigId::MovementStrafe50onturns) && !strafe && cmd->angleturn)
		{
			if(side > player_class->sidemove[1])
				side = player_class->sidemove[1];
			else if(side < -player_class->sidemove[1])
				side = -player_class->sidemove[1];
		}
	}

	if(players[consoleplayer].powers[std::to_underlying(PowerType::Speed)] && !players[consoleplayer].morphTics)
	{
		// Adjust for a player with a speed artifact
		forward = (3 * forward) >> 1;
		side = (3 * side) >> 1;
	}

	if(stroller) side = 0;

	cmd->forwardmove += fudgef((signed char)forward);
	cmd->sidemove += side;

	if((demorecording && !longtics) || shorttics)
	{
		// Chocolate Doom Mouse Behaviour
		// Don't discard mouse delta even if value is too small to
		// turn the player this tic
		if(dsda_IntConfig(ConfigId::MouseCarrytics))
		{
			static signed short carry = 0;
			signed short desired_angleturn = cmd->angleturn + carry;
			cmd->angleturn = (desired_angleturn + 128) & 0xff00;
			carry = desired_angleturn - cmd->angleturn;
		}

		cmd->angleturn = (((cmd->angleturn + 128) >> 8) << 8);
	}

	upmove = 0;
	if(dsda_InputActive(InputId::Flyup))
		upmove += flyspeed[speed];
	if(dsda_InputActive(InputId::Flydown))
		upmove -= flyspeed[speed];

	// CPhipps - special events (game new/load/save/pause)
	if((special_event & ButtonCode::Special) != ButtonCode{})
	{
		cmd->buttons = static_cast<ButtonCode>(special_event);
		special_event = static_cast<ButtonCode>(0);
	}

	dsda_PopExCmdQueue(cmd);

	if(!dsda_StrictMode())
	{
		if(leveltime == 0 && totalleveltimes == 0)
		{
			dsda_arg_t* arg;

			arg = dsda_Arg(ArgId::FirstInput);
			if(arg->found)
			{
				dsda_TrackFeature(FeatureFlag::Buildzero);

				cmd->forwardmove = (signed char)arg->value.v_int_array[0];
				cmd->sidemove = (signed char)arg->value.v_int_array[1];
				cmd->angleturn = (signed short)(arg->value.v_int_array[2] << 8);

				dsda_JoinDemoCmd(cmd);
			}
		}
	}
}

static void G_SetInitialHealth(player_t* p)
{
	p->health = initial_health; // Ty 03/12/98 - use dehacked values
}

static void G_SetInitialInventory(player_t* p)
{
	int i;

	if(hexen)
	{
		p->readyweapon = p->pendingweapon = WeaponType::First;
		p->weaponowned[std::to_underlying(WeaponType::First)] = true;
	}
	else
	{
		p->readyweapon = p->pendingweapon = static_cast<WeaponType>(g_wp_pistol);
		p->weaponowned[g_wp_fist] = true;
		p->weaponowned[g_wp_pistol] = true;
		if(heretic)
			p->ammo[std::to_underlying(AmmoType::GoldWand)] = 50;
		else
			p->ammo[std::to_underlying(AmmoType::Clip)] = initial_bullets; // Ty 03/12/98 - use dehacked values
	}

	for(i = 0; i < std::to_underlying(AmmoType::Count); i++)
		p->maxammo[i] = maxammo[i];
}

static void G_ResetHealth(player_t* p)
{
	G_SetInitialHealth(p);
}

static void G_ResetInventory(player_t* p)
{
	memset(p->armorpoints, 0, sizeof(p->armorpoints));
	p->armortype = 0;
	memset(p->powers, 0, sizeof(p->powers));
	memset(p->cards, 0, sizeof(p->cards));
	p->backpack = false;
	memset(p->weaponowned, 0, sizeof(p->weaponowned));
	memset(p->ammo, 0, sizeof(p->ammo));

	// readyweapon, pendingweapon, maxammo handled here
	G_SetInitialInventory(p);
}

//
// G_DoLoadLevel
//

static void G_DoLoadLevel()
{
	int i;

	// Set the sky map.
	// First thing, we have a dummy sky texture name,
	//  a flat. The data is in the WAD only because
	//  we look for an actual index, instead of simply
	//  setting one.

	skyflatnum = R_FlatNumForName(g_skyflatname);
	skytexture = dsda_SkyTexture();
	R_SetFloorNum(&grnrock, dsda_BorderTexture());

	// [RH] Set up details about sky rendering
	R_InitSkyMap();

	dsda_InitMessenger();

	levelstarttic = gametic; // for time calculation

	if(!demo_compatibility && !mbf_features) // killough 9/29/98
		boom_basetic = gametic;

	if(wipegamestate == GameState::Level)
		wipegamestate = static_cast<GameState>(-1); // force a wipe

	gamestate = GameState::Level;

	for(i = 0; i < g_maxplayers; i++)
	{
		// TODO: possible "reset inventory/health" mapinfo flag
		if(playeringame[i] && players[i].playerstate == PlayerState::Dead)
			players[i].playerstate = PlayerState::Reborn;
		memset(players[i].frags, 0, sizeof(players[i].frags));
	}

	// automatic pistol start when advancing from one level to the next
	if(pistolstart && !skill_loadout)
		if(allow_incompatibility)
			G_PlayerReborn(0);

	// Custom Skill - Reset Pistol Start from Loadout
	skill_loadout = false;

	// Forget the sector node pools: P_SetupLevel frees the level memory they are in (Z_FreeLevel).
	P_FreeSecNodeList();

	if(map_format.sndseq)
		SN_StopAllSequences();

	P_SetupLevel(gameepisode, gamemap, gameskill);
	if(!demoplayback)                  // Don't switch views if playing a demo
		displayplayer = consoleplayer; // view the guy you are playing
	gameaction = GameAction::Nothing;

	// clear cmd building stuff
	dsda_InputFlush();
	G_ResetMotion();
	mlooky = 0; //e6y
	special_event = static_cast<ButtonCode>(0);
	dsda_ResetPauseMode();
	dsda_ResetExCmdQueue();

	if(dsda_BuildMode() || dsda_StartInBuildMode())
		dsda_EnterBuildMode();

	// killough 5/13/98: in case netdemo has consoleplayer other than green
	ST_Start();
	HU_Start();

	// The border texture can change between maps, which must queue a backscreen fill
	{

		static int old_grnrock = -1;

		if(old_grnrock != grnrock.lumpnum)
		{
			old_grnrock = grnrock.lumpnum;
			D_MustFillBackScreen();
		}
	}

	// killough: make -timedemo work on multilevel demos
	// Move to end of function to minimize noise -- killough 2/22/98:

	if(timingdemo)
	{
		static int first = 1;
		if(first)
		{
			starttime = dsda_GetTickRealTime();
			first = 0;
		}
	}
}

//
// G_Responder
// Get info needed to make ticcmd_ts for the players.
//

dboolean G_Responder(event_t* ev)
{
	if(
		gamestate == GameState::Level && (
			HU_Responder(ev) ||
			ST_Responder(ev) ||
			AM_Responder(ev)
		)
	)
		return true;

	if(dsda_IntConfig(ConfigId::PlaybackMouseControls) &&
		demoplayback && !timingdemo && dsda_InputActivated(InputId::Fire))
	{
		int x;

		if(HU_MouseOnDemoProgressBar(&x))
		{
			dsda_JumpToLogicTic(demo_tics_count * x / viewport_rect.w);
			return true;
		}
	}

	// allow spy mode changes even during the demo
	// killough 2/22/98: even during DM demo
	//
	// killough 11/98: don't autorepeat spy mode switch
	if(dsda_InputActivated(InputId::Spy) &&
		netgame && (demoplayback || !deathmatch) &&
		gamestate == GameState::Level)
	{
		do // spy mode
			if(++displayplayer >= g_maxplayers)
				displayplayer = 0;
		while(!playeringame[displayplayer] && displayplayer != consoleplayer);

		ST_Start(); // killough 3/7/98: switch status bar views too
		HU_Start();
		S_UpdateSounds();
		R_ActivateSectorInterpolations();
		R_SmoothPlaying_Reset(nullptr);
		return true;
	}

	// any other key pops up menu if in demos
	//
	// killough 8/2/98: enable automap in -timedemo demos
	//
	// killough 9/29/98: make any key pop up menu regardless of
	// which kind of demo, and allow other events during playback

	if(gameaction == GameAction::Nothing && (demoplayback || gamestate == GameState::Demoscreen))
	{
		// killough 9/29/98: allow user to pause demos during playback
		if(dsda_InputActivated(InputId::Pause))
		{
			dsda_TogglePauseMode(PauseMode::Playback);
			if(dsda_Paused())
				S_PauseSound();
			else
				S_ResumeSound();
			return true;
		}
	}

	if(dsda_BuildResponder(ev))
		return true;

	// If the next/previous weapon keys are pressed, set the next_weapon
	// variable to change weapons when the next ticcmd is generated.
	if(dsda_InputActivated(InputId::Prevweapon))
	{
		next_weapon = -1;
	}
	else if(dsda_InputActivated(InputId::Nextweapon))
	{
		next_weapon = 1;
	}

	if(dsda_InputActivated(InputId::Invleft))
	{
		return InventoryMoveLeft();
	}
	if(dsda_InputActivated(InputId::Invright))
	{
		return InventoryMoveRight();
	}

	if(dsda_InputActivated(InputId::Pause))
	{
		special_event = static_cast<ButtonCode>(std::to_underlying(ButtonCode::Special) | (std::to_underlying(ButtonCode::Pause) & std::to_underlying(ButtonCode::SpecialMask)));
		return true;
	}

	// Events that make it here should reach into the game logic
	dsda_InputTrackGameEvent(ev);

	switch(ev->type)
	{
		case EventType::KeyDown:
			return true; // eat key down events

		case EventType::MouseMotion:
		{
			double value;

			dsda_WatchMouseEvent();

			value = mouse_sensitivity_horiz * AccelerateMouse(ev->data1.i);
			mousex += G_CarryDouble(DoubleCarry::MouseX, value);
			if(dsda_FreeAim())
			{
				value = mouse_sensitivity_mlook * AccelerateMouse(ev->data2.i);
				if(dsda_IntConfig(ConfigId::MovementMouseinvert))
					mlooky += G_CarryDouble(DoubleCarry::MouseY, value);
				else
					mlooky -= G_CarryDouble(DoubleCarry::MouseY, value);
			}
			else
			{
				value = mouse_sensitivity_vert * AccelerateMouse(ev->data2.i) / 8;
				mousey += G_CarryDouble(DoubleCarry::VertMouse, value);
			}

			return true; // eat events
		}

		case EventType::MoveAnalog:
			dsda_WatchGameControllerEvent();

			left_analog_x = dsda_StrictMode() ? lroundf(ev->data1.f * 0.5f) * 2 : ev->data1.f;
			left_analog_y = ev->data2.f;
			return true; // eat events

		case EventType::LookAnalog:
			dsda_WatchGameControllerEvent();

			mousex += AccelerateAnalog(ev->data1.f);
			if(dsda_FreeAim())
			{
				if(dsda_IntConfig(ConfigId::InvertAnalogLook))
					mlooky += AccelerateAnalog(ev->data2.f);
				else
					mlooky -= AccelerateAnalog(ev->data2.f);
			}
			return true; // eat events

		default:
			break;
	}
	return false;
}

//
// G_Ticker
// Make ticcmd_ts for the players.
//

void G_Ticker()
{
	int i;
	int entry_leveltime;
	PauseMode pause_mask;
	dboolean advance_frame = false;
	static GameState prevgamestate;

	entry_leveltime = leveltime;

	// CPhipps - player colour changing
	if(!demoplayback && mapcolor.plyr[consoleplayer] != mapcolor.me)
	{
		// Changed my multiplayer colour - Inform the whole game
		G_ChangedPlayerColour(consoleplayer, mapcolor.me);
	}
	P_MapStart();
	// do player reborns if needed
	for(i = 0; i < g_maxplayers; i++)
		if(playeringame[i] && players[i].playerstate == PlayerState::Reborn)
			G_DoReborn(i);
	P_MapEnd();

	// do things to change the game state
	while(gameaction != GameAction::Nothing)
	{
		switch(gameaction)
		{
			case GameAction::LoadLevel:
				// force players to be initialized on level reload
				if(!hexen && !skill_loadout)
					for(i = 0; i < g_maxplayers; i++)
						players[i].playerstate = PlayerState::Reborn;
				G_DoLoadLevel();
				break;
			case GameAction::NewGame:
				G_DoNewGame();
				break;
			case GameAction::LoadGame:
				G_DoLoadGame();
				break;
			case GameAction::PlayDemo:
				G_DoPlayDemo();
				break;
			case GameAction::Completed:
				G_DoCompleted();
				break;
			case GameAction::Victory:
				F_StartFinale();
				break;
			case GameAction::WorldDone:
				G_DoWorldDone();
				break;
			case GameAction::LeaveMap:
				G_DoTeleportNewMap();
				break;
			case GameAction::Nothing:
				break;
		}
	}

	dsda_EvaluateSkipModeGTicker();

	if(!dsda_SkipMode() && gamestate == GameState::Level)
	{
		DO_ONCE
			dsda_arg_t* arg;

			arg = dsda_Arg(ArgId::Command);
			if(arg->found)
				dsda_InterpretConsoleCommands(arg->value.v_string, false, true);
		END_ONCE
	}

	if(dsda_BruteForce())
		dsda_EvaluateBruteForce();

	if(dsda_BuildMode())
		dsda_RefreshBuildMode();

	if(dsda_AdvanceFrame())
	{
		advance_frame = true;
		pause_mask = dsda_MaskPause();
	}
	else if(dsda_BuildMode() &&
		dsda_BruteForceEnded() &&
		dsda_Flag(ArgId::QuitAfterBruteForce))
	{
		I_SafeExit(0);
	}

	if(dsda_PausedOutsideDemo())
	{
		boom_basetic++; // For revenant tracers and RNG -- we must maintain sync
		true_basetic++;
	}
	else
	{
		int buf = gametic % BackupTics;

		if(!timingdemo)
		{
			dsda_UpdateAutoKeyFrames();
			dsda_UpdateAutoSaves();

			if(demoplayback)
				dsda_UpdatePlaybackKeyFrames();
		}

		if(dsda_BruteForce())
		{
			dsda_UpdateBruteForce();
			dsda_RemovePauseMode(PauseMode::BuildMode);
		}

		for(i = 0; i < g_maxplayers; i++)
		{
			if(playeringame[i])
			{
				ticcmd_t* cmd = &players[i].cmd;

				memcpy(cmd, &local_cmds[i][buf], sizeof *cmd);

				if(dsda_BuildMode())
					dsda_ReadBuildCmd(cmd);

				if(dsda_PendingJoin())
					dsda_JoinDemoCmd(cmd);

				if(demoplayback)
					dsda_TryPlaybackOneTick(cmd);

				if(demorecording)
					G_WriteDemoTiccmd(cmd);
			}
		}

		dsda_InputFlushTick();
		dsda_WatchCommand();

		// check for special buttons
		for(i = 0; i < g_maxplayers; i++)
		{
			if(playeringame[i])
			{
				if((players[i].cmd.buttons & ButtonCode::Special) != ButtonCode{})
				{
					switch(ButtonSpecial(players[i].cmd.buttons))
					{
						case ButtonCode::Pause:
							dsda_TogglePauseMode(PauseMode::Command);
							if(dsda_Paused())
								S_PauseSound();
							else
								S_ResumeSound();
							break;
					}
					if(!raven) players[i].cmd.buttons = static_cast<ButtonCode>(0);
				}

				if(dsda_AllowExCmd())
				{
					excmd_t* ex = &players[i].cmd.ex;

					if((ex->actions & ExCmdAction::Save) != ExCmdAction{})
					{
						savegameslot = ex->save_slot;
						G_DoSaveGame(true);
					}

					if((ex->actions & ExCmdAction::Load) != ExCmdAction{})
					{
						savegameslot = ex->load_slot;
						gameaction = GameAction::LoadGame;
						forced_loadgame = true;
						commandline_loadgame = false;
						load_via_cmd = true;
						R_SmoothPlaying_Reset(nullptr);
					}

					if((ex->actions & ExCmdAction::God) != ExCmdAction{})
					{
						M_CheatGod();
					}

					if((ex->actions & ExCmdAction::NoClip) != ExCmdAction{})
					{
						M_CheatNoClip();
					}

					// Always track Freelook
					if(dsda_ExCmdDemo())
						dsda_UpdateIntConfig(ConfigId::Freelook, (ex->actions & ExCmdAction::FreeLook) != ExCmdAction{}, false);
				}
			}
		}

		// turn inventory off after a certain amount of time
		if(inventory && !(--inventoryTics))
		{
			players[consoleplayer].readyArtifact =
				static_cast<ArtiType>(players[consoleplayer].inventory[inv_ptr].type);
			inventory = false;
		}

		dsda_DisplayNotifications();
	}

	// cph - if the gamestate changed, we may need to clean up the old gamestate
	if(gamestate != prevgamestate)
	{
		switch(prevgamestate)
		{
			case GameState::Level:
				break;
			case GameState::Intermission:
				WI_End();
			default:
				break;
		}
		prevgamestate = gamestate;
	}

	// e6y
	// do nothing if a pause has been pressed during playback
	// pausing during intermission can cause desynchs without that
	if(dsda_PausedOutsideDemo() && gamestate != GameState::Level)
		return;

	// do main actions
	switch(gamestate)
	{
		case GameState::Level:
			P_Ticker();
			P_WalkTicker();
			mlooky = 0;
			AM_Ticker();
			ST_Ticker();
			HU_Ticker();
			break;

		case GameState::Intermission:
			WI_Ticker();
			break;

		case GameState::Finale:
			F_Ticker();
			break;

		case GameState::Demoscreen:
			D_PageTicker();
			break;

		case GameState::Default:
			break;
	}

	if(leveltime == entry_leveltime)
		S_StopSoundLoops();

	if(advance_frame)
		dsda_UnmaskPause(pause_mask);
}

//
// PLAYER STRUCTURE FUNCTIONS
// also see P_SpawnPlayer in P_Things
//

//
// G_PlayerFinishLevel
// Can when a player completes a level.
//

typedef struct
{
	int flight_carryover;
	dboolean set_one_artifact;
	int use_flight_artifact;
	int use_flight_count;
	dboolean remove_cards;
} finish_level_behaviour_t;

static void G_FinishLevelBehaviour(finish_level_behaviour_t* flb, player_t* p)
{
	dboolean different_cluster;

	different_cluster = (dsda_MapCluster(gamemap) != dsda_MapCluster(leave_data.map));

	if(hexen && !deathmatch && !different_cluster)
		flb->flight_carryover = p->powers[std::to_underlying(PowerType::Flight)];
	else
		flb->flight_carryover = 0;

	flb->set_one_artifact = heretic;

	if(heretic && !deathmatch)
	{
		flb->use_flight_artifact = std::to_underlying(ArtiType::Fly);
		flb->use_flight_count = 16;
	}
	else if(hexen && !deathmatch && different_cluster)
	{
		flb->use_flight_artifact = std::to_underlying(ArtiType::HexenFly);
		flb->use_flight_count = 25;
	}
	else
	{
		flb->use_flight_artifact = std::to_underlying(ArtiType::None);
		flb->use_flight_count = 0;
	}

	flb->remove_cards = (!hexen || different_cluster);
}

static void G_PlayerFinishLevel(int player)
{
	int i;
	player_t* p = &players[player];
	finish_level_behaviour_t flb;

	G_FinishLevelBehaviour(&flb, p);

	if(flb.set_one_artifact)
	{
		for(i = 0; i < p->inventorySlotNum; i++)
		{
			p->inventory[i].count = 1;
		}
		p->artifactCount = p->inventorySlotNum;
	}

	if(flb.use_flight_artifact)
	{
		for(i = 0; i < flb.use_flight_count; i++)
		{
			if(hexen)
				p->powers[std::to_underlying(PowerType::Flight)] = 0;

			P_PlayerUseArtifact(p, static_cast<ArtiType>(flb.use_flight_artifact));
		}
	}

	if(p->chickenTics || p->morphTics)
	{
		p->readyweapon = static_cast<WeaponType>(p->mo->special1.i); // Restore weapon
		p->chickenTics = 0;
		p->morphTics = 0;
	}

	p->lookdir = 0;
	p->rain1 = nullptr;
	p->rain2 = nullptr;

	if(!hexen || (hexen && dsda_MapCluster(gamemap) != dsda_MapCluster(leave_data.map)))
		p->ravenkeys = 0;

	memset(p->powers, 0, sizeof p->powers);
	if(flb.flight_carryover)
		p->powers[std::to_underlying(PowerType::Flight)] = flb.flight_carryover;

	if(flb.remove_cards)
		memset(p->cards, 0, sizeof p->cards);

	// TODO: need to understand the life cycle of p->mo in hexen
	if(hexen)
		p->mo->flags -= MobjFlag::Shadow; // Remove invisibility
	else
		p->mo = nullptr; // cph - this is zone-allocated so it's gone

	p->extralight = 0;    // cancel gun flashes
	p->fixedcolormap = 0; // cancel ir gogles
	p->damagecount = 0;   // no palette changes
	p->bonuscount = 0;
	p->poisoncount = 0;

	if(p == &players[consoleplayer])
	{
		SB_Start(); // refresh the status bar
	}
}

// CPhipps - G_SetPlayerColour
// Player colours stuff
//
// G_SetPlayerColour

#include "r_draw.hpp"

void G_ChangedPlayerColour(int pn, int cl)
{
	int i;

	if(!netgame) return;

	mapcolor.plyr[pn] = cl;

	// Rebuild colour translation tables accordingly
	R_InitTranslationTables();
	// Change translations on existing player mobj's
	for(i = 0; i < g_maxplayers; i++)
	{
		if((gamestate == GameState::Level) && playeringame[i] && (players[i].mo != nullptr))
		{
			players[i].mo->flags -= MobjFlag::Translation;
			players[i].mo->flags |= MobjTranslationFlags(playernumtotrans[i]);
		}
	}
}

//
// G_PlayerReborn
// Called after a player dies
// almost everything is cleared and initialized
//

void G_PlayerReborn(int player)
{
	player_t* p;
	int frags[MaxMaxPlayers];
	int killcount;
	int itemcount;
	int secretcount;
	int maxkilldiscount; //e6y
	unsigned int worldTimer;

	memcpy(frags, players[player].frags, sizeof frags);
	killcount = players[player].killcount;
	itemcount = players[player].itemcount;
	secretcount = players[player].secretcount;
	maxkilldiscount = players[player].maxkilldiscount; //e6y
	worldTimer = players[player].worldTimer;

	p = &players[player];

	// killough 3/10/98,3/21/98: preserve cheats across idclev
	{
		const CheatFlag cheats = p->cheats;
		memset(p, 0, sizeof(*p));
		p->cheats = cheats;
	}

	memcpy(players[player].frags, frags, sizeof(players[player].frags));
	players[player].killcount = killcount;
	players[player].itemcount = itemcount;
	players[player].secretcount = secretcount;
	players[player].maxkilldiscount = maxkilldiscount; //e6y
	players[player].worldTimer = worldTimer;
	players[player].pclass = PlayerClass[player];

	p->usedown = p->attackdown = true; // don't do anything immediately
	p->playerstate = PlayerState::Live;

	G_SetInitialHealth(p);
	G_SetInitialInventory(p);

	p->lookdir = 0;
	localQuakeHappening[player] = false;
	if(p == &players[consoleplayer])
	{
		SB_Start();  // refresh the status bar
		inv_ptr = 0; // reset the inventory pointer
		curpos = 0;
	}

	levels_completed = 0;
}

//
// G_CheckSpot
// Returns false if the player cannot be respawned
// at the given mapthing_t spot
// because something is occupying it
//

static dboolean G_CheckSpot(int playernum, mapthing_t* mthing)
{
	fixed_t x, y;
	sector_t* sec;
	int i;

	if(!players[playernum].mo)
	{
		// first spawn of level, before corpses
		for(i = 0; i < playernum; i++)
			if(players[i].mo->x == mthing->x && players[i].mo->y == mthing->y)
				return false;
		return true;
	}

	x = mthing->x;
	y = mthing->y;

	if(raven)
	{
		unsigned an;
		mobj_t* mo;

		players[playernum].mo->flags2 -= MobjFlag2::PassMobj;
		if(!P_CheckPosition(players[playernum].mo, x, y))
		{
			players[playernum].mo->flags2 |= MobjFlag2::PassMobj;
			return false;
		}
		players[playernum].mo->flags2 |= MobjFlag2::PassMobj;

		// spawn a teleport fog
		sec = R_PointInSector(x, y);
		an = ((unsigned)Angle45 * (mthing->angle / 45)) >> AngleToFineShift;

		mo = P_SpawnMobj(x + 20 * finecosine[an], y + 20 * finesine[an],
			sec->floorheight + TeleFogHeight, static_cast<MobjType>(g_mt_tfog));

		if(players[consoleplayer].viewz != 1)
			S_StartMobjSound(mo, g_sfx_telept); // don't start sound on first frame

		return true;
	}

	// killough 4/2/98: fix bug where P_CheckPosition() uses a non-solid
	// corpse to detect collisions with other players in DM starts
	//
	// Old code:
	// if (!P_CheckPosition (players[playernum].mo, x, y))
	//    return false;

	players[playernum].mo->flags |= MobjFlag::Solid;
	i = P_CheckPosition(players[playernum].mo, x, y);
	players[playernum].mo->flags -= MobjFlag::Solid;
	if(!i)
		return false;

	{

		A_AddPlayerCorpse(players[playernum].mo);
	}

	// spawn a teleport fog
	sec = R_PointInSector(x, y);
	{
		// Teleport fog at respawn point
		fixed_t xa, ya;
		mobj_t* mo;

		// Vanilla's product wraps for angles of 180 and more and, being signed, gives a negative index there.
		// It is unsigned here, so it always is in the range of the tables (0 to 8191).
		const angle_t an = (Angle45 * static_cast<angle_t>(mthing->angle / 45)) >> AngleToFineShift;
		xa = finecosine[an];
		ya = finesine[an];

		/* BUG: vanilla reads past the start of the tables with the negative index, into the previous array
		* (finetangent). We have to emulate that: the comments have its index. */
		if(compatibility_level <= CompLevel::Finaldoom || compatibility_level == CompLevel::Prboom4)
			switch(an)
			{
				case 4096: xa = finetangent[2048]; // finecosine[-4096]
					ya = finetangent[0];           // finesine[-4096]
					break;
				case 5120: xa = finetangent[3072]; // finecosine[-3072]
					ya = finetangent[1024];        // finesine[-3072]
					break;
				case 6144: xa = finesine[0]; // finecosine[-2048]
					ya = finetangent[2048];  // finesine[-2048]
					break;
				case 7168: xa = finesine[1024]; // finecosine[-1024]
					ya = finetangent[3072];     // finesine[-1024]
					break;
				case 1024:
				case 2048:
				case 3072:
				case 0: break; /* correct angles set above */
				default: Log::Fatal("G_CheckSpot: unexpected angle {}\n", an);
			}

		// Vanilla wraps around here (20 * finetangent[0] overflows).
		mo = P_SpawnMobj(WrappingAdd(x, WrappingMul(20, xa)), WrappingAdd(y, WrappingMul(20, ya)), sec->floorheight, MobjType::Tfog);

		if(players[consoleplayer].viewz != 1)
			S_StartMobjSound(mo, SfxId::Telept); // don't start sound on first frame
	}

	return true;
}


// G_DeathMatchSpawnPlayer
// Spawns a player at one of the random death match spots
// called at level load and each death
//
void G_DeathMatchSpawnPlayer(int playernum)
{
	int j, selections = deathmatch_p - deathmatchstarts;

	if(selections < g_maxplayers)
		Log::Fatal("G_DeathMatchSpawnPlayer: Only {} deathmatch spots, {} required",
			selections, g_maxplayers);

	for(j = 0; j < 20; j++)
	{
		int i = P_Random(RandomClass::Dmspawn) % selections;
		if(G_CheckSpot(playernum, &deathmatchstarts[i]))
		{
			deathmatchstarts[i].type = playernum + 1;
			P_SpawnPlayer(playernum, &deathmatchstarts[i]);
			return;
		}
	}

	// no good spot, so the player will probably get stuck
	P_SpawnPlayer(playernum, &playerstarts[0][playernum]);
}

//
// G_DoReborn
//

void G_DoReborn(int playernum)
{
	dsda_WatchReborn(playernum);

	if(hexen)
		return Hexen_G_DoReborn(playernum);

	// TODO: possible "allow respawn" mapinfo flag
	if(!netgame && (skill_info.flags & SkillFlag::PlayerRespawn) == SkillFlag{})
		gameaction = GameAction::LoadLevel; // reload the level from scratch
	else
	{
		// respawn at the start
		int i;

		// first dissasociate the corpse
		players[playernum].mo->player = nullptr;

		// spawn at random spot if in death match
		if(deathmatch)
		{
			G_DeathMatchSpawnPlayer(playernum);
			return;
		}

		if(G_CheckSpot(playernum, &playerstarts[0][playernum]))
		{
			P_SpawnPlayer(playernum, &playerstarts[0][playernum]);
			return;
		}

		// try to spawn at one of the other players spots
		for(i = 0; i < g_maxplayers; i++)
		{
			if(G_CheckSpot(playernum, &playerstarts[0][i]))
			{
				P_SpawnPlayer(playernum, &playerstarts[0][i]);
				return;
			}
			// he's going to be inside something.  Too bad.
		}
		P_SpawnPlayer(playernum, &playerstarts[0][playernum]);
	}
}

// DOOM Par Times
int pars[5][10] = {
	{0},
	{0, 30, 75, 120, 90, 165, 180, 180, 30, 165},
	{0, 90, 90, 90, 120, 90, 360, 240, 30, 170},
	{0, 90, 45, 90, 150, 90, 90, 165, 30, 135},
	// from Doom 3 BFG Edition
	{0, 165, 255, 135, 150, 180, 390, 135, 360, 180}
};

// DOOM II Par Times
int cpars[34] = {
	30, 90, 120, 120, 90, 150, 120, 120, 270, 90,     //  1-10
	210, 150, 150, 150, 210, 150, 420, 150, 210, 150, // 11-20
	240, 150, 180, 150, 150, 300, 330, 420, 300, 180, // 21-30
	120, 30, 30, 30                                   // 31-34
};

dboolean secretexit;

void G_ExitLevel(int position)
{
	secretexit = false;
	gameaction = GameAction::Completed;
	dsda_UpdateLeaveData(0, position, LeaveFlag{}, 0);
}

// Here's for the german edition.
// IF NO WOLF3D LEVELS, NO SECRET EXIT!

void G_SecretExitLevel(int position)
{
	if(gamemode != GameMode::Commercial || haswolflevels)
		secretexit = true;
	else
		secretexit = false;
	gameaction = GameAction::Completed;
	dsda_UpdateLeaveData(0, position, LeaveFlag{}, 0);
}

//
// G_DoCompleted
//

void G_DoCompleted()
{
	int i;
	DoCompletedFlag completed_behaviour;

	R_ResetColorMap();

	if(hexen)
		totalleveltimes = players[consoleplayer].worldTimer;
	else
		totalleveltimes += leveltime - leveltime % TicRate;
	++levels_completed;

	gameaction = GameAction::Nothing;

	for(i = 0; i < g_maxplayers; i++)
		if(playeringame[i])
			G_PlayerFinishLevel(i); // take away cards and stuff

	AM_Stop(false);

	e6y_G_DoCompleted();
	dsda_WatchLevelCompletion();

	wminfo.nextep = wminfo.epsd = gameepisode - 1;
	wminfo.last = gamemap - 1;

	dsda_UpdateLastMapInfo();

	dsda_PrepareIntermission(&completed_behaviour);

	if((completed_behaviour & DoCompletedFlag::Victory) != DoCompletedFlag{})
	{
		gameaction = GameAction::Victory;
		return;
	}

	dsda_UpdateNextMapInfo();
	wminfo.maxkills = totalkills;
	wminfo.maxitems = totalitems;
	wminfo.maxsecret = totalsecret;
	wminfo.maxfrags = 0;
	wminfo.pnum = consoleplayer;

	for(i = 0; i < g_maxplayers; i++)
	{
		wminfo.plyr[i].in = playeringame[i];
		wminfo.plyr[i].skills = players[i].killcount;
		wminfo.plyr[i].sitems = players[i].itemcount;
		wminfo.plyr[i].ssecret = players[i].secretcount;
		wminfo.plyr[i].stime = leveltime;
		memcpy(wminfo.plyr[i].frags, players[i].frags,
			sizeof(wminfo.plyr[i].frags));
	}

	wminfo.totaltimes = totalleveltimes;

	gamestate = GameState::Intermission;
	automap_full = false;

	// lmpwatch.pl engine-side demo testing support
	// print "FINISHED: <mapname>" when the player exits the current map
	if(nodrawers && (demoplayback || timingdemo))
		Log::Info("FINISHED: {}\n", dsda_MapLumpName(gameepisode, gamemap));

	// TODO: tenuous "no intermission" mapinfo flag
	// umapinfo already partially handles it, but not in a friendly way
	// only in maps that can end the game -- i.e. `endgame`, `endbunny`, etc
	WI_Start(&wminfo);
}

//
// G_WorldDone
//

void G_WorldDone()
{
	WorldDoneFlag done_behaviour;

	gameaction = GameAction::WorldDone;

	if(secretexit)
		players[consoleplayer].didsecret = true;

	dsda_PrepareFinale(&done_behaviour);

	if((done_behaviour & WorldDoneFlag::Victory) != WorldDoneFlag{})
	{
		if(dsda_Flag(ArgId::ChainEpisodes))
		{
			int epi, map;

			dsda_NextMap(&epi, &map);

			if(epi != 1 || map != 1)
			{
				int i;

				for(i = 0; i < g_maxplayers; ++i)
					if(playeringame[i])
						players[i].playerstate = PlayerState::Dead;

				wminfo.nextep = epi - 1;
				wminfo.next = map - 1;

				return;
			}
		}

		gameaction = GameAction::Victory;

		return;
	}

	if((done_behaviour & WorldDoneFlag::StartFinale) != WorldDoneFlag{})
	{
		F_StartFinale();

		return;
	}
}

void G_DoWorldDone()
{
	idmusnum = -1; //jff 3/17/98 allow new level's music to be loaded
	gamestate = GameState::Level;
	dsda_UpdateGameMap(wminfo.nextep + 1, wminfo.next + 1);
	G_DoLoadLevel();
	gameaction = GameAction::Nothing;
	AM_clearMarks(); //jff 4/12/98 clear any marks on the automap
	dsda_EvaluateSkipModeDoWorldDone();
}

//CPhipps - savename variable redundant

/* killough 12/98:
 * This function returns a signature for the current wad.
 * It is used to distinguish between wads, for the purposes
 * of savegame compatibility warnings, and options lookups.
 */

static uint64_t G_UpdateSignature(uint64_t s, std::string_view name)
{
	int i, lump = W_CheckNumForName(name);
	if(lump != LumpNotFound && (i = lump + 10) < numlumps)
		do
		{
			int size = W_LumpLength(i);
			const byte* p = static_cast<const byte *>(W_LumpByNum(i));
			while(size--)
				s <<= 1, s += *p++;
		}
		while(--i > lump);
	return s;
}

static uint64_t G_Signature()
{
	static uint64_t s = 0;
	static dboolean computed = false;
	int episode, map;

	if(!computed)
	{
		computed = true;
		if(gamemode == GameMode::Commercial)
			for(map = haswolflevels ? 32 : 30; map; map--)
				s = G_UpdateSignature(s, dsda_MapLumpName(1, map));
		else
			for(episode = gamemode == GameMode::Retail ? 4 : gamemode == GameMode::Shareware ? 1 : 3; episode; episode--)
				for(map = 9; map; map--)
					s = G_UpdateSignature(s, dsda_MapLumpName(episode, map));
	}
	return s;
}

//
// killough 5/15/98: add forced loadgames, which allow user to override checks
//

void G_ForcedLoadGame()
{
	// CPhipps - net loadgames are always forced, so we only reach here
	//  in single player
	gameaction = GameAction::LoadGame;
	forced_loadgame = true;
}

// killough 3/16/98: add slot info
void G_LoadGame(int slot, dboolean via_commandline)
{
	if(demorecording)
	{
		dsda_QueueExCmdLoad(slot);
		return;
	}

	if(!demoplayback && !via_commandline)
	{
		forced_loadgame = netgame; // CPhipps - always force load netgames
	}
	else
	{
		dsda_ClearPlaybackStream();
		forced_loadgame = false;
		// Don't stay in netgame state if loading single player save
		// while watching multiplayer demo
		netgame = false;
	}

	gameaction = GameAction::LoadGame;
	savegameslot = slot;
	commandline_loadgame = via_commandline;
	load_via_cmd = false;
	R_SmoothPlaying_Reset(nullptr); // e6y
}

// killough 5/15/98:
// Consistency Error when attempting to load savegame.

static void G_LoadGameErr(const char* msg)
{
	P_FreeSaveBuffer();
	M_ForcedLoadGame(msg); // Print message asking for 'Y' to force
	if(commandline_loadgame)
	{
		D_StartTitle();
		gamestate = GameState::Demoscreen;
	}
}

const char* comp_lev_str[std::to_underlying(CompLevel::Max)] =
{
	"Doom v1.2", "Doom v1.666", "Doom/Doom2 v1.9", "Ultimate Doom/Doom95", "Final Doom",
	"early DosDoom", "TASDoom", "\"boom compatibility\"", "boom v2.01", "boom v2.02", "lxdoom v1.3.2+",
	"MBF", "PrBoom 2.03beta", "PrBoom v2.1.0-2.1.1", "PrBoom v2.1.2-v2.2.6",
	"PrBoom v2.3.x", "PrBoom 2.4.0", "Current PrBoom", "", "", "", "MBF21"
};

const char* hexen_skill_fighter[5] = {"SQUIRE", "KNIGHT", "WARRIOR", "BERSERKER", "TITAN"};
const char* hexen_skill_cleric[5] = {"ALTAR BOY", "ACOLYTE", "PRIEST", "CARDINAL", "POPE"};
const char* hexen_skill_mage[5] = {"APPRENTICE", "ENCHANTER", "SORCERER", "WARLOCK", "ARCHIMAGE"};

//==========================================================================
//
// RecalculateDrawnSubsectors
//
// In case the subsector data is unusable this function tries to reconstruct
// if from the linedefs' LineFlag::Mapped info.
//
//==========================================================================

static void RecalculateDrawnSubsectors()
{
	int i, j;

	for(i = 0; i < numsubsectors; i++)
	{
		subsector_t* sub = &subsectors[i];
		seg_t* seg = &segs[sub->firstline];
		for(j = 0; j < sub->numlines; j++, seg++)
		{
			if(seg->linedef && (seg->linedef->flags & LineFlag::Mapped) != LineFlag{})
			{
				map_subsectors[i] = 1;
			}
		}
	}

	gld_ResetTexturedAutomap();
}

void G_AfterLoad()
{

	dsda_ResetTrackers();

	R_ActivateSectorInterpolations(); //e6y
	R_SmoothPlaying_Reset(nullptr);      // e6y

	RecalculateDrawnSubsectors();

	if(hexen)
	{
		SB_SetClassData();
	}

	if(raven)
	{
		players[consoleplayer].readyArtifact = static_cast<ArtiType>(players[consoleplayer].inventory[inv_ptr].type);
	}

	if(setsizeneeded)
		R_ExecuteSetViewSize();

	BorderNeedRefresh = true;
	ST_Start();
}

void G_DoLoadGame()
{
	int length;
	// CPhipps - do savegame filename stuff here
	char* name; // killough 3/22/98
	int saveversion;

	dsda_SetLastLoadSlot(savegameslot);

	name = dsda_SaveGameName(savegameslot, load_via_cmd);

	// [crispy] loaded game must always be single player.
	// Needed for ability to use a further game loading, as well as
	// cheat codes and other single player only specifics.
	if(!commandline_loadgame && !load_via_cmd)
	{
		netgame = false;
		deathmatch = false;
	}

	gameaction = GameAction::Nothing;

	length = M_ReadFile(name, &savebuffer);
	if(length <= 0)
		Log::Fatal("Couldn't read file {}: {}", name, "(Unknown Error)");
	Z_Free(name);
	save_p = savebuffer + SaveStringSize;

	P_LOAD_X(saveversion);
	if(saveversion != SaveGameVersion && !forced_loadgame)
	{
		G_LoadGameErr("Unrecognised savegame version!\nAre you sure? (y/n) ");
		return;
	}

	// CPhipps - always check savegames even when forced,
	//  only print a warning if forced
	{
		// killough 3/16/98: check lump name checksum (independent of order)
		uint64_t checksum;

		P_LOAD_X(checksum);

		if(checksum != G_Signature() && !forced_loadgame)
		{
			char* msg = static_cast<char*>(Z_Malloc(strlen((char*)save_p) + 128));

			strcpy(msg, "Incompatible Savegame!!!\n");
			if(*save_p)
				strcat(strcat(msg, "Wads expected:\n\n"), (char*)save_p);
			strcat(msg, "\nAre you sure?");

			G_LoadGameErr(msg);

			Z_Free(msg);

			return;
		}
	}

	save_p += strlen((char*)save_p) + 1;

	// dearchive all the modifications
	dsda_UnArchiveAll();

	if(*save_p != 0xe6)
		Log::Fatal("G_DoLoadGame: Bad savegame");

	G_AfterLoad();

	P_FreeSaveBuffer();
}

//
// G_SaveGame
// Called by the menu task.
// Description is a 24 byte text string
//

void G_SaveGame(int slot, const char* description)
{
	strcpy(savedescription, description);

	if(demorecording && dsda_AllowCasualExCmdFeatures())
	{
		dsda_QueueExCmdSave(slot);
	}
	else
	{
		savegameslot = slot;
		G_DoSaveGame(false);
	}
}

static void G_DoSaveGame(dboolean via_cmd)
{
	char* name;
	char* description;
	int saveversion;
	uint64_t checksum;

	gameaction = GameAction::Nothing; // cph - cancel savegame at top of this function,
	// in case later problems cause a premature exit

	dsda_SetLastSaveSlot(savegameslot);

	name = dsda_SaveGameName(savegameslot, via_cmd);

	description = savedescription;
	saveversion = SaveGameVersion;

	P_InitSaveBuffer();

	P_SAVE_SIZE(description, SaveStringSize);
	P_SAVE_X(saveversion);

	/* killough 3/16/98, 12/98: store lump name checksum */
	checksum = G_Signature();
	P_SAVE_X(checksum);

	// killough 3/16/98: store pwad filenames in savegame
	{
		// CPhipps - changed for new wadfiles handling
		size_t i;
		for(i = 0; i < numwadfiles; i++)
		{
			const char* const w = wadfiles[i].name;
			size_t size = strlen(w);

			P_SAVE_SIZE(w, size);
			P_SAVE_BYTE('\n');
		}
		P_SAVE_BYTE(0);
	}

	dsda_ArchiveAll();

	P_SAVE_BYTE(0xe6); // consistency marker

	Message::Add("{}", M_WriteFile(name, savebuffer, save_p - savebuffer)
		? current_game_text[GameTextId::GameSaved]             /* Ty - externalised */
		: "Game save failed!"); // CPhipps - not externalised

	/* Print some information about the save game */
	const std::string_view maplump = dsda_MapLumpName(gameepisode, gamemap);
	const int time = leveltime / TicRate;
	const int ttime = (totalleveltimes + leveltime) / TicRate;

	Log::Info("G_DoSaveGame: [{}] {} ({}), Skill {}, Level Time {:02}:{:02}:{:02}, Total Time {:02}:{:02}:{:02}\n",
		savegameslot + 1, maplump, W_GetLumpInfoByNum(W_GetNumForName(maplump))->wadfile->name,
		gameskill + 1,
		time / 3600, (time % 3600) / 60, time % 60,
		ttime / 3600, (ttime % 3600) / 60, ttime % 60
	);

	P_FreeSaveBuffer();

	savedescription[0] = 0;
	Z_Free(name);
}

static int d_skill;
static int d_episode;
static int d_map;

void G_DeferedInitNew(int skill, int episode, int map)
{
	d_skill = skill;
	d_episode = episode;
	d_map = map;
	gameaction = GameAction::NewGame;

	dsda_WatchDeferredInitNew(skill, episode, map);
}

// Custom Skill - Restart with loadout [Nugget]
void G_RestartWithLoadout(const int32_t skill)
{
	gameaction = GameAction::LoadLevel;

	G_PlayerFinishLevel(consoleplayer);
	dsda_UpdateGameSkill(skill);

	automap_full = false;
	AM_clearMarks();

	skill_loadout = true;
}

/* cph -
 * G_Compatibility
 *
 * Initialises the comp[] array based on the compatibility_level
 * For reference, MBF did:
 * for (i=0; i < COMP_TOTAL; i++)
 *   comp[i] = compatibility;
 *
 * Instead, we have a lookup table showing at what version a fix was
 *  introduced, and made optional (replaces comp_options_by_version)
 */

void G_Compatibility()
{
	static const struct
	{
		complevel_t fix; // level at which fix/change was introduced
		complevel_t opt; // level at which fix/change was made optional
	} levels[] = {
		// comp_telefrag - monsters used to telefrag only on MAP30, now they do it for spawners only
		{CompLevel::Mbf, CompLevel::Mbf},
		// comp_dropoff - MBF encourages things to drop off of overhangs
		{CompLevel::Mbf, CompLevel::Mbf},
		// comp_vile - original Doom archville bugs like ghosts
		{CompLevel::Boom, CompLevel::Mbf},
		// comp_pain - original Doom limits Pain Elementals from spawning too many skulls
		{CompLevel::Boom, CompLevel::Mbf},
		// comp_skull - original Doom let skulls be spit through walls by Pain Elementals
		{CompLevel::Boom, CompLevel::Mbf},
		// comp_blazing - original Doom duplicated blazing door sound
		{CompLevel::Boom, CompLevel::Mbf},
		// e6y: "Tagged doors don't trigger special lighting" handled wrong
		// http://sourceforge.net/tracker/index.php?func=detail&aid=1411400&group_id=148658&atid=772943
		// comp_doorlight - MBF made door lighting changes more gradual
		{CompLevel::Boom, CompLevel::Mbf},
		// comp_model - improvements to the game physics
		{CompLevel::Boom, CompLevel::Mbf},
		// comp_god - fixes to God mode
		{CompLevel::Boom, CompLevel::Mbf},
		// comp_falloff - MBF encourages things to drop off of overhangs
		{CompLevel::Mbf, CompLevel::Mbf},
		// comp_floors - fixes for moving floors bugs
		{CompLevel::BoomCompatibility, CompLevel::Mbf},
		// comp_skymap
		{CompLevel::Mbf, CompLevel::Mbf},
		// comp_pursuit - MBF AI change, limited pursuit?
		{CompLevel::Mbf, CompLevel::Mbf},
		// comp_doorstuck - monsters stuck in doors fix
		{CompLevel::Boom202, CompLevel::Mbf},
		// comp_staylift - MBF AI change, monsters try to stay on lifts
		{CompLevel::Mbf, CompLevel::Mbf},
		// comp_zombie - prevent dead players triggering stuff
		{CompLevel::Lxdoom1, CompLevel::Mbf},
		// comp_stairs - see p_floor.c
		{CompLevel::Boom202, CompLevel::Mbf},
		// comp_infcheat - FIXME
		{CompLevel::Mbf, CompLevel::Mbf},
		// comp_zerotags - allow zero tags in wads */
		{CompLevel::Boom, CompLevel::Mbf},
		// comp_moveblock - enables keygrab and mancubi shots going thru walls
		{CompLevel::Lxdoom1, CompLevel::Prboom2},
		// comp_respawn - objects which aren't on the map at game start respawn at (0,0)
		{CompLevel::Prboom2, CompLevel::Prboom2},
		// comp_sound - see s_sound.c
		{CompLevel::BoomCompatibility, CompLevel::Prboom3},
		// comp_666 - emulate pre-Ultimate BossDeath behaviour
		{CompLevel::Ultdoom, CompLevel::Prboom4},
		// comp_soul - enables lost souls bouncing (see P_ZMovement)
		{CompLevel::Prboom4, CompLevel::Prboom4},
		// comp_maskedanim - 2s mid textures don't animate
		{CompLevel::Doom1666, CompLevel::Prboom4},
		//e6y
		// comp_ouchface - Use Doom's buggy "Ouch" face code
		{CompLevel::Prboom1, CompLevel::Prboom6},
		// comp_maxhealth - Max Health in DEH applies only to potions
		{CompLevel::BoomCompatibility, CompLevel::Prboom6},
		// comp_translucency - No predefined translucency for some things
		{CompLevel::BoomCompatibility, CompLevel::Prboom6},
		// comp_ledgeblock - ground monsters are blocked by ledges
		{CompLevel::Boom, CompLevel::Mbf21},
		// comp_friendlyspawn - A_Spawn new mobj inherits friendliness
		{CompLevel::Prboom1, CompLevel::Mbf21},
		// comp_voodooscroller - Voodoo dolls on slow scrollers move too slowly
		{CompLevel::Mbf21, CompLevel::Mbf21},
		// comp_reservedlineflag - LineFlag::Reserved clears extended flags
		{CompLevel::Mbf21, CompLevel::Mbf21}
	};
	unsigned int i;

	if(sizeof(levels) / sizeof(*levels) != std::to_underlying(CompOption::MbfCompTotal))
		Log::Fatal("G_Compatibility: consistency error");

	for(i = 0; i < sizeof(levels) / sizeof(*levels); i++)
		if(compatibility_level < levels[i].opt)
			comp[i] = (compatibility_level < levels[i].fix);

	// These options were deoptionalized in mbf21
	if(mbf21)
	{
		comp[std::to_underlying(CompOption::MoveBlock)] = 0;
		comp[std::to_underlying(CompOption::Sound)] = 0;
		comp[std::to_underlying(CompOption::Value666)] = 0;
		comp[std::to_underlying(CompOption::MaskedAnim)] = 0;
		comp[std::to_underlying(CompOption::OuchFace)] = 0;
		comp[std::to_underlying(CompOption::MaxHealth)] = 0;
		comp[std::to_underlying(CompOption::Translucency)] = 0;
	}

	e6y_G_Compatibility(); //e6y

	if(!mbf_features)
	{
		monster_infighting = 1;
		monster_backing = 0;
		monster_avoid_hazards = 0;
		monster_friction = 0;
		help_friends = 0;

		dogs = 0;
		dog_jumping = 0;

		monkeys = 0;
	}
}

// killough 3/1/98: function to reload all the default parameter
// settings before a new game begins

void G_ReloadDefaults()
{
	const dsda_options_t* options;

	compatibility_level = static_cast<CompLevel>(dsda_IntConfig(ConfigId::DefaultComplevel));
	{
		CompLevel l;
		l = dsda_CompatibilityLevel();
		if(l != UnspecifiedCompLevel)
			compatibility_level = l;
		else
			dsda_MarkCompatibilityLevelUnspecified();
	}
	if(compatibility_level == static_cast<CompLevel>(-1))
		compatibility_level = CompLevel::Best;

	// killough 3/1/98: Initialize options based on config file
	// (allows functions above to load different values for demos
	// and savegames without messing up defaults).

	// Allows PWAD HELP2 screen for DOOM 1 wads.
	// there's no easy way to set it only to complevel 0-2, so
	// I just allowed it for complevel 3 if HELP2 is present
	if((std::to_underlying(compatibility_level) <= 3) && (gamemode != GameMode::Commercial) && (gamemode != GameMode::Shareware) && !raven)
		pwad_help2_check = W_PWADLumpNameExists("HELP2");

	options = dsda_Options();

	weapon_recoil = options->weapon_recoil; // weapon recoil

	player_bobbing = 1; // whether player bobs or not

	variable_friction = 1;
	allow_pushers = 1;
	monsters_remember = options->monsters_remember; // remember former enemies

	monster_infighting = options->monster_infighting; // killough 7/19/98

	dogs = netgame ? 0 : options->player_helpers; // killough 7/19/98
	dog_jumping = options->dog_jumping;

	distfriend = options->friend_distance; // killough 8/8/98

	monster_backing = options->monster_backing; // killough 9/8/98

	monster_avoid_hazards = options->monster_avoid_hazards; // killough 9/9/98

	monster_friction = options->monster_friction; // killough 10/98

	help_friends = options->help_friends; // killough 9/9/98

	monkeys = options->monkeys;

	// jff 1/24/98 reset play mode to command line spec'd version
	// killough 3/1/98: moved to here
	respawnparm = clrespawnparm;
	fastparm = clfastparm;
	nomonsters = clnomonsters;

	dsda_ClearPlaybackStream();

	// killough 2/21/98:
	memset(playeringame + 1, 0, sizeof(*playeringame) * (MaxMaxPlayers - 1));

	consoleplayer = 0;

	// MBF introduced configurable compatibility settings
	if(mbf_features)
	{
		comp[std::to_underlying(CompOption::Telefrag)] = options->comp_telefrag;
		comp[std::to_underlying(CompOption::DropOff)] = options->comp_dropoff;
		comp[std::to_underlying(CompOption::Vile)] = options->comp_vile;
		comp[std::to_underlying(CompOption::Pain)] = options->comp_pain;
		comp[std::to_underlying(CompOption::Skull)] = options->comp_skull;
		comp[std::to_underlying(CompOption::Blazing)] = options->comp_blazing;
		comp[std::to_underlying(CompOption::DoorLight)] = options->comp_doorlight;
		comp[std::to_underlying(CompOption::Model)] = options->comp_model;
		comp[std::to_underlying(CompOption::God)] = options->comp_god;
		comp[std::to_underlying(CompOption::FallOff)] = options->comp_falloff;
		comp[std::to_underlying(CompOption::Floors)] = options->comp_floors;
		comp[std::to_underlying(CompOption::SkyMap)] = options->comp_skymap;
		comp[std::to_underlying(CompOption::Pursuit)] = options->comp_pursuit;
		comp[std::to_underlying(CompOption::DoorStuck)] = options->comp_doorstuck;
		comp[std::to_underlying(CompOption::StayLift)] = options->comp_staylift;
		comp[std::to_underlying(CompOption::Zombie)] = options->comp_zombie;
		comp[std::to_underlying(CompOption::Stairs)] = options->comp_stairs;
		comp[std::to_underlying(CompOption::InfCheat)] = options->comp_infcheat;
		comp[std::to_underlying(CompOption::ZeroTags)] = options->comp_zerotags;

		comp[std::to_underlying(CompOption::MoveBlock)] = options->comp_moveblock;
		comp[std::to_underlying(CompOption::Respawn)] = options->comp_respawn;
		comp[std::to_underlying(CompOption::Sound)] = options->comp_sound;
		comp[std::to_underlying(CompOption::Value666)] = options->comp_666;
		comp[std::to_underlying(CompOption::Soul)] = options->comp_soul;
		comp[std::to_underlying(CompOption::MaskedAnim)] = options->comp_maskedanim;
		comp[std::to_underlying(CompOption::OuchFace)] = options->comp_ouchface;
		comp[std::to_underlying(CompOption::MaxHealth)] = options->comp_maxhealth;
		comp[std::to_underlying(CompOption::Translucency)] = options->comp_translucency;
		comp[std::to_underlying(CompOption::LedgeBlock)] = options->comp_ledgeblock;
		comp[std::to_underlying(CompOption::FriendlySpawn)] = options->comp_friendlyspawn;
		comp[std::to_underlying(CompOption::VoodooScroller)] = options->comp_voodooscroller;
		comp[std::to_underlying(CompOption::ReservedLineFlag)] = options->comp_reservedlineflag;
	}

	G_Compatibility();

	// killough 3/31/98, 4/5/98: demo sync insurance
	demo_insurance = 0;

	rngseed += I_GetRandomTimeSeed() + gametic; // CPhipps
}

void G_DoNewGame()
{
	int realMap = d_map;
	int realEpisode = d_episode;

	// e6y: allow new level's music to be loaded
	idmusnum = -1;

	G_ReloadDefaults(); // killough 3/1/98
	netgame = solo_net;
	deathmatch = false;

	dsda_NewGameMap(&realEpisode, &realMap);
	dsda_ResetLeaveData();

	G_InitNew(d_skill, realEpisode, realMap, true);
	gameaction = GameAction::Nothing;

	dsda_WatchNewGame();

	//jff 4/26/98 wake up the status bar in case were coming out of a DM demo
	ST_Start();
	walkcamera.type = 0; //e6y
}

// killough 4/10/98: New function to fix bug which caused Doom
// lockups when idclev was used in conjunction with -fast.

void G_RefreshFastMonsters()
{
	static int fast = 0; // remembers fast state
	int i;
	int fast_pending;

	fast_pending = (skill_info.flags & SkillFlag::FastMonsters) != SkillFlag{};

	if(hexen)
	{
		return;
	}

	if(heretic)
	{
		for(i = 0; MonsterMissileInfo[i].type != MobjType::Null; i++)
		{
			mobjinfo[std::to_underlying(MonsterMissileInfo[i].type)].speed =
				MonsterMissileInfo[i].speed[fast_pending] << FRACBITS;
		}

		return;
	}

	if(fast != fast_pending)
	{
		/* only change if necessary */
		for(i = 0; i < num_mobj_types; ++i)
			if(mobjinfo[i].altspeed != NoAlternativeSpeed)
			{
				int swap = mobjinfo[i].speed;
				mobjinfo[i].speed = mobjinfo[i].altspeed;
				mobjinfo[i].altspeed = swap;
			}

		if((fast = fast_pending))
		{
			for(i = 0; i < num_states; i++)
				if((states[i].flags & StateFlag::Skill5Fast) != StateFlag{} && (states[i].tics != 1 || demo_compatibility))
					states[i].tics >>= 1; // don't change 1->0 since it causes cycles
		}
		else
		{
			for(i = 0; i < num_states; i++)
				if((states[i].flags & StateFlag::Skill5Fast) != StateFlag{})
					states[i].tics <<= 1;
		}
	}
}

int G_ValidateMapName(const char* mapname, int* pEpi, int* pMap)
{
	// Check if the given map name can be expressed as a gameepisode/gamemap pair and be reconstructed from it.
	char lumpname[9], mapuname[9];
	int epi = -1, map = -1;

	if(strlen(mapname) > 8) return 0;
	strncpy(mapuname, mapname, 8);
	mapuname[8] = 0;
	M_Strupr(mapuname);

	if(gamemode != GameMode::Commercial)
	{
		if(sscanf(mapuname, "E%dM%d", &epi, &map) != 2) return 0;
		snprintf(lumpname, sizeof(lumpname), "E%dM%d", epi, map);
	}
	else
	{
		if(sscanf(mapuname, "MAP%d", &map) != 1) return 0;
		snprintf(lumpname, sizeof(lumpname), "MAP%02d", map);
		epi = 1;
	}
	if(pEpi) *pEpi = epi;
	if(pMap) *pMap = map;
	return !strcmp(mapuname, lumpname);
}

//
// G_InitNew
// Can be called by the startup code or the menu task,
// consoleplayer, displayplayer, playeringame[] should be set.
//

void G_InitNew(int skill, int episode, int map, dboolean prepare)
{
	int i;

	// e6y
	// This variable is for correct checking for upper limit of episode.
	// Ultimate Doom, Final Doom and Doom95 have
	// "if (episode == 0) episode = 3/4" check instead of
	// "if (episode > 3/4) episode = 3/4"
	dboolean fake_episode_check =
		compatibility_level == CompLevel::Ultdoom ||
		compatibility_level == CompLevel::Finaldoom;

	in_game = true;

	if(prepare)
		dsda_PrepareInitNew();

	if(dsda_Paused())
	{
		dsda_ResetPauseMode();
		S_ResumeSound();
	}

	if(episode < 1)
		episode = 1;

	if(!W_LumpNameExists(dsda_MapLumpName(episode, map)))
	{
		if(heretic)
		{
			if(episode > 9)
				episode = 9;
			if(map < 1)
				map = 1;
			if(map > 9)
				map = 9;
		}
		else if(map_format.map99)
		{
			if(map < 1)
				map = 1;
			if(map > 99)
				map = 99;
		}
		else
		{
			//e6y: We need to remove the fourth episode for pre-ultimate complevels.
			if(compatibility_level < CompLevel::Ultdoom && episode > 3)
			{
				episode = 3;
			}

			//e6y: DosDoom has only this check
			if(compatibility_level == CompLevel::Dosdoom)
			{
				if(gamemode == GameMode::Shareware)
					episode = 1; // only start episode 1 on shareware
			}
			else if(gamemode == GameMode::Retail)
			{
				// e6y: Ability to play any episode with Ultimate Doom,
				// Final Doom or Doom95 compatibility and -warp command line switch
				// E5M1 from 2002ado.wad is an example.
				// Now you can play it with "-warp 5 1 -complevel 3".
				// 'Vanilla' Ultimate Doom executable also allows it.
				if(fake_episode_check ? episode == 0 : episode > 4)
					episode = 4;
			}
			else if(gamemode == GameMode::Shareware)
			{
				if(episode > 1)
					episode = 1; // only start episode 1 on shareware
			}
			else
			// e6y: Ability to play any episode with Ultimate Doom,
			// Final Doom or Doom95 compatibility and -warp command line switch
				if(fake_episode_check ? episode == 0 : episode > 3)
					episode = 3;

			if(map < 1)
				map = 1;
			if(map > 9 && gamemode != GameMode::Commercial)
				map = 9;
		}
	}

	{
		dsda_startmap = map;
	}

	M_ClearRandom();

	// force players to be initialized upon first level load
	for(i = 0; i < g_maxplayers; i++)
	{
		players[i].playerstate = PlayerState::Reborn;
		players[i].worldTimer = 0;
	}

	dsda_ResetPauseMode();
	dsda_ResetCommandHistory();
	automap_full = false;
	dsda_UpdateGameSkill(skill);
	dsda_UpdateGameMap(episode, map);

	totalleveltimes = 0; // cph
	levels_completed = 0;

	dsda_EvaluateSkipModeInitNew();

	//jff 4/16/98 force marks on automap cleared every new level start
	AM_clearMarks();

	dsda_InitSky();

	G_DoLoadLevel();
}

//
// DEMO RECORDING
//

// The first byte of a Heretic or Hexen demo header, as vvHeretic uses it.
enum struct RavenDemoFlag : uint8_t
{
	PlayerOne = Bit<uint8_t>(0u),
	NoMonsters = Bit<uint8_t>(1u),
	LongTics = Bit<uint8_t>(4u),
	Respawn = Bit<uint8_t>(5u),
};
ENUM_FLAGS_FUNC(RavenDemoFlag)

void G_ReadOneTick(ticcmd_t* cmd, const byte** data_p)
{
	unsigned char at = 0; // e6y: for tasdoom demo format

	cmd->forwardmove = (signed char)(*(*data_p)++);
	cmd->sidemove = (signed char)(*(*data_p)++);
	if(!longtics)
	{
		at = *(*data_p)++;
		cmd->angleturn = static_cast<int16_t>(static_cast<uint32_t>(at) << 8);
	}
	else
	{
		unsigned int lowbyte = (unsigned char)(*(*data_p)++);
		cmd->angleturn = (((signed int)(*(*data_p)++)) << 8) + lowbyte;
	}
	cmd->buttons = static_cast<ButtonCode>(*(*data_p)++);

	if(raven)
	{
		cmd->lookfly = (unsigned char)(*(*data_p)++);
		cmd->arti = (unsigned char)(*(*data_p)++);
	}

	// e6y: ability to play tasdoom demos directly
	if(compatibility_level == CompLevel::Tasdoom)
	{
		signed char tmp = cmd->forwardmove;
		cmd->forwardmove = cmd->sidemove;
		cmd->sidemove = (signed char)at;
		cmd->angleturn = static_cast<int16_t>(static_cast<uint32_t>(cmd->buttons) << 8);
		cmd->buttons = static_cast<ButtonCode>(tmp);
	}

	dsda_ReadExCmd(cmd, data_p);
}

/* Demo limits removed -- killough
 * cph - record straight to file
 */
void G_WriteDemoTiccmd(ticcmd_t* cmd)
{
	char buf[10];
	char* p = buf;
	const byte* data_p = (byte*)buf;

	if(compatibility_level == CompLevel::Tasdoom)
	{
		*p++ = std::to_underlying(cmd->buttons);
		*p++ = cmd->forwardmove;
		*p++ = cmd->sidemove;
		*p++ = (cmd->angleturn + 128) >> 8;
	}
	else
	{
		*p++ = cmd->forwardmove;
		*p++ = cmd->sidemove;
		if(!longtics)
		{
			*p++ = (cmd->angleturn + 128) >> 8;
		}
		else
		{
			signed short a = cmd->angleturn;
			*p++ = a & 0xff;
			*p++ = (a >> 8) & 0xff;
		}
		*p++ = std::to_underlying(cmd->buttons);

		if(raven)
		{
			*p++ = cmd->lookfly;
			*p++ = cmd->arti;
		}
	}

	dsda_WriteExCmd(&p, cmd);

	dsda_WriteTicToDemo(buf, p - buf);

	G_ReadOneTick(cmd, &data_p);
}

// These functions are used to read and write game-specific options in demos
// and savegames so that demo sync is preserved and savegame restoration is
// complete. Not all options (for example "compatibility"), however, should
// be loaded and saved here. It is extremely important to use the same
// positions as before for the variables, so if one becomes obsolete, the
// byte(s) should still be skipped over or padded with 0's.
// Lee Killough 3/1/98

byte* G_WriteOptions(byte* demo_p)
{
	byte* target;

	if(mbf21)
	{
		return dsda_WriteOptions21(demo_p);
	}

	target = demo_p + dsda_GameOptionSize();

	*demo_p++ = monsters_remember; // part of monster AI

	*demo_p++ = variable_friction; // ice & mud

	*demo_p++ = weapon_recoil; // weapon recoil

	*demo_p++ = allow_pushers; // MT_PUSH Things

	*demo_p++ = 0;

	*demo_p++ = player_bobbing; // whether player bobs or not

	// killough 3/6/98: add parameters to savegame, move around some in demos
	*demo_p++ = respawnparm;
	*demo_p++ = fastparm;
	*demo_p++ = nomonsters;

	*demo_p++ = demo_insurance; // killough 3/31/98

	// killough 3/26/98: Added rngseed. 3/31/98: moved here
	*demo_p++ = (byte)((rngseed >> 24) & 0xff);
	*demo_p++ = (byte)((rngseed >> 16) & 0xff);
	*demo_p++ = (byte)((rngseed >> 8) & 0xff);
	*demo_p++ = (byte)(rngseed & 0xff);

	// Options new to v2.03 begin here

	*demo_p++ = monster_infighting; // killough 7/19/98

	*demo_p++ = dogs; // killough 7/19/98

	*demo_p++ = 0;
	*demo_p++ = 0;

	*demo_p++ = (distfriend >> 8) & 0xff; // killough 8/8/98
	*demo_p++ = distfriend & 0xff;        // killough 8/8/98

	*demo_p++ = monster_backing; // killough 9/8/98

	*demo_p++ = monster_avoid_hazards; // killough 9/9/98

	*demo_p++ = monster_friction; // killough 10/98

	*demo_p++ = help_friends; // killough 9/9/98

	*demo_p++ = dog_jumping;

	*demo_p++ = monkeys;

	{
		// killough 10/98: a compatibility vector now
		int i;
		for(i = 0; i < std::to_underlying(CompOption::MbfCompTotal); i++)
			*demo_p++ = comp[i] != 0;
	}

	// unused forceOldBsp
	*demo_p++ = 0;

	//----------------
	// Padding at end
	//----------------
	while(demo_p < target)
		*demo_p++ = 0;

	if(demo_p != target)
		Log::Fatal("G_WriteOptions: dsda_GameOptionSize is too small");

	return target;
}

/* Same, but read instead of write
 * cph - const byte*'s
 */

const byte* G_ReadOptions(const byte* demo_p)
{
	const byte* target;

	if(mbf21)
	{
		return dsda_ReadOptions21(demo_p);
	}

	target = demo_p + dsda_GameOptionSize();

	monsters_remember = *demo_p++;

	variable_friction = *demo_p; // ice & mud
	demo_p++;

	weapon_recoil = *demo_p; // weapon recoil
	demo_p++;

	allow_pushers = *demo_p; // MT_PUSH Things
	demo_p++;

	demo_p++;

	player_bobbing = *demo_p; // whether player bobs or not
	demo_p++;

	// killough 3/6/98: add parameters to savegame, move from demo
	respawnparm = *demo_p++;
	fastparm = *demo_p++;
	nomonsters = *demo_p++;

	demo_insurance = *demo_p++; // killough 3/31/98

	// killough 3/26/98: Added rngseed to demos; 3/31/98: moved here

	rngseed = *demo_p++ & 0xff;
	rngseed <<= 8;
	rngseed += *demo_p++ & 0xff;
	rngseed <<= 8;
	rngseed += *demo_p++ & 0xff;
	rngseed <<= 8;
	rngseed += *demo_p++ & 0xff;

	// Options new to v2.03
	if(mbf_features)
	{
		monster_infighting = *demo_p++; // killough 7/19/98

		dogs = *demo_p++; // killough 7/19/98

		demo_p += 2;

		distfriend = *demo_p++ << 8; // killough 8/8/98
		distfriend += *demo_p++;

		monster_backing = *demo_p++; // killough 9/8/98

		monster_avoid_hazards = *demo_p++; // killough 9/9/98

		monster_friction = *demo_p++; // killough 10/98

		help_friends = *demo_p++; // killough 9/9/98

		dog_jumping = *demo_p++; // killough 10/98

		monkeys = *demo_p++;

		{
			// killough 10/98: a compatibility vector now
			int i;
			for(i = 0; i < std::to_underlying(CompOption::MbfCompTotal); i++)
				comp[i] = *demo_p++;
		}

		// unused forceOldBsp
		demo_p++;
	}
	else /* defaults for versions <= 2.02 */
	{
		/* G_Compatibility will set these */
	}

	G_Compatibility();

	return target;
}

void G_BeginRecording()
{
	int i;
	byte *demostart, *demo_p;
	demostart = demo_p = static_cast<byte*>(Z_Malloc(1000));
	longtics = 0;

	dsda_ResetDemoSaveSlots();
	dsda_ApplyDSDADemoFormat(&demo_p);

	/* cph - 3 demo record formats supported: MBF+, BOOM, and Doom v1.9 */
	if(mbf_features)
	{
		{
			/* Write version code into demo */
			unsigned char v = 0;
			switch(compatibility_level)
			{
				case CompLevel::Mbf: v = 203;
					break; // e6y: Bug in MBF compatibility mode fixed
				case CompLevel::Prboom2: v = 210;
					break;
				case CompLevel::Prboom3: v = 211;
					break;
				case CompLevel::Prboom4: v = 212;
					break;
				case CompLevel::Prboom5: v = 213;
					break;
				case CompLevel::Prboom6:
					v = 214;
					longtics = 1;
					break;
				case CompLevel::Mbf21:
					v = 221;
					longtics = 1;
					shorttics = !dsda_Flag(ArgId::Longtics);
					break;
				default: Log::Fatal("G_BeginRecording: PrBoom compatibility level unrecognised?");
			}
			*demo_p++ = v;
		}

		// signature
		*demo_p++ = 0x1d;
		*demo_p++ = 'M';
		*demo_p++ = 'B';
		*demo_p++ = 'F';
		*demo_p++ = 0xe6;
		*demo_p++ = '\0';

		if(!mbf21)
		{
			// boom compatibility mode flag, which has no meaning in mbf+
			*demo_p++ = 0;
		}

		*demo_p++ = gameskill;
		*demo_p++ = gameepisode;
		*demo_p++ = gamemap;
		*demo_p++ = deathmatch;
		*demo_p++ = consoleplayer;

		demo_p = G_WriteOptions(demo_p); // killough 3/1/98: Save game options

		for(i = 0; i < g_maxplayers; i++)
			*demo_p++ = playeringame[i];

		// killough 2/28/98:
		// We always store at least FutureMaxPlayers bytes in demo, to
		// support enhancements later w/o losing demo compatibility

		for(; i < FutureMaxPlayers; i++)
			*demo_p++ = 0;

		// FIXME } else if (compatibility_level >= boom_compatibility_compatibility) { //e6y
	}
	else if(compatibility_level > CompLevel::BoomCompatibility)
	{
		byte v = 0, c = 0; /* Nominally, version and compatibility bits */
		switch(compatibility_level)
		{
			case CompLevel::BoomCompatibility: v = 202, c = 1;
				break;
			case CompLevel::Boom201: v = 201;
				c = 0;
				break;
			case CompLevel::Boom202: v = 202, c = 0;
				break;
			default: Log::Fatal("G_BeginRecording: Boom compatibility level unrecognised?");
		}
		*demo_p++ = v;

		// signature
		*demo_p++ = 0x1d;
		*demo_p++ = 'B';
		*demo_p++ = 'o';
		*demo_p++ = 'o';
		*demo_p++ = 'm';
		*demo_p++ = 0xe6;

		/* CPhipps - save compatibility level in demos */
		*demo_p++ = c;

		*demo_p++ = gameskill;
		*demo_p++ = gameepisode;
		*demo_p++ = gamemap;
		*demo_p++ = deathmatch;
		*demo_p++ = consoleplayer;

		demo_p = G_WriteOptions(demo_p); // killough 3/1/98: Save game options

		for(i = 0; i < g_maxplayers; i++)
			*demo_p++ = playeringame[i];

		// killough 2/28/98:
		// We always store at least FutureMaxPlayers bytes in demo, to
		// support enhancements later w/o losing demo compatibility

		for(; i < FutureMaxPlayers; i++)
			*demo_p++ = 0;
	}
	else if(!raven)
	{
		// cph - write old v1.9 demos (might even sync)
		unsigned char v = 109;
		longtics = dsda_Flag(ArgId::Longtics);
		if(longtics)
		{
			v = 111;
		}
		else
		{
			switch(compatibility_level)
			{
				case CompLevel::Doom1666:
					v = 106;
					break;
				case CompLevel::Tasdoom:
					v = 110;
					break;
			}
		}
		*demo_p++ = v;
		*demo_p++ = gameskill;
		*demo_p++ = gameepisode;
		*demo_p++ = gamemap;
		*demo_p++ = deathmatch;
		*demo_p++ = respawnparm;
		*demo_p++ = fastparm;
		*demo_p++ = nomonsters;
		*demo_p++ = consoleplayer;
		for(i = 0; i < 4; i++) // intentionally hard-coded 4 -- killough
			*demo_p++ = playeringame[i];
	}
	else
	{
		// versionless raven
		*demo_p++ = gameskill;
		*demo_p++ = gameepisode;
		*demo_p++ = gamemap;

		// Write special parameter bits onto player one byte.
		// This aligns with vvHeretic demo usage:
		//   0x20 = -respawn
		//   0x10 = -longtics
		//   0x02 = -nomonsters
		RavenDemoFlag flags = RavenDemoFlag::PlayerOne; // assume player one exists
		if(respawnparm)
			flags |= RavenDemoFlag::Respawn;
		if(longtics)
			flags |= RavenDemoFlag::LongTics;
		if(nomonsters)
			flags |= RavenDemoFlag::NoMonsters;
		*demo_p = std::to_underlying(flags);
		demo_p++;

		if(heretic)
		{
			for(i = 1; i < g_maxplayers; i++)
				*demo_p++ = playeringame[i];
		}
		else
		{
			*demo_p++ = std::to_underlying(PlayerClass[0]) - 1;
			for(i = 1; i < g_maxplayers; i++)
			{
				*demo_p++ = playeringame[i];
				*demo_p++ = std::to_underlying(PlayerClass[i]) - 1;
			}
		}
	}

	dsda_EvaluateBytesPerTic();

	dsda_WriteToDemo(demostart, demo_p - demostart);
	dsda_ContinueKeyFrame();
	dsda_ResetSplits();

	Z_Free(demostart);
}

//
// G_PlayDemo
//

static const char* defdemoname;

void G_DeferedPlayDemo(const char* name)
{
	defdemoname = name;
	gameaction = GameAction::PlayDemo;
}

static CompLevel G_GetOriginalDoomCompatLevel(int ver)
{
	const CompLevel level = dsda_CompatibilityLevel();
	if(std::to_underlying(level) >= 0) return level;

	if(ver == 110) return CompLevel::Tasdoom;
	if(ver < 107) return CompLevel::Doom1666;
	if(gamemode == GameMode::Retail) return CompLevel::Ultdoom;
	if(gamemission == GameMission::PackTnt || gamemission == GameMission::PackPlut) return CompLevel::Finaldoom;
	return CompLevel::Doom219;
}

//e6y: Check for overrun
static dboolean CheckForOverrun(const byte* start_p, const byte* current_p, size_t maxsize, size_t size, dboolean failonerror)
{
	size_t pos = current_p - start_p;
	if(pos + size > maxsize)
	{
		if(failonerror)
			Log::Fatal("G_ReadDemoHeader: wrong demo header\n");
		else
			return true;
	}
	return false;
}

const byte* G_ReadDemoHeaderEx(const byte* demo_p, size_t size, const ReadDemoHeaderFlag params)
{
	int skill;
	int i, episode = 1, map = 0;

	// e6y
	// The local variable should be used instead of demobuffer,
	// because demobuffer can be uninitialized
	const byte* header_p = demo_p;

	dboolean failonerror = (params & ReadDemoHeaderFlag::Safe) != ReadDemoHeaderFlag{};

	boom_basetic = gametic; // killough 9/29/98
	true_basetic = gametic;

	// killough 2/22/98, 2/28/98: autodetect old demos and act accordingly.
	// Old demos turn on demo_compatibility => compatibility; new demos load
	// compatibility flag, and other flags as well, as a part of the demo.

	//e6y: check for overrun
	if(CheckForOverrun(header_p, demo_p, size, 1, failonerror))
		return nullptr;

	dsda_DisableExCmd();

	demover = *demo_p++;
	longtics = 0;

	// defunct extended header or unknown (e.g., eternity)
	if(demover == 255)
	{
		demo_p = dsda_StripDemoVersion255(demo_p, header_p, size);

		if(!demo_p)
		{
			if(failonerror)
			{
				Log::Fatal("G_ReadDemoHeader: wrong demo header\n");
			}
			else
			{
				return nullptr;
			}
		}

		// update the start of the demo header
		size -= demo_p - header_p;
		header_p = demo_p;

		if(CheckForOverrun(header_p, demo_p, size, 1, failonerror))
			return nullptr;

		demover = *demo_p++;
	}

	// e6y
	// Handling of unrecognized demo formats
	// Versions up to 1.2 use a 7-byte header - first byte is a skill level.
	// Versions after 1.2 use a 13-byte header - first byte is a demoversion.
	// BOOM's demoversion starts from 200
	if(!((demover >= 0 && demover <= 4) ||
		(demover >= 104 && demover <= 111) ||
		(demover >= 200 && demover <= 214) ||
		(demover == 221)))
	{
		Log::Fatal("G_ReadDemoHeader: Unknown demo format {}.", demover);
	}

	if(demover < 200) // Autodetect old demos
	{
		if(demover >= 111) longtics = 1;

		// killough 3/2/98: force these variables to be 0 in demo_compatibility

		variable_friction = 0;

		weapon_recoil = 0;

		allow_pushers = 0;

		monster_infighting = 1; // killough 7/19/98

		dogs = 0;        // killough 7/19/98
		dog_jumping = 0; // killough 10/98

		monster_backing = 0; // killough 9/8/98

		monster_avoid_hazards = 0; // killough 9/9/98

		monster_friction = 0; // killough 10/98
		help_friends = 0;     // killough 9/9/98
		monkeys = 0;

		// killough 3/6/98: rearrange to fix savegame bugs (moved fastparm,
		// respawnparm, nomonsters flags to G_LoadOptions()/G_SaveOptions())

		if((skill = demover) >= 100) // For demos from versions >= 1.4
		{
			//e6y: check for overrun
			if(CheckForOverrun(header_p, demo_p, size, 8, failonerror))
				return nullptr;

			compatibility_level = G_GetOriginalDoomCompatLevel(demover);
			skill = *demo_p++;
			episode = *demo_p++;
			map = *demo_p++;
			deathmatch = *demo_p++;
			respawnparm = *demo_p++;
			fastparm = *demo_p++;
			nomonsters = *demo_p++;
			consoleplayer = *demo_p++;
		}
		else
		{
			//e6y: check for overrun
			if(CheckForOverrun(header_p, demo_p, size, 2, failonerror))
				return nullptr;

			compatibility_level = CompLevel::Doom12;
			episode = *demo_p++;
			map = *demo_p++;
			deathmatch = respawnparm = fastparm =
				nomonsters = consoleplayer = 0;

			// e6y
			// Ability to force -nomonsters and -respawn for playback of 1.2 demos.
			// Demos recorded with Doom.exe 1.2 did not contain any information
			// about whether these parameters had been used. In order to play them
			// back, you should add them to the command-line for playback.
			// There is no more desynch on mesh.lmp @ mesh.wad
			// prboom -iwad doom.wad -file mesh.wad -playdemo mesh.lmp -nomonsters
			// http://www.doomworld.com/idgames/index.php?id=13976
			respawnparm = dsda_Flag(ArgId::Respawn);
			fastparm = dsda_Flag(ArgId::Fast);
			nomonsters = dsda_Flag(ArgId::Nomonsters);

			// Read special parameter bits from player one byte.
			// This aligns with vvHeretic demo usage:
			//   0x20 = -respawn
			//   0x10 = -longtics
			//   0x02 = -nomonsters
			if(raven)
			{
				const RavenDemoFlag flags = static_cast<RavenDemoFlag>(*demo_p);

				if((flags & RavenDemoFlag::Respawn) != RavenDemoFlag{})
					respawnparm = true;
				if((flags & RavenDemoFlag::LongTics) != RavenDemoFlag{} || dsda_Flag(ArgId::Longtics))
					longtics = true;
				if((flags & RavenDemoFlag::NoMonsters) != RavenDemoFlag{})
					nomonsters = true;
			}

			// e6y: detection of more unsupported demo formats
			if(*(header_p + size - 1) == DemoMarker)
			{
				// file size test;
				// DOOM_old and HERETIC don't use maps>9;
				// 2 at 4,6 means playerclass=mage -> not DOOM_old or HERETIC;
				if((size >= 8 && (size - 8) % 4 != 0 && !raven) ||
					(map > 9 && !hexen) ||
					(size >= 6 && (*(header_p + 4) == 2 || *(header_p + 6) == 2) && !hexen))
				{
					Log::Fatal("Unrecognised demo format.");
				}
			}
		}
		G_Compatibility();
	}
	else // new versions of demos
	{
		demo_p += 6; // skip signature;
		switch(demover)
		{
			case 200: /* BOOM */
			case 201:
				//e6y: check for overrun
				if(CheckForOverrun(header_p, demo_p, size, 1, failonerror))
					return nullptr;

				if(!*demo_p++)
					compatibility_level = CompLevel::Boom201;
				else
					compatibility_level = CompLevel::BoomCompatibility;
				break;
			case 202:
				//e6y: check for overrun
				if(CheckForOverrun(header_p, demo_p, size, 1, failonerror))
					return nullptr;

				if(!*demo_p++)
					compatibility_level = CompLevel::Boom202;
				else
					compatibility_level = CompLevel::BoomCompatibility;
				break;
			case 203:
				/* LxDoom or MBF - determine from signature
				* cph - load compatibility level */
				switch(*(header_p + 2))
				{
					case 'B': /* LxDoom */
						/* cph - DEMOSYNC - LxDoom demos recorded in compatibility modes support dropped */
						compatibility_level = CompLevel::Lxdoom1;
						break;
					case 'M':
						compatibility_level = CompLevel::Mbf;
						demo_p++;
						break;
				}
				break;
			case 210:
				compatibility_level = CompLevel::Prboom2;
				demo_p++;
				break;
			case 211:
				compatibility_level = CompLevel::Prboom3;
				demo_p++;
				break;
			case 212:
				compatibility_level = CompLevel::Prboom4;
				demo_p++;
				break;
			case 213:
				compatibility_level = CompLevel::Prboom5;
				demo_p++;
				break;
			case 214:
				compatibility_level = CompLevel::Prboom6;
				longtics = 1;
				demo_p++;
				break;
			case 221:
				compatibility_level = CompLevel::Mbf21;
				longtics = 1;
				break;
		}
		//e6y: check for overrun
		if(CheckForOverrun(header_p, demo_p, size, 5, failonerror))
			return nullptr;

		skill = *demo_p++;
		episode = *demo_p++;
		map = *demo_p++;
		deathmatch = *demo_p++;
		consoleplayer = *demo_p++;

		//e6y: check for overrun
		if(CheckForOverrun(header_p, demo_p, size, dsda_GameOptionSize(), failonerror))
			return nullptr;

		demo_p = G_ReadOptions(demo_p); // killough 3/1/98: Read game options

		if(demover == 200) // killough 6/3/98: partially fix v2.00 demos
			demo_p += 256 - dsda_GameOptionSize();
	}

	for(i = 0; i < g_maxplayers; i++)
		playeringame[i] = 0;

	if(demo_compatibility || demover < 200) //e6y  // only 4 players can exist in old demos
	{
		if(hexen)
		{
			//e6y: check for overrun
			if(CheckForOverrun(header_p, demo_p, size, g_maxplayers, failonerror))
				return nullptr;

			for(i = 0; i < g_maxplayers; i++)
			{
				playeringame[i] = (*demo_p++) != 0;
				PlayerClass[i] = static_cast<PClass>(*demo_p++ + 1);
			}
		}
		else
		{
			//e6y: check for overrun
			if(CheckForOverrun(header_p, demo_p, size, g_maxplayers, failonerror))
				return nullptr;

			for(i = 0; i < g_maxplayers; i++)
				playeringame[i] = *demo_p++;
		}
	}
	else
	{
		//e6y: check for overrun
		if(CheckForOverrun(header_p, demo_p, size, g_maxplayers, failonerror))
			return nullptr;

		for(i = 0; i < g_maxplayers; i++)
			playeringame[i] = *demo_p++;
		demo_p += FutureMaxPlayers - g_maxplayers;
	}

	{
		dsda_arg_t* arg;

		arg = dsda_Arg(ArgId::Consoleplayer);
		if(arg->found)
		{
			consoleplayer = arg->value.v_int;

			if(consoleplayer >= g_maxplayers || !playeringame[consoleplayer])
				consoleplayer = 0;
		}
	}

	displayplayer = consoleplayer;

	if(playeringame[1])
	{
		netgame = true;
	}

	if((params & ReadDemoHeaderFlag::SkipHeader) == ReadDemoHeaderFlag{} && gameaction != GameAction::LoadGame)
	{
		G_InitNew(skill, episode, map, true);
		demo_p = dsda_EvaluateDemoStartPoint(demo_p);
	}

	for(i = 0; i < g_maxplayers; i++) // killough 4/24/98
		players[i].cheats = {};

	// e6y
	// additional params
	{
		const byte* p = demo_p;

		dsda_EvaluateBytesPerTic();

		demo_playerscount = 0;
		demo_tics_count = 0;
		strcpy(demo_len_st, "-");

		for(i = 0; i < g_maxplayers; i++)
		{
			if(playeringame[i])
			{
				demo_playerscount++;
			}
		}

		if(demo_playerscount > 0 && demolength > 0)
		{
			demo_tics_count = dsda_DemoTicsCount(p, demobuffer, demolength);

			snprintf(demo_len_st, sizeof(demo_len_st), "\x1b\x35/%d:%02d",
				demo_tics_count / TicRate / 60,
				(demo_tics_count % (60 * TicRate)) / TicRate);
		}
	}

	return demo_p;
}

void G_StartDemoPlayback(const byte* buffer, int length, const PlaybackBehaviour behaviour)
{
	const byte* demo_p;

	dsda_InitDemoPlayback();
	demo_p = G_ReadDemoHeaderEx(demobuffer, demolength, ReadDemoHeaderFlag::Safe);
	dsda_AttachPlaybackStream(demo_p, demolength, behaviour);

	dsda_InitAutoKeyFrames();
	dsda_InitPlaybackKeyFrames();

	R_SmoothPlaying_Reset(nullptr); // e6y
}

static int LoadDemo(const char* name, const byte** buffer, int* length)
{
	char basename[9];
	int num;
	int len;
	const byte* buf = nullptr;

	if(dsda_CopyExDemo(buffer, length))
		return true;

	ExtractFileBase(name, basename);
	basename[8] = 0;

	// check ns_demos namespace first, then ns_global
	num = W_CheckNumForName2(basename, LumpNamespace::Demos);

	if(num == LumpNotFound)
		num = W_CheckNumForName(basename);

	if(num == LumpNotFound)
		return false;

	buf = static_cast<decltype(buf)>(W_LumpByNum(num));
	len = W_LumpLength(num);

	if(len > 0)
	{
		if(buffer)
			*buffer = buf;
		if(length)
			*length = len;
	}

	return (len > 0);
}


void G_DoPlayDemo()
{
	if(LoadDemo(defdemoname, &demobuffer, &demolength))
	{
		G_StartDemoPlayback(demobuffer, demolength, PlaybackBehaviour::Normal);

		if(dsda_Flag(ArgId::TrackPlayback))
			dsda_ResetSplits();

		Log::Info("Playing demo:\n  Name: {}\n  Compatibility: {}\n",
			defdemoname, comp_lev_str[std::to_underlying(compatibility_level)]);

		gameaction = GameAction::Nothing;
	}
	else
	{
		// e6y
		// Do not exit if corresponding demo lump is not found.
		// It makes sense for Plutonia and TNT IWADs, which have no DEMO4 lump,
		// but DEMO4 should be in a demo cycle as real Plutonia and TNT have.
		//
		// Plutonia/Tnt executables exit with "W_GetNumForName: DEMO4 not found"
		// message after playing of DEMO3, because DEMO4 is not present
		// in the corresponding IWADs.
		D_StartTitle();            // Start the title screen
		gamestate = GameState::Demoscreen; // And set the game state accordingly
	}
}

/* G_CheckDemoStatus
 *
 * Called after a death or level completion to allow demos to be cleaned up
 * Returns true if a new demo loop action will take place
 */
dboolean G_CheckDemoStatus()
{
	dsda_EvaluateSkipModeCheckDemoStatus();

	if(demorecording)
	{
		dsda_EndDemoRecording();

		return false; // killough
	}

	if(timingdemo)
	{
		int endtime = dsda_GetTickRealTime();
		// killough -- added fps information and made it work for longer demos:
		unsigned realtics = endtime - starttime;

		M_SaveDefaults();

		Log::Info("Timed {} gametics in {} realtics = {:.1f} frames per second\n",
			static_cast<uint32_t>(gametic), realtics,
			static_cast<uint32_t>(gametic) * static_cast<double>(TicRate) / realtics);

		if(dsda_IntConfig(ConfigId::DemoEndQuit))
			I_SafeExit(0);
		else
		{
			timingdemo = false;
			dsda_ClearPlaybackStream();
			return false;
		}
	}

	if(demoplayback)
	{
		if(userdemo)
		{
			if(dsda_IntConfig(ConfigId::DemoEndQuit))
				I_SafeExit(0); // killough
			else
			{
				dsda_ClearPlaybackStream();
				return false;
			}
		}

		G_ReloadDefaults(); // killough 3/1/98
		netgame = false;    // killough 3/29/98
		deathmatch = false;
		D_AdvanceDemo();
		return true;
	}
	return false;
}

//e6y
void P_WalkTicker()
{
	int strafe;
	int speed;
	int tspeed;
	int turnheld;
	int forward;
	int side;
	int angturn;

	if(!walkcamera.type || menuactive != MenuActive::Inactive)
		return;

	G_SetSpeed(false);

	strafe = dsda_InputActive(InputId::Strafe);
	speed = dsda_AutoRun() || dsda_InputActive(InputId::Speed); // phares

	forward = side = 0;
	angturn = 0;
	turnheld = 0;

	// use two stage accelerative turning on the keyboard
	if(dsda_InputActive(InputId::Turnright) || dsda_InputActive(InputId::Turnleft))
		++turnheld;
	else
		turnheld = 0;

	if(turnheld < SlowTurnTics)
		tspeed = 0; // slow turn
	else
		tspeed = speed; // phares

	// let movement keys cancel each other out

	if(strafe)
	{
		if(dsda_InputActive(InputId::Turnright))
			side += sidemove[speed];
		if(dsda_InputActive(InputId::Turnleft))
			side -= sidemove[speed];
	}
	else
	{
		if(dsda_InputActive(InputId::Turnright))
			angturn -= angleturn[tspeed];
		if(dsda_InputActive(InputId::Turnleft))
			angturn += angleturn[tspeed];
	}

	if(dsda_InputActive(InputId::Forward))
		forward += forwardmove[speed];
	if(dsda_InputActive(InputId::Backward))
		forward -= forwardmove[speed];
	if(dsda_InputActive(InputId::Straferight))
		side += sidemove[speed];
	if(dsda_InputActive(InputId::Strafeleft))
		side -= sidemove[speed];

	if(dsda_IntConfig(ConfigId::Vertmouse))
		forward += mousey;

	if(strafe)
		side += mousex / 4; /* mead  Don't want to strafe as fast as turns.*/
	else
		angturn -= mousex; /* mead now have enough dynamic range 2-10-00 */

	G_ConvertAnalogMotion(speed, &forward, &side);

	walkcamera.angle += ((angturn / 8) << AngleToFineShift);
	if(dsda_FreeAim())
	{
		walkcamera.pitch += ((mlooky / 8) << AngleToFineShift);
		CheckPitch((signed int*)&walkcamera.pitch);
	}

	if(dsda_InputActive(InputId::Fire))
	{
		walkcamera.x = players[0].mo->x;
		walkcamera.y = players[0].mo->y;
		walkcamera.angle = players[0].mo->angle;
		walkcamera.pitch = dsda_PlayerPitch(&players[0]);
	}

	if(forward > MaxPlayerMove())
		forward = MaxPlayerMove();
	else if(forward < -MaxPlayerMove())
		forward = -MaxPlayerMove();
	if(side > MaxPlayerMove())
		side = MaxPlayerMove();
	else if(side < -MaxPlayerMove())
		side = -MaxPlayerMove();

	// moving forward
	walkcamera.x += FixedMul((OriginalFriction / 4) * forward,
		finecosine[walkcamera.angle >> AngleToFineShift]);
	walkcamera.y += FixedMul((OriginalFriction / 4) * forward,
		finesine[walkcamera.angle >> AngleToFineShift]);

	// strafing
	walkcamera.x += FixedMul((OriginalFriction / 6) * side,
		finecosine[(walkcamera.angle -
			Angle90) >> AngleToFineShift]);
	walkcamera.y += FixedMul((OriginalFriction / 6) * side,
		finesine[(walkcamera.angle - Angle90) >> AngleToFineShift]);

	{
		sector_t* sec = R_PointInSector(walkcamera.x, walkcamera.y);
		walkcamera.z = sec->floorheight + 41 * FRACUNIT;
	}

	G_ResetMotion();
}

void P_ResetWalkcam()
{
	if(walkcamera.type)
	{
		walkcamera.PrevX = walkcamera.x;
		walkcamera.PrevY = walkcamera.y;
		walkcamera.PrevZ = walkcamera.z;
		walkcamera.PrevAngle = walkcamera.angle;
		walkcamera.PrevPitch = walkcamera.pitch;
	}
}

void P_SyncWalkcam(dboolean sync_coords, dboolean sync_sight)
{
	if(!walkcamera.type)
		return;

	if(players[displayplayer].mo)
	{
		if(sync_sight)
		{
			walkcamera.angle = players[displayplayer].mo->angle;
			walkcamera.pitch = dsda_PlayerPitch(&players[displayplayer]);
		}

		if(sync_coords)
		{
			walkcamera.x = players[displayplayer].mo->x;
			walkcamera.y = players[displayplayer].mo->y;
		}
	}
}

//e6y
void G_ContinueDemo(const char* playback_name)
{
	if(LoadDemo(playback_name, &demobuffer, &demolength))
	{
		G_StartDemoPlayback(demobuffer, demolength, PlaybackBehaviour::JoinOnEnd);

		dsda_InitDemoRecording();
		G_BeginRecording();
	}
}

// heretic

static dboolean InventoryMoveLeft()
{
	player_t* plr;

	plr = &players[consoleplayer];

	if(R_FullView())
	{
		inv_ptr--;
		if(inv_ptr < 0)
		{
			inv_ptr = 0;
		}
		plr->readyArtifact = static_cast<ArtiType>(plr->inventory[inv_ptr].type);
		return true;
	}

	inventoryTics = 5 * TicRate;
	if(!inventory)
	{
		inventory = true;
		return false;
	}
	inv_ptr--;
	if(inv_ptr < 0)
	{
		inv_ptr = 0;
	}
	else
	{
		curpos--;
		if(curpos < 0)
		{
			curpos = 0;
		}
	}
	return true;
}

static dboolean InventoryMoveRight()
{
	player_t* plr;

	plr = &players[consoleplayer];

	if(R_FullView())
	{
		inv_ptr++;
		if(inv_ptr >= plr->inventorySlotNum)
		{
			inv_ptr--;
			if(inv_ptr < 0)
				inv_ptr = 0;
		}
		plr->readyArtifact = static_cast<ArtiType>(plr->inventory[inv_ptr].type);
		return true;
	}

	inventoryTics = 5 * TicRate;
	if(!inventory)
	{
		inventory = true;
		return false;
	}
	inv_ptr++;
	if(inv_ptr >= plr->inventorySlotNum)
	{
		inv_ptr--;
		if(inv_ptr < 0)
			inv_ptr = 0;
	}
	else
	{
		curpos++;
		if(curpos > 6)
		{
			curpos = 6;
		}
	}
	return true;
}

// hexen

void G_Completed(int map, int position, const LeaveFlag flags, angle_t angle)
{
	if(hexen && gamemode == GameMode::Shareware && map > 4)
	{
		P_SetMessage(&players[consoleplayer], "ACCESS DENIED -- DEMO", true);
		S_StartVoidSound(SfxId::HexenChat);
		return;
	}

	secretexit = false;
	gameaction = GameAction::Completed;
	dsda_UpdateLeaveData(map, position, flags, angle);
}

static void G_DoTeleportNewMap()
{
	// The position comes from the map and may not exist, so use the default one.
	if(!IsPlayerStartPosition(leave_data.position))
		leave_data.position = 0;

	SV_MapTeleport(leave_data.map, leave_data.position);
	gamestate = GameState::Level;
	gameaction = GameAction::Nothing;
	RebornPosition = leave_data.position;
	dsda_EvaluateSkipModeDoTeleportNewMap();
}

void Hexen_G_DoReborn(int playernum)
{
	int i;
	dboolean oldWeaponowned[std::to_underlying(WeaponType::HexenCount)];
	dboolean oldKeys[std::to_underlying(Card::Count)];
	WeaponPiece oldPieces;
	dboolean foundSpot;
	int bestWeapon;

	if(!netgame)
	{
		gameaction = GameAction::LoadLevel;
	}
	else
	{
		// Net-game
		players[playernum].mo->player = nullptr; // Dissassociate the corpse

		if(deathmatch)
		{
			// Spawn at random spot if in death match
			G_DeathMatchSpawnPlayer(playernum);
			return;
		}

		// Cooperative net-play, retain keys and weapons
		for(i = 0; i < std::to_underlying(Card::Count); ++i)
			oldKeys[i] = players[playernum].cards[i];
		oldPieces = players[playernum].pieces;
		for(i = 0; i < std::to_underlying(WeaponType::HexenCount); i++)
		{
			oldWeaponowned[i] = players[playernum].weaponowned[i];
		}

		foundSpot = false;
		if(G_CheckSpot(playernum, &playerstarts[RebornPosition][playernum]))
		{
			// Appropriate player start spot is open
			P_SpawnPlayer(playernum, &playerstarts[RebornPosition][playernum]);
			foundSpot = true;
		}
		else
		{
			// Try to spawn at one of the other player start spots
			for(i = 0; i < g_maxplayers; i++)
			{
				if(G_CheckSpot(playernum, &playerstarts[RebornPosition][i]))
				{
					// Found an open start spot

					// Fake as other player
					playerstarts[RebornPosition][i].type = playernum + 1;
					P_SpawnPlayer(playernum, &playerstarts[RebornPosition][i]);

					// Restore proper player type
					playerstarts[RebornPosition][i].type = i + 1;

					foundSpot = true;
					break;
				}
			}
		}

		if(foundSpot == false)
		{
			// Player's going to be inside something
			P_SpawnPlayer(playernum, &playerstarts[RebornPosition][playernum]);
		}

		// Restore keys and weapons
		for(i = 0; i < std::to_underlying(Card::Count); ++i)
			players[playernum].cards[i] = oldKeys[i];
		players[playernum].pieces = oldPieces;
		for(bestWeapon = 0, i = 0; i < std::to_underlying(WeaponType::HexenCount); i++)
		{
			if(oldWeaponowned[i])
			{
				bestWeapon = i;
				players[playernum].weaponowned[i] = true;
			}
		}
		players[playernum].ammo[std::to_underlying(AmmoType::Mana1)] = 25;
		players[playernum].ammo[std::to_underlying(AmmoType::Mana2)] = 25;
		if(bestWeapon)
		{
			// Bring up the best weapon
			players[playernum].pendingweapon = static_cast<WeaponType>(bestWeapon);
		}
	}
}

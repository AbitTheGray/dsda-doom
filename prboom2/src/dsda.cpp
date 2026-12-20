// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Tools

#include <utility>

#include <math.h>
#include <stdlib.h>
#include <stdio.h>

#include "doomstat.hpp"
#include "p_inter.hpp"
#include "p_tick.hpp"
#include "g_game.hpp"
#include "sounds.hpp"
#include "s_sound.hpp"
#include "am_map.hpp"
#include "d_main.hpp"

#include "dsda/analysis.hpp"
#include "dsda/args.hpp"
#include "dsda/build.hpp"
#include "dsda/demo.hpp"
#include "dsda/exhud.hpp"
#include "dsda/features.hpp"
#include "dsda/ghost.hpp"
#include "dsda/key_frame.hpp"
#include "dsda/messenger.hpp"
#include "dsda/mouse.hpp"
#include "dsda/settings.hpp"
#include "dsda/skill_info.hpp"
#include "dsda/split_tracker.hpp"
#include "dsda/tracker.hpp"
#include "dsda/wad_stats.hpp"
#include "dsda.hpp"

// The damage a telefrag deals (the stomp in `p_map.cpp`).
static constexpr int32_t TelefragDamage = 10000;

// command-line toggles
static int dsda_track_pacifist;
static int dsda_track_100k;
static int dsda_track_reality;

int dsda_last_leveltime;
int dsda_last_gamemap;
int dsda_startmap;
static int dsda_movie_target;
static dboolean dsda_any_map_completed;

// other
int dsda_max_kill_requirement;
static int dsda_session_attempts = 1;

static int turbo_scale;
static int start_in_build_mode;

static int line_activation[2][MaxLineActivations + 1];
static int line_activation_frame;
static int line_activation_index;

static int dsda_time_keys;
static int dsda_time_use;
static int dsda_time_secrets;

static dboolean dsda_IsWeapon(mobj_t* thing);
static void dsda_DisplayNotification(const char* msg);

dboolean dsda_ILComplete()
{
	return dsda_any_map_completed && dsda_last_gamemap == dsda_startmap && !dsda_movie_target;
}

dboolean dsda_MovieComplete()
{
	return dsda_any_map_completed && dsda_last_gamemap == dsda_movie_target && dsda_movie_target;
}

void dsda_WatchLineActivation(line_t* line, mobj_t* mo)
{
	if(mo && mo->player)
	{
		if(line_activation_index < MaxLineActivations)
		{
			line_activation[line_activation_frame][line_activation_index] = line->iLineID;
			++line_activation_index;
			line_activation[line_activation_frame][line_activation_index] = -1;
		}

		++line->player_activations;
	}
}

int* dsda_PlayerActivatedLines()
{
	return line_activation[!line_activation_frame];
}

static void dsda_FlipLineActivationTracker()
{
	line_activation_frame = !line_activation_frame;
	line_activation_index = 0;

	line_activation[line_activation_frame][line_activation_index] = -1;
}

static void dsda_ResetLineActivationTracker()
{
	line_activation[0][0] = -1;
	line_activation[1][0] = -1;
}

static void dsda_HandleTurbo()
{
	dsda_arg_t* arg;

	arg = dsda_Arg(ArgId::Turbo);

	if(arg->found)
		turbo_scale = arg->value.v_int;

	if(turbo_scale > 100)
		dsda_ToggleBuildTurbo();
}

int dsda_TurboScale()
{
	return turbo_scale;
}

static dboolean frozen_mode;

dboolean dsda_FrozenMode()
{
	return frozen_mode;
}

void dsda_ToggleFrozenMode()
{
	if(demorecording || demoplayback)
		return;

	frozen_mode = !frozen_mode;
}

static void dsda_HandleBuild()
{
	start_in_build_mode = dsda_Flag(ArgId::Build);
}

int dsda_StartInBuildMode()
{
	return start_in_build_mode;
}

void dsda_ReadCommandLine()
{
	dsda_arg_t* arg;
	int dsda_time_all;

	dsda_track_pacifist = dsda_Flag(ArgId::TrackPacifist);
	dsda_track_100k = dsda_Flag(ArgId::Track100k);
	dsda_track_reality = dsda_Flag(ArgId::TrackReality);
	dsda_analysis = dsda_Flag(ArgId::Analysis);
	dsda_time_keys = dsda_SimpleIntArg(ArgId::TimeKeys);
	dsda_time_use = dsda_SimpleIntArg(ArgId::TimeUse);
	dsda_time_secrets = dsda_SimpleIntArg(ArgId::TimeSecrets);
	dsda_time_all = dsda_SimpleIntArg(ArgId::TimeAll);

	if((arg = dsda_Arg(ArgId::Movie))->found)
		dsda_movie_target = arg->value.v_int;

	if(dsda_time_all)
	{
		dsda_time_keys = dsda_time_all;
		dsda_time_use = dsda_time_all;
		dsda_time_secrets = dsda_time_all;
	}

	arg = dsda_Arg(ArgId::ExportGhost);
	if(arg->found)
		dsda_InitGhostExport(arg->value.v_string);

	dsda_HandleTurbo();
	dsda_HandleBuild();

	arg = dsda_Arg(ArgId::ImportGhost);
	if(arg->found)
		dsda_InitGhostImport(arg->value.v_string_array, arg->count);

	dsda_InitAutoKeyFrames();
	dsda_InitCommandHistory();
}

static int dsda_shown_attempt = 0;

int dsda_SessionAttempts()
{
	return dsda_session_attempts;
}

void dsda_DisplayNotifications()
{
	if(dsda_ShowDemoAttempts() && dsda_session_attempts > dsda_shown_attempt)
	{
		Message::Add("Attempt {} / {}", dsda_session_attempts, dsda_DemoAttempts());

		dsda_shown_attempt = dsda_session_attempts;
	}

	if(!dsda_run_stats.pacifist && dsda_track_pacifist && !dsda_analysis_notes.pacifistShown)
	{
		dsda_analysis_notes.pacifistShown = true;
		dsda_DisplayNotification("Not pacifist!");
	}

	if(dsda_map_tracking.hundredKills && dsda_track_100k && !dsda_map_tracking.hundredKillsNoteShown)
	{
		dsda_TrackFeature(FeatureFlag::Track100k);

		dsda_map_tracking.hundredKillsNoteShown = true;
		dsda_DisplayNotification("100K achieved!");
	}

	if(!dsda_run_stats.reality && dsda_track_reality && !dsda_analysis_notes.almostRealityShown)
	{
		if(!dsda_run_stats.almostReality && !dsda_analysis_notes.almostRealityShown)
		{
			dsda_analysis_notes.almostRealityShown = true;
			dsda_DisplayNotification("Not reality / almost reality!");
		}
		else if(!dsda_analysis_notes.realityShown)
		{
			dsda_analysis_notes.realityShown = true;
			dsda_DisplayNotification("Almost reality!");
		}
	}
}

void dsda_DecomposeILTime(dsda_level_time_t* level_time)
{
	level_time->m = dsda_last_leveltime / TicRate / 60;
	level_time->s = (dsda_last_leveltime % (60 * TicRate)) / TicRate;
	level_time->t = round(100.f * (dsda_last_leveltime % TicRate) / TicRate);
}

void dsda_DecomposeMovieTime(dsda_movie_time_t* total_time)
{
	total_time->h = totalleveltimes / TicRate / 60 / 60;
	total_time->m = (totalleveltimes % (60 * 60 * TicRate)) / TicRate / 60;
	total_time->s = (totalleveltimes % (60 * TicRate)) / TicRate;
}

static void dsda_DisplayNotification(const char* msg)
{
	S_StartVoidSound(gamemode == GameMode::Commercial ? SfxId::Radio : SfxId::Itmbk);
	Message::Add("{}", msg);
}

void dsda_WatchReborn(int playernum)
{
	dsda_run_stats.reborn = true;
}

void dsda_WatchCard(Card card)
{
	if(dsda_time_keys)
		switch(card)
		{
			case Card::BlueCard:
			case Card::BlueSkull:
				dsda_AddSplit(SplitClass::BlueKey, dsda_time_keys);
				break;
			case Card::YellowCard:
			case Card::YellowSkull:
				dsda_AddSplit(SplitClass::YellowKey, dsda_time_keys);
				break;
			case Card::RedCard:
			case Card::RedSkull:
				dsda_AddSplit(SplitClass::RedKey, dsda_time_keys);
				break;
			default:
				break;
		}
}

[[nodiscard]]
static bool dsda_IsIconSpawn(const mobj_t* mo)
{
	return (mo->intflags & MobjIntFlag::SpawnedByIcon) != MobjIntFlag{};
}

[[nodiscard]]
static bool dsda_IsDSparilSpawn(const mobj_t* mo)
{
	return (mo->intflags & MobjIntFlag::SpawnedByDSparil) != MobjIntFlag{};
}

[[nodiscard]]
static bool dsda_IsDSparilPhaseSpawn(const mobj_t* mo)
{
	return (mo->intflags & MobjIntFlag::DSparilFirstPhase) != MobjIntFlag{};
}

bool dsda_IsCountedKill(const mobj_t* mo)
{
	return ((mo->flags ^ MobjFlag::CountKill) & (MobjFlag::Friend | MobjFlag::CountKill)) == MobjFlag{};
}

static int player_damage_leveltime;
int player_damage_last_tic;

void dsda_WatchDamage(mobj_t* target, mobj_t* inflictor, mobj_t* source, int damage)
{
	if(
		((source && source->player) || (inflictor && (inflictor->intflags & MobjIntFlag::PlayerDamagedBarrel) != MobjIntFlag{}))
		&& damage != TelefragDamage
	)
	{
		if(!target->player)
		{
			if(leveltime != player_damage_leveltime)
			{
				player_damage_leveltime = leveltime;
				player_damage_last_tic = 0;
			}

			player_damage_last_tic += damage;
		}

		if(target->type == MobjType::Barrel || (heretic && target->type == MobjType::HereticPod))
			target->intflags |= MobjIntFlag::PlayerDamagedBarrel;
		else if(!target->player)
			dsda_run_stats.pacifist = false;
	}

	if(target->player)
	{
		dsda_run_stats.reality = false;

		// "almost reality" means allowing nukage damage
		// we cannot differentiate between crushers and nukage in this scope
		// we account for crushers in dsda_WatchCrush instead
		if(inflictor) dsda_run_stats.almostReality = false;
	}
}

void dsda_WatchDeath(mobj_t* thing)
{
	if((thing->flags & MobjFlag::CountKill) != MobjFlag{})
	{
		++dsda_map_tracking.kills;

		if(dsda_map_tracking.kills >= totalkills) dsda_map_tracking.hundredKills = true;
	}
}

void dsda_WatchKill(player_t* player, mobj_t* target)
{
	player->killcount++;
	if(dsda_IsIconSpawn(target) || dsda_IsDSparilSpawn(target) || dsda_IsDSparilPhaseSpawn(target))
		player->maxkilldiscount++;
	dsda_WadStatsKill();
}

void dsda_WatchResurrection(mobj_t* target, mobj_t* raiser)
{
	int i;

	if(raiser && dsda_IsIconSpawn(raiser))
		target->intflags |= MobjIntFlag::SpawnedByIcon;

	if(!dsda_IsCountedKill(target) || dsda_IsIconSpawn(target))
		return;

	for(i = 0; i < g_maxplayers; ++i)
	{
		if(!playeringame[i] || players[i].killcount == 0) continue;

		if(players[i].killcount > 0)
		{
			players[i].maxkilldiscount++;
			return;
		}
	}
}

void dsda_WatchCrush(mobj_t* thing, int damage)
{
	player_t* player;

	player = thing->player;
	if(!player) return;

	// invincible
	if(
		(damage < 1000 || (!comp[std::to_underlying(CompOption::God)] && ((player->cheats & CheatFlag::GodMode) != CheatFlag{})))
		&& ((player->cheats & CheatFlag::GodMode) != CheatFlag{} || player->powers[std::to_underlying(PowerType::Invulnerability)])
	)
		return;

	dsda_run_stats.almostReality = false;
}

void dsda_WatchSpawn(mobj_t* spawned)
{
	if(
		(spawned->flags & MobjFlag::CountKill) != MobjFlag{}
		|| spawned->type == MobjType::Skull
		|| spawned->type == MobjType::Bossbrain
	)
		dsda_run_stats.anyMonsters = true;

	if(!dsda_run_stats.anyWeapons) dsda_run_stats.anyWeapons = dsda_IsWeapon(spawned);

	if(dsda_IsCountedKill(spawned))
		++dsda_max_kill_requirement;
}

void dsda_WatchFailedSpawn(mobj_t* spawned)
{
	// Fix count from dsda_WatchSpawn
	if(dsda_IsCountedKill(spawned))
		--dsda_max_kill_requirement;
}

void dsda_WatchMorph(mobj_t* morphed)
{
	// Fix count from dsda_WatchSpawn
	if(dsda_IsCountedKill(morphed))
		--dsda_max_kill_requirement;
}

void dsda_WatchUnMorph(mobj_t* morphed)
{
	// Fix count from dsda_WatchSpawn
	if(dsda_IsCountedKill(morphed))
		--dsda_max_kill_requirement;
}

void dsda_WatchIconSpawn(mobj_t* spawned)
{
	spawned->intflags |= MobjIntFlag::SpawnedByIcon;

	// Fix count from dsda_WatchSpawn
	// We can't know inside P_SpawnMobj what the source is
	// This is less invasive than introducing a spawn source concept
	if(dsda_IsCountedKill(spawned))
		--dsda_max_kill_requirement;
}

void dsda_WatchDSparilSpawn(mobj_t* spawned)
{
	spawned->intflags |= MobjIntFlag::SpawnedByDSparil;

	// Fix count from dsda_WatchSpawn, see dsda_WatchIconSpawn
	if(dsda_IsCountedKill(spawned))
		--dsda_max_kill_requirement;
}

// Remove the kill from D'Sparil's first phase
void dsda_WatchDSparilPhaseSpawn(mobj_t* spawned)
{
	if(dsda_IsCountedKill(spawned))
		--dsda_max_kill_requirement;
}

int dsda_MaxKillRequirement()
{
	return dsda_max_kill_requirement;
}

void dsda_SetMaxKillRequirement(const int32_t max_kills)
{
	dsda_max_kill_requirement = max_kills;
}

int32_t dsda_GetCurrentKills()
{
	int32_t kills = 0;

	for(int32_t i = 0; i < g_maxplayers; ++i)
		if(playeringame[i])
		{
			kills += players[i].killcount;

			// With respawning monsters every kill counts, see dsda_GetMaxKills.
			if(!skill_info.respawn_time)
				kills -= players[i].maxkilldiscount;
		}

	return kills;
}

int32_t dsda_GetCurrentItems()
{
	int32_t items = 0;

	for(int32_t i = 0; i < g_maxplayers; ++i)
		if(playeringame[i])
			items += players[i].itemcount;

	return items;
}

int32_t dsda_GetCurrentSecrets()
{
	int32_t secrets = 0;

	for(int32_t i = 0; i < g_maxplayers; ++i)
		if(playeringame[i])
			secrets += players[i].secretcount;

	return secrets;
}

int32_t dsda_GetMaxKills()
{
	return skill_info.respawn_time ? totalkills : dsda_MaxKillRequirement();
}

int32_t dsda_GetMaxItems()
{
	return totalitems;
}

int32_t dsda_GetMaxSecrets()
{
	return totalsecret;
}

bool dsda_IsAllKills()
{
	return dsda_GetCurrentKills() >= dsda_GetMaxKills();
}

bool dsda_IsAllItems()
{
	return dsda_GetCurrentItems() >= dsda_GetMaxItems();
}

bool dsda_IsAllSecrets()
{
	return dsda_GetCurrentSecrets() >= dsda_GetMaxSecrets();
}

void dsda_WatchPTickCompleted()
{
	dsda_FlipLineActivationTracker();
}

void dsda_WatchCommand()
{
	int i;
	ticcmd_t* cmd;
	dsda_pclass_t* player_class;

	for(i = 0; i < g_maxplayers; ++i)
	{
		if(!playeringame[i]) continue;

		cmd = &players[i].cmd;
		player_class = &pclass[players[i].pclass];

		if((cmd->buttons & ButtonCode::Use) != ButtonCode{} && dsda_time_use)
			dsda_AddSplit(SplitClass::Use, dsda_time_use);

		if(cmd->sidemove != 0 || abs(cmd->forwardmove) > player_class->stroller_threshold)
			dsda_run_stats.stroller = false;

		if(
			abs(cmd->sidemove) > player_class->turbo_threshold ||
			abs(cmd->forwardmove) > player_class->turbo_threshold
		)
			dsda_run_stats.turbo = true;
	}

	dsda_AddCommandToCommandDisplay(&players[displayplayer].cmd);

	dsda_ExportGhostFrame();
}

void dsda_WatchLedgeImpact(mobj_t* thing, int target_z)
{
	static int old_gametic;

	if(
		thing->player &&
		gametic - old_gametic > 17 &&
		thing->z > thing->floorz &&
		target_z - thing->z < 32 * FRACUNIT
	)
	{
		old_gametic = gametic;

		if(dsda_CoordinateDisplay())
			Message::Add("Missed ledge by {}\n",
				((target_z - thing->z) >> FRACBITS) - 24
			);
	}
}

void dsda_WatchBeforeLevelSetup()
{
	dsda_map_tracking = {};
	dsda_max_kill_requirement = 0;
}

void dsda_WatchAfterLevelSetup()
{
	dsda_SpawnGhost();
	dsda_ResetTrackers();
	dsda_ResetLineActivationTracker();
	dsda_WadStatsEnterMap();
	player_damage_last_tic = 0;
	player_damage_leveltime = 0;
}

void dsda_WatchNewLevel()
{
	dsda_ResetAutoKeyFrameTimeout();
}

void dsda_WatchLevelCompletion()
{
	thinker_t* th;
	mobj_t* mobj;
	int i;
	int secret_count = 0;
	int kill_count = 0;
	int missed_monsters = 0;

	for(th = thinkercap.next; th != &thinkercap; th = th->next)
	{
		if(th->function != reinterpret_cast<think_t>(P_MobjThinker)) continue;

		mobj = (mobj_t*)th;

		// max rules: everything dead that affects kill counter except icon spawns
		if(
			dsda_IsCountedKill(mobj)
			&& !dsda_IsIconSpawn(mobj)
			&& !dsda_IsDSparilSpawn(mobj)
			&& !dsda_IsDSparilPhaseSpawn(mobj)
			&& mobj->health > 0
		)
		{
			++missed_monsters;
		}

		if(dsda_IsWeapon(mobj))
		{
			++dsda_run_stats.missedWeapons;
			dsda_run_stats.weaponCollector = false;
		}
	}

	dsda_run_stats.missedMonsters += missed_monsters;

	for(i = 0; i < g_maxplayers; ++i)
	{
		if(!playeringame[i]) continue;

		kill_count += players[i].killcount;
		secret_count += players[i].secretcount;
	}

	dsda_run_stats.missedSecrets += (totalsecret - secret_count);

	if(kill_count < totalkills) dsda_run_stats.hundredKills = false;
	if(secret_count < totalsecret) dsda_run_stats.hundredSecrets = false;
	if(totalkills > 0) dsda_run_stats.anyCountedMonsters = true;
	if(totalsecret > 0) dsda_run_stats.anySecrets = true;

	dsda_last_leveltime = leveltime;
	dsda_last_gamemap = gamemap;
	dsda_any_map_completed = true;

	dsda_RecordSplit();
	dsda_WadStatsExitMap(missed_monsters);
}

static dboolean dsda_IsWeapon(mobj_t* thing)
{
	switch(thing->sprite)
	{
		case SpriteId::Bfug:
		case SpriteId::Mgun:
		case SpriteId::Csaw:
		case SpriteId::Laun:
		case SpriteId::Plas:
		case SpriteId::Shot:
		case SpriteId::Sgn2:
			return true;
		default:
			return false;
	}
}

void dsda_WatchWeaponFire(WeaponType weapon)
{
	if(weapon == WeaponType::Fist || weapon == WeaponType::Pistol || weapon == WeaponType::Chainsaw) return;

	dsda_run_stats.tysonWeapons = false;
}

void dsda_WatchSecret()
{
	if(dsda_time_secrets)
		dsda_AddSplit(SplitClass::Secret, dsda_time_secrets);
}

static void dsda_ResetTracking()
{
	dsda_ResetAnalysis();

	dsda_analysis_notes = {};
}

void dsda_WatchDeferredInitNew(int skill, int episode, int map)
{
	dsda_ResetTracking();

	if(!demorecording) return;

	++dsda_session_attempts;

	dsda_QueueQuickstart();

	dsda_ResetRevealMap();
	G_CheckDemoStatus();

	dsda_last_gamemap = 0;
	dsda_last_leveltime = 0;
	dsda_any_map_completed = false;

	dsda_InitDemoRecording();

	boom_basetic = gametic;
	true_basetic = gametic;
}

void dsda_WatchNewGame()
{
	if(!demorecording) return;

	G_BeginRecording();
}

void dsda_WatchLevelReload(int* reloaded)
{
	if(!demorecording || *reloaded) return;

	G_DeferedInitNew(gameskill, gameepisode, startmap);
	*reloaded = 1;
}

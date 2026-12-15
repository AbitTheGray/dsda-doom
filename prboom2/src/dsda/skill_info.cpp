// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Skill Info

#include "doomstat.hpp"
#include "dsda/skill_info.hpp"
#include "g_game.hpp"

#include "dsda/args.hpp"
#include "dsda/configuration.hpp"
#include "dsda/utility.hpp"

#include "skill_info.hpp"

skill_info_t skill_info;

const skill_info_t doom_skill_infos[5] = {
	{
		.ammo_factor = FRACUNIT * 2,
		.damage_factor = FRACUNIT / 2,
		.spawn_filter = 1,
		.key = 'i',
		.name = "I'm too young to die.",
		.pic_name = "M_JKILL",
		.flags = SkillFlag::EasyBossBrain
	},
	{
		.spawn_filter = 2,
		.key = 'h',
		.name = "Hey, not too rough.",
		.pic_name = "M_ROUGH",
		.flags = SkillFlag::EasyBossBrain
	},
	{
		.spawn_filter = 3,
		.key = 'h',
		.name = "Hurt me plenty.",
		.pic_name = "M_HURT",
		.flags = {}
	},
	{
		.spawn_filter = 4,
		.key = 'u',
		.name = "Ultra-Violence.",
		.pic_name = "M_ULTRA",
		.flags = {}
	},
	{
		.ammo_factor = FRACUNIT * 2,
		.respawn_time = 12,
		.spawn_filter = 5,
		.key = 'n',
		.name = "Nightmare!",
		.pic_name = "M_NMARE",
		.flags = SkillFlag::FastMonsters | SkillFlag::InstantReaction | SkillFlag::MustConfirm
	},
};

const skill_info_t heretic_skill_infos[5] = {
	{
		.ammo_factor = FRACUNIT * 3 / 2,
		.damage_factor = FRACUNIT / 2,
		.spawn_filter = 1,
		.name = "THOU NEEDETH A WET-NURSE",
		.flags = SkillFlag::AutoUseHealth
	},
	{
		.spawn_filter = 2,
		.name = "YELLOWBELLIES-R-US",
		.flags = {}
	},
	{
		.spawn_filter = 3,
		.name = "BRINGEST THEM ONETH",
		.flags = {}
	},
	{
		.spawn_filter = 4,
		.name = "THOU ART A SMITE-MEISTER",
		.flags = {}
	},
	{
		.ammo_factor = FRACUNIT * 3 / 2,
		.spawn_filter = 5,
		.name = "BLACK PLAGUE POSSESSES THEE",
		.flags = SkillFlag::FastMonsters | SkillFlag::InstantReaction
	},
};

const skill_info_t hexen_skill_infos[5] = {
	{
		.ammo_factor = FRACUNIT * 3 / 2,
		.damage_factor = FRACUNIT / 2,
		.spawn_filter = 1,
		.flags = SkillFlag::AutoUseHealth
	},
	{
		.spawn_filter = 2,
		.flags = {}
	},
	{
		.spawn_filter = 3,
		.flags = {}
	},
	{
		.spawn_filter = 4,
		.flags = {}
	},
	{
		.ammo_factor = FRACUNIT * 3 / 2,
		.spawn_filter = 5,
		.flags = SkillFlag::FastMonsters | SkillFlag::InstantReaction
	},
};

// TODO: possible future cross-port standard for custom skill definitions
// one day... maybe, one day...
int num_skills = 5;
skill_info_t* skill_infos;

static void dsda_CopyFactor(fixed_t* dest, const char* source)
{
	// We will compute integers with these,
	// and common human values (i.e., not powers of 2) are rounded down.
	// Add 1 (= 1/2^16) to yield expected results.
	// Otherwise, 0.2 * 15 would be 2 instead of 3.

	if(source)
		*dest = dsda_StringToFixed(source) + 1;
}

void dsda_InitSkills()
{
	const skill_info_t* original_skill_infos;

	skill_infos = static_cast<skill_info_t*>(Z_Calloc(num_skills, sizeof(*skill_infos)));

	original_skill_infos = hexen ? hexen_skill_infos : heretic ? heretic_skill_infos : doom_skill_infos;
	for(int i = 0; i < 5; ++i)
		skill_infos[i] = original_skill_infos[i];
}

// At startup, set-up temp game modifier configs based off args / persistent cfgs
// Only set once, as modifiers can break away from args
//
// "Always Pistol Start" is the only persistent cfg (saved in cfg file)
//

// During demo recording/playback only use args, else use cfgs
static void dsda_ResetGameModifiers()
{
	pistolstart = (allow_incompatibility ? dsda_IntConfig(ConfigId::PistolStart) : false); // pistolstart not allowed in demos
	respawnparm = (allow_incompatibility ? dsda_IntConfig(ConfigId::RespawnMonsters) : dsda_Flag(ArgId::Respawn));
	fastparm = (allow_incompatibility ? dsda_IntConfig(ConfigId::FastMonsters) : dsda_Flag(ArgId::Fast));
	nomonsters = (allow_incompatibility ? dsda_IntConfig(ConfigId::NoMonsters) : dsda_Flag(ArgId::Nomonsters));
	coop_spawns = (allow_incompatibility ? dsda_IntConfig(ConfigId::CoopSpawns) : dsda_Flag(ArgId::CoopSpawns));
}

void dsda_InitGameModifiers()
{
	if(dsda_Flag(ArgId::PistolStart) || dsda_IntConfig(ConfigId::AlwaysPistolStart))
		dsda_UpdateIntConfig(ConfigId::PistolStart, true, true);
	if(dsda_Flag(ArgId::Respawn))
		dsda_UpdateIntConfig(ConfigId::RespawnMonsters, true, true);
	if(dsda_Flag(ArgId::Fast))
		dsda_UpdateIntConfig(ConfigId::FastMonsters, true, true);
	if(dsda_Flag(ArgId::Nomonsters))
		dsda_UpdateIntConfig(ConfigId::NoMonsters, true, true);
	if(dsda_Flag(ArgId::CoopSpawns))
		dsda_UpdateIntConfig(ConfigId::CoopSpawns, true, true);

	// Pistol-start config can reset other modifier configs
	// Explicitly refresh everything for configs to match args
	dsda_ResetGameModifiers();
}

// if "Pistol Start" is disabled, disable "Always Pistol Start" (avoid impossible condition)
void dsda_RefreshPistolStart()
{
	dboolean pistol_start_conflict = dsda_IntConfig(ConfigId::AlwaysPistolStart) && !dsda_IntConfig(ConfigId::PistolStart);

	// Fix pistolstart option "conflict"
	if(allow_incompatibility || in_game)
		if(pistol_start_conflict)
			dsda_UpdateIntConfig(ConfigId::AlwaysPistolStart, false, true);

	// Refresh pistolstart status
	dsda_ResetGameModifiers();
}

// if "Always Pistol Start" is enabled, enable "Pistol Start" (avoid impossible condition)
void dsda_RefreshAlwaysPistolStart()
{
	dboolean pistol_start_conflict = dsda_IntConfig(ConfigId::AlwaysPistolStart) && !dsda_IntConfig(ConfigId::PistolStart);

	// Fix pistolstart option "conflict"
	if(allow_incompatibility || in_game)
		if(pistol_start_conflict)
			dsda_UpdateIntConfig(ConfigId::PistolStart, true, true);

	// Refresh pistolstart status
	dsda_ResetGameModifiers();
}

void dsda_RefreshGameSkill()
{

	if(allow_incompatibility)
		dsda_ResetGameModifiers();

	skill_info = skill_infos[gameskill];

	if(respawnparm && !skill_info.respawn_time)
		skill_info.respawn_time = 12;

	if(fastparm)
		skill_info.flags |= SkillFlag::FastMonsters;

	if(coop_spawns)
		skill_info.flags |= SkillFlag::SpawnMulti;

	G_RefreshFastMonsters();
}

void dsda_UpdateGameSkill(int skill)
{
	if(skill > num_skills - 1)
		skill = num_skills - 1;

	gameskill = skill;
	dsda_RefreshGameSkill();
}

void dsda_AlterGameFlags()
{
	if(!allow_incompatibility || !in_game)
		return;

	dsda_RefreshGameSkill();
}

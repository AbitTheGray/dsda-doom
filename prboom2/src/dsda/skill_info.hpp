// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Skill Info

#pragma once

#include "doomdef.hpp"
#include "m_fixed.hpp"

#include "cpp/Util.hpp"

// Properties of a skill level (bits 6 and 11 are unused, as upstream).
enum struct SkillFlag : uint16_t
{
	SpawnMulti = Bit<uint16_t>(0u),
	FastMonsters = Bit<uint16_t>(1u),
	InstantReaction = Bit<uint16_t>(2u),
	DisableCheats = Bit<uint16_t>(3u),
	NoPain = Bit<uint16_t>(4u),
	DefaultSkill = Bit<uint16_t>(5u),
	PlayerRespawn = Bit<uint16_t>(7u),
	EasyBossBrain = Bit<uint16_t>(8u),
	MustConfirm = Bit<uint16_t>(9u),
	AutoUseHealth = Bit<uint16_t>(10u),
	NoMonsters = Bit<uint16_t>(12u),
};
ENUM_FLAGS_FUNC(SkillFlag)

#ifdef __cplusplus
extern "C"
{
#endif


typedef struct
{
	fixed_t ammo_factor;
	fixed_t damage_factor;
	fixed_t armor_factor;
	fixed_t health_factor;
	fixed_t monster_health_factor;
	fixed_t friend_health_factor;
	int respawn_time;
	int spawn_filter;
	char key;
	const char* must_confirm;
	const char* name;
	const char* pic_name;
	int text_color;
	SkillFlag flags;
} skill_info_t;

extern skill_info_t skill_info;
extern skill_info_t* skill_infos;

// How many skills there are, the custom skill included.
extern int num_skills;
// How many of them are the game's own.
extern int num_og_skills;

// The settings of the custom skill (`dsda_skill_...`), which `dsda_UpdateCustomSkill` turns into a skill.
extern int32_t cskill_spawn_filter;
extern int32_t cskill_ammo_factor;
extern int32_t cskill_damage_factor;
extern int32_t cskill_armor_factor;
extern int32_t cskill_health_factor;
extern int32_t cskill_monster_hp_factor;
extern int32_t cskill_friend_hp_factor;
extern int32_t cskill_respawn;
extern int32_t cskill_respawn_time;
extern int32_t cskill_coop_spawns;
extern int32_t cskill_no_monsters;
extern int32_t cskill_fast_monsters;
extern int32_t cskill_aggressive;
extern int32_t cskill_no_pain;
extern int32_t cskill_easy_brain;
extern int32_t cskill_auto_use_hp;

void dsda_InitSkills();
void dsda_RefreshGameSkill();
void dsda_UpdateGameSkill(int skill);

// Fills in the custom skill from its settings and switches the game to it.
void dsda_UpdateCustomSkill(int32_t custom_skill_num);
// Offers the custom skill, except in demos and net games.
void dsda_CheckCustomSkill();

void dsda_AlterGameFlags();
void dsda_InitGameModifiers();
void dsda_RefreshPistolStart();
void dsda_RefreshAlwaysPistolStart();

#ifdef __cplusplus
}
#endif

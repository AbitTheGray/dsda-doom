// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *  Thing events, and dehacked specified numbers controlling them.
 */

#pragma once

#include <utility>

#include "d_player.hpp"
#include "p_mobj.hpp"

// hexen: the names of the keys, for the "YOU NEED THE ..." messages (p_inter.cpp).
extern const char* TextKeyMessages[];

inline constexpr int32_t BonusAdd = 6;

/* follow a player exlusively for 3 seconds */
inline constexpr int32_t BaseThreshold = 100;

// heretic
inline constexpr int32_t MaxChickenHealth = 30;

// hexen
inline constexpr int32_t MaxMorphHealth = 30;

#ifdef __cplusplus
extern "C"
{
#endif

dboolean P_GivePower(player_t*, PowerType);
void P_TouchSpecialThing(mobj_t* special, mobj_t* toucher);
void P_DamageMobj(mobj_t* target, mobj_t* inflictor, mobj_t* source, int damage);
void P_HealMobj(mobj_t* mo, int num);

// Whether the thing runs the action when it dies, normally or by an extreme death.
[[nodiscard]]
bool P_MobjHasDeathAction(const mobj_t* mo, actionf_t action);
int P_PlayerHealthIncrease(int value);

/* killough 5/2/98: moved from d_deh.c, g_game.c, m_misc.c, others: */

extern int god_health; /* Ty 03/09/98 - deh support, see also p_inter.c */
extern int idfa_armor;
extern int idfa_armor_class;
extern int idkfa_armor;
extern int idkfa_armor_class; /* Ty - end */
/* Ty 03/13/98 - externalized initial settings for respawned player */
extern int initial_health;
extern int initial_bullets;
extern int maxhealth;
extern int maxhealthbonus;
extern int max_armor;
extern int green_armor_class;
extern int blue_armor_class;
extern int max_soul;
extern int soul_health;
extern int mega_health;
extern int bfgcells;
extern int monsters_infight; // e6y: Dehacked support - monsters infight
extern int maxammo[], clipammo[];

// heretic

extern int GetWeaponAmmo[std::to_underlying(WeaponType::Count)];

dboolean P_GiveBody(player_t* player, int num);
void P_SetMessage(player_t* player, const char* message, dboolean ultmsg);
dboolean P_GiveArtifact(player_t* player, ArtiType arti, mobj_t* mo);
dboolean Heretic_P_GiveWeapon(player_t* player, WeaponType weapon);
void P_SetDormantArtifact(mobj_t* arti);
void P_HideSpecialThing(mobj_t* thing);
dboolean P_ChickenMorphPlayer(player_t* player);
dboolean P_ChickenMorph(mobj_t* target);
void P_TouchWhirlwind(mobj_t* target);
void P_MinotaurSlam(mobj_t* source, mobj_t* target);
dboolean P_AutoUseChaosDevice(player_t* player);
void P_AutoUseHealth(player_t* player, int saveHealth);

// hexen

void P_SetYellowMessage(player_t* player, const char* message, dboolean ultmsg);
void P_FallingDamage(player_t* player);
void P_PoisonPlayer(player_t* player, mobj_t* poisoner, int poison);
void P_PoisonDamage(player_t* player, mobj_t* source, int damage, dboolean playPainSound);
dboolean P_GiveMana(player_t* player, manatype_t mana, int count);
dboolean Hexen_P_GiveArmor(player_t* player, ArmorType armortype, int amount);
dboolean P_MorphPlayer(player_t* player);

// Action functions of Heretic and Hexen (heretic/info.cpp, hexen/info.cpp)
void A_RestoreArtifact(mobj_t* arti);
void A_RestoreSpecialThing1(mobj_t* thing);
void A_RestoreSpecialThing2(mobj_t* thing);

dboolean P_GiveWeapon(player_t* player, WeaponType weapon, dboolean dropped);

#ifdef __cplusplus
}
#endif

void TryPickupWeapon(player_t* player, PClass weaponClass,
	WeaponType weaponType, mobj_t* weapon,
	const char* message);

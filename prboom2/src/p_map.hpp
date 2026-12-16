// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *      Map functions
 */

#pragma once

#include "r_defs.hpp"
#include "d_player.hpp"

#include "cpp/Util.hpp"

// How P_RadiusAttack treats things.
enum struct BombFlag : uint8_t
{
	DamageSource = Bit<uint8_t>(0u), // also hurts the thing that caused the explosion
	Horizontal = Bit<uint8_t>(1u),   // no vertical thrust (zdoom map format)
};
ENUM_FLAGS_FUNC(BombFlag)

inline constexpr fixed_t UseRange = 64 * FRACUNIT;
inline constexpr fixed_t MeleeRange = 64 * FRACUNIT;
inline constexpr fixed_t MissileRange = 32 * 64 * FRACUNIT;

// a couple of explicit constants for non-melee things that used to use MeleeRange
inline constexpr fixed_t WakeUpRange = 64 * FRACUNIT;
inline constexpr fixed_t SneakRange = 128 * FRACUNIT;

// MaxRadius is for precalculated sector block boxes the spider demon
// is larger, but we do not have any moving sectors nearby
inline constexpr fixed_t MaxRadius = 32 * FRACUNIT;

//e6y
inline constexpr int32_t StairsUninitializedCrushFieldValue = -2;

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct
{
	mobj_t* source;
	mobj_t* spot;
	int damage;
	int distance;
	BombFlag flags;
} bomb_t;

// killough 3/15/98: add fourth argument to P_TryMove
dboolean P_TryMove(mobj_t* thing, fixed_t x, fixed_t y, dboolean dropoff);

// killough 8/9/98: extra argument for telefragging
dboolean P_TeleportMove(mobj_t* thing, fixed_t x, fixed_t y, dboolean boss);
void P_UnqualifiedMove(mobj_t* thing, fixed_t x, fixed_t y);
void P_SlideMove(mobj_t* mo);
dboolean P_CheckSight(mobj_t* t1, mobj_t* t2);
dboolean P_CheckFov(mobj_t* t1, mobj_t* t2, angle_t fov);
void P_UseLines(player_t* player);

typedef dboolean (*CrossSubsectorFunc)(int num);
extern CrossSubsectorFunc P_CrossSubsector;
dboolean P_CrossSubsector_Doom(int num);
dboolean P_CrossSubsector_Boom(int num);
dboolean P_CrossSubsector_PrBoom(int num);

// killough 8/2/98: add 'mask' argument to prevent friends autoaiming at others
fixed_t P_AimLineAttack(mobj_t* t1, angle_t angle, fixed_t distance, MobjFlag mask);

void P_LineAttack(mobj_t* t1, angle_t angle, fixed_t distance,
	fixed_t slope, int damage);
void P_RadiusAttack(mobj_t* spot, mobj_t* source, int damage, int distance, BombFlag flags);
dboolean P_CheckPosition(mobj_t* thing, fixed_t x, fixed_t y);

typedef struct
{
	msecnode_t* node;
	sector_t* sector;
} mobj_in_sector_t;

void P_InitSectorSearch(mobj_in_sector_t* data, sector_t* sector);
mobj_t* P_FindMobjInSector(mobj_in_sector_t* data);

//jff 3/19/98 P_CheckSector(): new routine to replace P_ChangeSector()
dboolean P_ChangeSector(sector_t* sector, int crunch);
dboolean P_CheckSector(sector_t* sector, int crunch);
void P_DelSeclist(msecnode_t*);                      // phares 3/16/98
void P_FreeSecNodeList();                        // sf
void P_CreateSecNodeList(mobj_t*, fixed_t, fixed_t); // phares 3/14/98
dboolean Check_Sides(mobj_t*, int, int);             // phares

int P_GetMoveFactor(mobj_t* mo, int* friction);   // killough 8/28/98
int P_GetFriction(const mobj_t* mo, int* factor); // killough 8/28/98
void P_ApplyTorque(mobj_t* mo);                   // killough 9/12/98

/* cphipps 2004/08/30 */
void P_MapStart();
void P_MapEnd();

// If "floatok" true, move would be ok if within "tmfloorz - tmceilingz".
extern dboolean floatok;
extern dboolean felldown; // killough 11/98: indicates object pushed off ledge
extern fixed_t tmfloorz;
extern fixed_t tmceilingz;
extern line_t* ceilingline;
extern line_t* floorline;  // killough 8/23/98
extern mobj_t* linetarget; // who got hit (or nullptr)
extern mobj_t* crosshair_target;
extern msecnode_t* sector_list; // phares 3/16/98
extern fixed_t tmbbox[4];       // phares 3/20/98
extern line_t* blockline;       // killough 8/11/98

// heretic

dboolean P_TestMobjLocation(mobj_t* mobj);
mobj_t* P_CheckOnmobj(mobj_t* thing);
void P_FakeZMovement(mobj_t* mo);

void P_AppendSpecHit(line_t* ld);

// hexen

extern int tmfloorpic;
extern mobj_t* BlockingMobj;

void P_BounceWall(mobj_t* mo);
dboolean P_UsePuzzleItem(player_t* player, int itemType);
void PIT_ThrustSpike(mobj_t* actor);

// zdoom

dboolean P_MoveThing(mobj_t* thing, fixed_t x, fixed_t y, fixed_t z, dboolean fog);
int P_SplashDamage(fixed_t dist);
void P_AdjustZLimits(mobj_t* thing);

// Map format variants: dsda/map_format.cpp picks one of each for the loaded map's format.
void P_CheckCompatibleImpact(mobj_t* thing);
void P_CheckHereticImpact(mobj_t* thing);
void P_CheckZDoomImpact(mobj_t* thing);
void P_IterateCompatibleSpecHit(mobj_t* thing, fixed_t oldx, fixed_t oldy);
void P_IterateZDoomSpecHit(mobj_t* thing, fixed_t oldx, fixed_t oldy);

msecnode_t* P_GetSecnode();
msecnode_t* P_DelSecnode(msecnode_t* node);

#ifdef __cplusplus
}
#endif

extern line_t** spechit;
extern int numspechit;
extern fixed_t attackrange;
extern bomb_t bomb;

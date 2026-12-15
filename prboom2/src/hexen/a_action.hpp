// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "doomdef.hpp"
#include "p_mobj.hpp"

#ifdef __cplusplus
extern "C"
{
#endif

extern int localQuakeHappening[MaxMaxPlayers];

dboolean A_LocalQuake(byte* args, mobj_t* victim);
void P_SpawnDirt(mobj_t* actor, fixed_t radius);
void A_BridgeRemove(mobj_t* actor);

// Hexen's action functions (hexen/info.cpp)
void A_PotteryExplode(mobj_t* actor);
void A_PotteryChooseBit(mobj_t* actor);
void A_PotteryCheck(mobj_t* actor);
void A_CorpseBloodDrip(mobj_t* actor);
void A_CorpseExplode(mobj_t* actor);
void A_LeafSpawn(mobj_t* actor);
void A_LeafThrust(mobj_t* actor);
void A_LeafCheck(mobj_t* actor);
void A_BridgeOrbit(mobj_t* actor);
void A_BridgeInit(mobj_t* actor);
void A_SetShootable(mobj_t* actor);
void A_UnSetShootable(mobj_t* actor);
void A_SetAltShadow(mobj_t* actor);
void A_Summon(mobj_t* actor);
void A_FogSpawn(mobj_t* actor);
void A_FogMove(mobj_t* actor);
void A_PoisonBagInit(mobj_t* actor);
void A_PoisonBagCheck(mobj_t* actor);
void A_PoisonBagDamage(mobj_t* actor);
void A_PoisonShroom(mobj_t* actor);
void A_CheckThrowBomb(mobj_t* actor);
void A_Quake(mobj_t* actor);
void A_TeloSpawnA(mobj_t* actor);
void A_TeloSpawnB(mobj_t* actor);
void A_TeloSpawnC(mobj_t* actor);
void A_TeloSpawnD(mobj_t* actor);
void A_CheckTeleRing(mobj_t* actor);
void A_ThrustInitUp(mobj_t* actor);
void A_ThrustInitDn(mobj_t* actor);
void A_ThrustRaise(mobj_t* actor);
void A_ThrustLower(mobj_t* actor);
void A_ThrustBlock(mobj_t* actor);
void A_ThrustImpale(mobj_t* actor);
void A_SoAExplode(mobj_t* actor);
void A_BellReset1(mobj_t* actor);
void A_BellReset2(mobj_t* actor);
void A_FlameCheck(mobj_t* actor);
void A_BatSpawnInit(mobj_t* actor);
void A_BatSpawn(mobj_t* actor);
void A_BatMove(mobj_t* actor);
void A_TreeDeath(mobj_t* actor);
void A_NoGravity(mobj_t* actor);

#ifdef __cplusplus
}
#endif

// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *      Enemy thinking, AI.
 *      Action Pointer Functions
 *      that are associated with states/frames.
 */

#pragma once

#include "p_mobj.hpp"

#ifdef __cplusplus
extern "C"
{
#endif

void P_NoiseAlert(mobj_t* target, mobj_t* emmiter);
void P_SpawnBrainTargets(); /* killough 3/26/98: spawn icon landings */
dboolean P_CheckBossDeath(mobj_t* mo);

extern struct brain_s
{
	/* killough 3/26/98: global state of boss brain */
	int easy, targeton;
} brain;

// ********************************************************************
// Function addresses or Code Pointers
// ********************************************************************
// These function addresses are the Code Pointers that have been
// modified for years by Dehacked enthusiasts.  The new BEX format
// allows more extensive changes (see d_deh.c)

// Doesn't work with g++, needs actionf_p1
void A_Explode(mobj_t*);
void A_Pain(mobj_t*);
void A_PlayerScream(mobj_t*);
void A_Fall(mobj_t*);
void A_XScream(mobj_t*);
void A_Look(mobj_t*);
void A_Chase(mobj_t*);
void A_FaceTarget(mobj_t*);
void A_PosAttack(mobj_t*);
void A_Scream(mobj_t*);
void A_SPosAttack(mobj_t*);
void A_VileChase(mobj_t*);
void A_VileStart(mobj_t*);
void A_VileTarget(mobj_t*);
void A_VileAttack(mobj_t*);
void A_StartFire(mobj_t*);
void A_Fire(mobj_t*);
void A_FireCrackle(mobj_t*);
void A_Tracer(mobj_t*);
void A_SkelWhoosh(mobj_t*);
void A_SkelFist(mobj_t*);
void A_SkelMissile(mobj_t*);
void A_FatRaise(mobj_t*);
void A_FatAttack1(mobj_t*);
void A_FatAttack2(mobj_t*);
void A_FatAttack3(mobj_t*);
void A_BossDeath(mobj_t*);
void A_CPosAttack(mobj_t*);
void A_CPosRefire(mobj_t*);
void A_TroopAttack(mobj_t*);
void A_SargAttack(mobj_t*);
void A_HeadAttack(mobj_t*);
void A_BruisAttack(mobj_t*);
void A_SkullAttack(mobj_t*);
void A_Metal(mobj_t*);
void A_SpidRefire(mobj_t*);
void A_BabyMetal(mobj_t*);
void A_BspiAttack(mobj_t*);
void A_Hoof(mobj_t*);
void A_CyberAttack(mobj_t*);
void A_PainAttack(mobj_t*);
void A_PainDie(mobj_t*);
void A_KeenDie(mobj_t*);
void A_BrainPain(mobj_t*);
void A_BrainScream(mobj_t*);
void A_BrainDie(mobj_t*);
void A_BrainAwake(mobj_t*);
void A_BrainSpit(mobj_t*);
void A_SpawnSound(mobj_t*);
void A_SpawnFly(mobj_t*);
void A_BrainExplode(mobj_t*);
void A_Die(mobj_t*);
void A_Detonate(mobj_t*);   /* killough 8/9/98: detonate a bomb or other device */
void A_Mushroom(mobj_t*);   /* killough 10/98: mushroom effect */
void A_Spawn(mobj_t*);      // killough 11/98
void A_Turn(mobj_t*);       // killough 11/98
void A_Face(mobj_t*);       // killough 11/98
void A_Scratch(mobj_t*);    // killough 11/98
void A_PlaySound(mobj_t*);  // killough 11/98
void A_RandomJump(mobj_t*); // killough 11/98
void A_LineEffect(mobj_t*); // killough 11/98

void A_BetaSkullAttack(mobj_t*); // killough 10/98: beta lost souls attacked different
void A_Stop(mobj_t*);

void A_SkullPop(mobj_t*);

// [XA] New mbf21 codepointers

void A_SpawnObject(mobj_t*);
void A_MonsterProjectile(mobj_t*);
void A_MonsterBulletAttack(mobj_t*);
void A_MonsterMeleeAttack(mobj_t*);
void A_RadiusDamage(mobj_t*);
void A_NoiseAlert(mobj_t*);
void A_HealChase(mobj_t*);
void A_SeekTracer(mobj_t*);
void A_FindTracer(mobj_t*);
void A_ClearTracer(mobj_t*);
void A_JumpIfHealthBelow(mobj_t*);
void A_JumpIfTargetInSight(mobj_t*);
void A_JumpIfTargetCloser(mobj_t*);
void A_JumpIfTracerInSight(mobj_t*);
void A_JumpIfTracerCloser(mobj_t*);
void A_JumpIfFlagsSet(mobj_t*);
void A_AddFlags(mobj_t*);
void A_RemoveFlags(mobj_t*);

// heretic

void A_UnHideThing(mobj_t* actor);
void P_InitMonsters();
void P_AddBossSpot(fixed_t x, fixed_t y, angle_t angle);
void P_Massacre();
void P_DSparilTeleport(mobj_t* actor);
void Heretic_A_BossDeath(mobj_t* actor);
dboolean Heretic_P_LookForMonsters(mobj_t* actor);
dboolean Raven_P_LookForPlayers(mobj_t* actor, dboolean allaround);

// hexen

void P_InitCreatureCorpseQueue(dboolean corpseScan);
void A_DeQueueCorpse(mobj_t* actor);
dboolean A_RaiseMobj(mobj_t* actor);
dboolean A_SinkMobj(mobj_t* actor);
void A_NoBlocking(mobj_t* actor);

// zdoom

dboolean P_RaiseThing(mobj_t* corpse, mobj_t* raiser);

// Heretic's action functions (heretic/info.cpp)
void A_DripBlood(mobj_t* actor);
void A_KnightAttack(mobj_t* actor);
void A_ImpExplode(mobj_t* actor);
void A_BeastPuff(mobj_t* actor);
void A_ImpMeAttack(mobj_t* actor);
void A_ImpMsAttack(mobj_t* actor);
void A_ImpMsAttack2(mobj_t* actor);
void A_ImpDeath(mobj_t* actor);
void A_ImpXDeath1(mobj_t* actor);
void A_ImpXDeath2(mobj_t* actor);
void A_ChicAttack(mobj_t* actor);
void A_ChicLook(mobj_t* actor);
void A_ChicChase(mobj_t* actor);
void A_ChicPain(mobj_t* actor);
void A_Feathers(mobj_t* actor);
void A_MummyAttack(mobj_t* actor);
void A_MummyAttack2(mobj_t* actor);
void A_MummyFX1Seek(mobj_t* actor);
void A_MummySoul(mobj_t* mummy);
void A_Sor1Pain(mobj_t* actor);
void A_Sor1Chase(mobj_t* actor);
void A_Srcr1Attack(mobj_t* actor);
void A_SorcererRise(mobj_t* actor);
void A_Srcr2Decide(mobj_t* actor);
void A_Srcr2Attack(mobj_t* actor);
void A_BlueSpark(mobj_t* actor);
void A_GenWizard(mobj_t* actor);
void A_Sor2DthInit(mobj_t* actor);
void A_Sor2DthLoop(mobj_t* actor);
void A_SorZap(mobj_t* actor);
void A_SorRise(mobj_t* actor);
void A_SorDSph(mobj_t* actor);
void A_SorDExp(mobj_t* actor);
void A_SorDBon(mobj_t* actor);
void A_SorSightSnd(mobj_t* actor);
void A_BeastAttack(mobj_t* actor);
void A_WhirlwindSeek(mobj_t* actor);
void A_HeadIceImpact(mobj_t* ice);
void A_HeadFireGrow(mobj_t* fire);
void A_SnakeAttack(mobj_t* actor);
void A_SnakeAttack2(mobj_t* actor);
void A_ClinkAttack(mobj_t* actor);
void A_GhostOff(mobj_t* actor);
void A_WizAtk1(mobj_t* actor);
void A_WizAtk2(mobj_t* actor);
void A_WizAtk3(mobj_t* actor);
void A_PodPain(mobj_t* actor);
void A_RemovePod(mobj_t* actor);
void A_MakePod(mobj_t* actor);
void A_SpawnTeleGlitter(mobj_t* actor);
void A_SpawnTeleGlitter2(mobj_t* actor);
void A_AccTeleGlitter(mobj_t* actor);
void A_InitKeyGizmo(mobj_t* gizmo);
void A_VolcanoSet(mobj_t* volcano);
void A_VolcanoBlast(mobj_t* volcano);
void A_VolcBallImpact(mobj_t* ball);
void A_FlameSnd(mobj_t* actor);

// Action functions of Heretic and Hexen (heretic/info.cpp, hexen/info.cpp)
void A_MinotaurAtk1(mobj_t* actor);
void A_MinotaurDecide(mobj_t* actor);
void A_MinotaurCharge(mobj_t* actor);
void A_MinotaurAtk2(mobj_t* actor);
void A_MinotaurAtk3(mobj_t* actor);
void A_MntrFloorFire(mobj_t* actor);
void A_ESound(mobj_t* mo);
void A_CheckSkullFloor(mobj_t* actor);
void A_CheckSkullDone(mobj_t* actor);
void A_CheckBurnGone(mobj_t* actor);
void A_FreeTargMobj(mobj_t* mo);
void A_AddPlayerCorpse(mobj_t* actor);
void A_HideThing(mobj_t* actor);

// Hexen's action functions (hexen/info.cpp)
void A_QueueCorpse(mobj_t* actor);
void A_UnSetInvulnerable(mobj_t* actor);
void A_SetReflective(mobj_t* actor);
void A_UnSetReflective(mobj_t* actor);
void A_PigLook(mobj_t* actor);
void A_PigChase(mobj_t* actor);
void A_PigAttack(mobj_t* actor);
void A_PigPain(mobj_t* actor);
void A_MinotaurFade0(mobj_t* actor);
void A_MinotaurFade1(mobj_t* actor);
void A_MinotaurFade2(mobj_t* actor);
void A_MinotaurRoam(mobj_t* actor);
void A_MinotaurLook(mobj_t* actor);
void A_MinotaurChase(mobj_t* actor);
void A_SerpentUnHide(mobj_t* actor);
void A_SerpentHide(mobj_t* actor);
void A_SerpentChase(mobj_t* actor);
void A_SerpentRaiseHump(mobj_t* actor);
void A_SerpentLowerHump(mobj_t* actor);
void A_SerpentHumpDecide(mobj_t* actor);
void A_SerpentBirthScream(mobj_t* actor);
void A_SerpentDiveSound(mobj_t* actor);
void A_SerpentWalk(mobj_t* actor);
void A_SerpentCheckForAttack(mobj_t* actor);
void A_SerpentChooseAttack(mobj_t* actor);
void A_SerpentMeleeAttack(mobj_t* actor);
void A_SerpentMissileAttack(mobj_t* actor);
void A_SerpentHeadPop(mobj_t* actor);
void A_SerpentSpawnGibs(mobj_t* actor);
void A_FloatGib(mobj_t* actor);
void A_SinkGib(mobj_t* actor);
void A_DelayGib(mobj_t* actor);
void A_SerpentHeadCheck(mobj_t* actor);
void A_CentaurAttack(mobj_t* actor);
void A_CentaurAttack2(mobj_t* actor);
void A_CentaurDropStuff(mobj_t* actor);
void A_CentaurDefend(mobj_t* actor);
void A_BishopAttack(mobj_t* actor);
void A_BishopAttack2(mobj_t* actor);
void A_BishopMissileWeave(mobj_t* actor);
void A_BishopMissileSeek(mobj_t* actor);
void A_BishopDecide(mobj_t* actor);
void A_BishopDoBlur(mobj_t* actor);
void A_BishopSpawnBlur(mobj_t* actor);
void A_BishopChase(mobj_t* actor);
void A_BishopPuff(mobj_t* actor);
void A_BishopPainBlur(mobj_t* actor);
void A_DragonInitFlight(mobj_t* actor);
void A_DragonFlight(mobj_t* actor);
void A_DragonFlap(mobj_t* actor);
void A_DragonAttack(mobj_t* actor);
void A_DragonFX2(mobj_t* actor);
void A_DragonPain(mobj_t* actor);
void A_DragonCheckCrash(mobj_t* actor);
void A_DemonAttack1(mobj_t* actor);
void A_DemonAttack2(mobj_t* actor);
void A_DemonDeath(mobj_t* actor);
void A_Demon2Death(mobj_t* actor);
void A_WraithInit(mobj_t* actor);
void A_WraithRaiseInit(mobj_t* actor);
void A_WraithRaise(mobj_t* actor);
void A_WraithMelee(mobj_t* actor);
void A_WraithMissile(mobj_t* actor);
void A_WraithFX2(mobj_t* actor);
void A_WraithFX3(mobj_t* actor);
void A_WraithLook(mobj_t* actor);
void A_WraithChase(mobj_t* actor);
void A_EttinAttack(mobj_t* actor);
void A_DropMace(mobj_t* actor);
void A_FiredRocks(mobj_t* actor);
void A_FiredAttack(mobj_t* actor);
void A_SmBounce(mobj_t* actor);
void A_FiredChase(mobj_t* actor);
void A_FiredSplotch(mobj_t* actor);
void A_FreezeDeath(mobj_t* actor);
void A_IceSetTics(mobj_t* actor);
void A_IceCheckHeadDone(mobj_t* actor);
void A_FreezeDeathChunks(mobj_t* actor);
void A_IceGuyLook(mobj_t* actor);
void A_IceGuyChase(mobj_t* actor);
void A_IceGuyAttack(mobj_t* actor);
void A_IceGuyMissilePuff(mobj_t* actor);
void A_IceGuyDie(mobj_t* actor);
void A_IceGuyMissileExplode(mobj_t* actor);
void A_SorcSpinBalls(mobj_t* actor);
void A_SorcBallOrbit(mobj_t* actor);
void A_SpeedBalls(mobj_t* actor);
void A_SorcBossAttack(mobj_t* actor);
void A_SpawnFizzle(mobj_t* actor);
void A_SorcFX1Seek(mobj_t* actor);
void A_SorcFX2Split(mobj_t* actor);
void A_SorcFX2Orbit(mobj_t* actor);
void A_SpawnBishop(mobj_t* actor);
void A_SmokePuffExit(mobj_t* actor);
void A_SorcererBishopEntry(mobj_t* actor);
void A_SorcFX4Check(mobj_t* actor);
void A_SorcBallPop(mobj_t* actor);
void A_BounceCheck(mobj_t* actor);
void A_FastChase(mobj_t* actor);
void A_FighterAttack(mobj_t* actor);
void A_ClericAttack(mobj_t* actor);
void A_MageAttack(mobj_t* actor);
void A_ClassBossHealth(mobj_t* actor);
void A_CheckFloor(mobj_t* actor);
void A_KoraxChase(mobj_t* actor);
void A_KoraxStep(mobj_t* actor);
void A_KoraxStep2(mobj_t* actor);
void A_KoraxBonePop(mobj_t* actor);
void A_KoraxDecide(mobj_t* actor);
void A_KoraxMissile(mobj_t* actor);
void A_KoraxCommand(mobj_t* actor);
void A_KSpiritRoam(mobj_t* actor);
void A_KBolt(mobj_t* actor);
void A_KBoltRaise(mobj_t* actor);

// Action functions other files call directly
void A_ResetPlayerCorpseQueue();

#ifdef __cplusplus
}
#endif

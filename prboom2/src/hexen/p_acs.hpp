// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "r_defs.hpp"
#include "p_mobj.hpp"

inline constexpr int32_t MaxAcsScriptVariables = 10;
inline constexpr int32_t MaxAcsMapVariables = 32;
inline constexpr int32_t MaxAcsWorldVariables = 64;
inline constexpr int32_t AcsStackDepth = 32;
inline constexpr int32_t MaxAcsStore = 20;

#ifdef __cplusplus
extern "C"
{
#endif

enum struct AcsState : int32_t
{
	Inactive,
	Running,
	Suspended,
	WaitingForTag,
	WaitingForPoly,
	WaitingForScript,
	Terminating
};

typedef struct acs_s acs_t;
typedef struct acsInfo_s acsInfo_t;

struct acsInfo_s
{
	int number;
	int offset;
	int argCount;
	AcsState state;
	int waitValue;
};

struct acs_s
{
	thinker_t thinker;
	mobj_t* activator;
	line_t* line;
	int side;
	int number;
	int infoIndex;
	int delayCount;
	int stack[AcsStackDepth];
	int stackPtr;
	int vars[MaxAcsScriptVariables];
	int ip;
};

typedef struct
{
	int map;      // Target map
	int script;   // Script number on target map
	byte args[4]; // Padded to 4 for alignment
} acsstore_t;

void P_LoadACScripts(int lump);
dboolean P_StartACS(int number, int map, byte* args, mobj_t* activator, line_t* line, int side);
dboolean P_StartLockedACS(line_t* line, byte* args, mobj_t* mo, int side);
dboolean P_TerminateACS(int number, int map);
dboolean P_SuspendACS(int number, int map);
void T_InterpretACS(acs_t* script);
void P_TagFinished(int tag);
void P_PolyobjFinished(int po);
void P_ACSInitNewGame();
void P_CheckACSStore();
void CheckACSPresent(int number);

extern int ACScriptCount;
extern const byte* ActionCodeBase;
extern acsInfo_t* ACSInfo;
extern int MapVars[MaxAcsMapVariables];
extern int WorldVars[MaxAcsWorldVariables];
extern acsstore_t ACSStore[MaxAcsStore + 1]; // +1 for termination marker

#ifdef __cplusplus
}
#endif

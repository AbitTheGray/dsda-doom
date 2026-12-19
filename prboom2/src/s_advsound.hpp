// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *      Support MUSINFO lump (dynamic music changing)
 */

#pragma once

#include "p_mobj.hpp"
#include "sounds.hpp"

// How many music numbers a map can have in MUSINFO: 0 to 64.
inline constexpr int32_t MaxMusEntries = 65;

#ifdef __cplusplus
extern "C"
{
#endif

//
//MUSINFO lump
//

typedef struct musinfo_s
{
	mobj_t* mapthing;
	mobj_t* lastmapthing;
	int tics;
	int current_item;
	int items[MaxMusEntries];
} musinfo_t;

extern musicinfo_t* mus_playing;
extern musinfo_t musinfo;

void S_ParseMusInfo(const char* mapid);
void MusInfoThinker(mobj_t* thing);
void T_MAPMusic();

#ifdef __cplusplus
}
#endif

// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *  Dehacked file support
 *  New for the TeamTNT "Boom" engine
 *
 *  Author: Ty Halderman, TeamTNT
 *
 *  Description: the DEH/BEX entry points, the game's texts as DEH/BEX
 *  leave them, and the other strings DEH/BEX can change.
 */

#pragma once

#include "doomtype.hpp"
#include "dstrings.hpp"

// declared in info.hpp; the fixed underlying type makes this enough
enum struct MobjFlag : uint64_t;
enum struct MobjFlag2 : uint64_t;

// The game's texts as they are shown: English, with the DEH/BEX replacements (d_deh.cpp).
extern GameText current_game_text;

// Map names by game (d_deh.cpp): each entry points at a text in current_game_text, or at deh_newlevel.
extern const char** const mapnames[];  // DOOM shareware/registered/retail (Ultimate)
extern const char** const mapnames2[]; // DOOM 2
extern const char** const mapnamesp[]; // Plutonia
extern const char** const mapnamest[]; // TNT

#ifdef __cplusplus
extern "C"
{
#endif

void ProcessDehFile(const char* filename, const char* outfilename, int lumpnum);
void PostProcessDeh();

// Ty 03/30/98 - new substitutions for background textures during int screens
// char*        bgflatE1 = "FLOOR4_8";
extern const char* bgflatE1;
// char*        bgflatE2 = "SFLR6_1";
extern const char* bgflatE2;
// char*        bgflatE3 = "MFLR8_4";
extern const char* bgflatE3;
// char*        bgflatE4 = "MFLR8_3";
extern const char* bgflatE4;

// char*        bgflat06 = "SLIME16";
extern const char* bgflat06;
// char*        bgflat11 = "RROCK14";
extern const char* bgflat11;
// char*        bgflat20 = "RROCK07";
extern const char* bgflat20;
// char*        bgflat30 = "RROCK17";
extern const char* bgflat30;
// char*        bgflat15 = "RROCK13";
extern const char* bgflat15;
// char*        bgflat31 = "RROCK19";
extern const char* bgflat31;

// char*        bgcastcall = "BOSSBACK"; // panel behind cast call
extern const char* bgcastcall;

// from g_game.c, prefix for savegame name like "boomsav"
extern const char* savegamename;

MobjFlag2 deh_stringToMBF21MobjFlags(char* strval);
MobjFlag deh_stringToMobjFlags(char* strval);
void deh_changeCompTranslucency();
void deh_applyCompatibility();

#ifdef __cplusplus
}
#endif

extern dboolean deh_pars;

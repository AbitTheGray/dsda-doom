// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <cstdint>

// What an ANIMDEFS animation cycles through.
// Part of the savegame (AnimDefs is saved as raw bytes), so it keeps the width of the old int.
enum struct AnimType : int32_t
{
	Flat = 0,
	Texture = 1,
};

// How many animations ANIMDEFS can define; the savegame holds the whole array.
inline constexpr int32_t MaxAnimDefs = 20;

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct
{
	AnimType type;
	int index;
	int tics;
	int currentFrameDef;
	int startFrameDef;
	int endFrameDef;
} animDef_t;

extern animDef_t AnimDefs[MaxAnimDefs];

extern int NextLightningFlash;
extern int LightningFlash;

void P_AnimateSurfaces();
void P_ForceLightning();
void P_InitLightning();
void P_InitFTAnims();

// Map format variants: dsda/map_format.cpp picks one of each for the loaded map's format.
void P_AnimateCompatibleSurfaces();
void P_AnimateHereticSurfaces();
void P_AnimateHexenSurfaces();
void P_AnimateZDoomSurfaces();

#ifdef __cplusplus
}
#endif

extern fixed_t Sky1ScrollDelta;
extern fixed_t Sky2ScrollDelta;

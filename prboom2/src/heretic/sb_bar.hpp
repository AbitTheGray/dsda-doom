// SPDX-License-Identifier: GPL-2.0-or-later

// SB_bar.h

#pragma once

#include "d_event.hpp"

// Palette indices in PLAYPAL: damage (red), pickup (bonus) and Hexen's poison, ice, holy and scourge shifts.
inline constexpr int32_t StartRedPalettes = 1;
inline constexpr int32_t StartBonusPalettes = 9;
inline constexpr int32_t StartPoisonPalettes = 13;
inline constexpr int32_t StartIcePalette = 21;
inline constexpr int32_t StartHolyPalette = 22;
inline constexpr int32_t StartScourgePalette = 25;
inline constexpr int32_t NumRedPalettes = 8;
inline constexpr int32_t NumBonusPalettes = 4;
inline constexpr int32_t NumPoisonPalettes = 8;

#ifdef __cplusplus
extern "C"
{
#endif


void SB_Start();
void SB_Init();
void SB_Ticker();
void SB_Drawer(dboolean statusbaron, dboolean refresh);
void SB_PaletteFlash(dboolean forceChange);

// hexen

void SB_SetClassData();

void DrawArtifact(int x, int y, PatchTranslation vpt);

#ifdef __cplusplus
}
#endif

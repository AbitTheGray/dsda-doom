// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:  Head up display
 */

#pragma once

#include "d_event.hpp"
#include "d_think.hpp"
#include "p_mobj.hpp"
#include "r_defs.hpp"
#include "dsda/utility.hpp"

// Tics a HUD message stays on screen (4 seconds).
[[maybe_unused]] inline constexpr int32_t HudMessageTimeout = 4 * TicRate;
// How many crosshairs there are to choose from, "none" included.
inline constexpr int32_t HudCrosshairCount = 8;

#ifdef __cplusplus
extern "C"
{
#endif

void HU_Start();

dboolean HU_Responder(event_t* ev);

void HU_Ticker();
void HU_Drawer();

mobj_t* HU_Target();

int SetCustomMessage(int plr, const char* msg, int ticks, SfxId sfx);

extern int hud_health_red;    // health amount less than which status is red
extern int hud_health_yellow; // health amount less than which status is yellow
extern int hud_health_green;  // health amount above is blue, below is green
extern int hud_ammo_red;      // ammo percent less than which status is red
extern int hud_ammo_yellow;   // ammo percent less is yellow more green

void HU_InitThresholds();
void HU_InitCrosshair();
dboolean HU_CrosshairEnabled();
char* HU_SecretMessage();

#ifdef __cplusplus
}
#endif

extern dsda_string_t hud_title;

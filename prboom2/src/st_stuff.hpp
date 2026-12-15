// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *      Status bar code.
 *      Does the face/direction indicator animatin.
 *      Does palette indicators as well (red pain/berserk, bright pickup)
 */

#pragma once

#include <stdint.h>

// declared in v_video.hpp; the fixed underlying type makes this enough
enum struct ColorRange : int32_t;

#include "doomtype.hpp"
#include "d_event.hpp"
#include "r_defs.hpp"

// Size and position of the status bar on the 320x200 screen.
// proff 08/18/98: Changed for high-res
inline constexpr int32_t StatusBarHeight = 32;
inline constexpr int32_t StatusBarWidth = 320;
inline constexpr int32_t StatusBarY = 200 - StatusBarHeight;

#ifdef __cplusplus
extern "C"
{
#endif

// Size of statusbar.
// Now sensitive for scaling.

// e6y: wide-res
extern int ST_SCALED_HEIGHT;
extern int ST_SCALED_WIDTH;
extern int ST_SCALED_Y;
extern int ST_SCALED_OFFSETX;

void ST_SetScaledWidth();
void ST_LoadTextColors();

//
// STATUS BAR
//

// Called by main loop.
dboolean ST_Responder(event_t* ev);

// Called by main loop.
void ST_Ticker();

// Called by main loop.
void ST_Drawer(dboolean refresh);

// Called when the console player is spawned on each level.
void ST_Start();

// Called by startup code.
void ST_Init();

// After changing videomode;
void ST_SetResolution();

void ST_Refresh();

ColorRange ST_HealthColor(int health);

// States for status bar code.
enum struct StatusBarState : int32_t
{
	AutomapState,
	FirstPersonState
};

extern int st_palette; // cph 2006/04/06 - make palette visible

// e6y: makes sense for wide resolutions
extern patchnum_t grnrock;
extern patchnum_t brdr_b;

void M_ChangeApplyPalette();

#ifdef __cplusplus
}
#endif

extern patchnum_t stbarbg;
extern int sts_traditional_keys;

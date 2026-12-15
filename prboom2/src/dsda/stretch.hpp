// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Stretch

#pragma once

#include "doomtype.hpp"
#include "m_fixed.hpp"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct
{
	fixed_t xstep;
	fixed_t ystep;
	int width, height;
	short x1lookup[321];
	short y1lookup[201];
	short x2lookup[321];
	short y2lookup[201];
} cb_video_t;

typedef struct stretch_param_s
{
	cb_video_t* video;
	int deltax1;
	int deltay1;
	int deltax2;
	int deltay2;
} stretch_param_t;

enum struct PatchStretch : int32_t
{
	NotAdjusted,
	DoomFormat,
	FitToWidth,

	MaxConfig,

	ExText = MaxConfig,

	Max
};

// Raven HUD breaks in "patch_stretch_not_adjusted",
// so let's use "patch_stretch_doom_format" settings
#define stretch_hud(a) ((raven && (a) == PatchStretch::NotAdjusted) ? PatchStretch::DoomFormat : (a))

extern int wide_offsetx;
extern int wide_offset2x;
extern int wide_offsety;
extern int wide_offset2y;

extern int render_stretch_hud;

extern int patches_scalex;
extern int patches_scaley;

stretch_param_t* dsda_StretchParams(PatchTranslation flags);
void dsda_SetupStretchParams();
void dsda_EvaluatePatchScale();
void dsda_UpdateStretchParams();

void dsda_UpdateExTextOffset(PatchTranslation flags, int offset);
void dsda_ResetExTextOffsets();

#ifdef __cplusplus
}
#endif

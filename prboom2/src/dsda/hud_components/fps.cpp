// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA FPS HUD Component

#include "base.hpp"
#include "dsda/render_stats.hpp"

#include "fps.hpp"

struct FramesPerSecondComponent
{
	dsda_text_t component;
};

static FramesPerSecondComponent* local;

static void dsda_UpdateComponentText(char* str, size_t max_size)
{
	snprintf(
		str,
		max_size,
		"%s%4d",
		dsda_render_stats_fps < TicRate ? dsda_TextColor(TextColorIndex::ExhudFpsBad) : dsda_TextColor(TextColorIndex::ExhudFpsFine),
		dsda_render_stats_fps
	);
}

void dsda_InitFPSHC(int x_offset, int y_offset, PatchTranslation vpt, int* args, int arg_count, void** data)
{
	*data = Z_Calloc(1, sizeof(FramesPerSecondComponent));
	local = static_cast<decltype(local)>(*data);

	dsda_InitTextHC(&local->component, x_offset, y_offset, vpt);
}

void dsda_UpdateFPSHC(void* data)
{
	local = static_cast<FramesPerSecondComponent*>(data);

	dsda_UpdateComponentText(local->component.msg, sizeof(local->component.msg));
	dsda_RefreshHudText(&local->component);
}

void dsda_DrawFPSHC(void* data)
{
	local = static_cast<FramesPerSecondComponent*>(data);

	dsda_DrawBasicText(&local->component);
}

// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Composite Time HUD Component

#include "base.hpp"

#include "dsda/analysis.hpp"

#include "composite_time.hpp"

struct CompositeTimeComponent
{
	dsda_text_t component;
	char label[8];
};

static CompositeTimeComponent* local;

static void dsda_UpdateComponentText(char* str, size_t max_size)
{
	int total_time;
	int length;

	total_time = hexen ? players[consoleplayer].worldTimer : totalleveltimes + leveltime;

	if(total_time != leveltime)
		length = snprintf(
			str,
			max_size,
			"%s%s%d:%02d %s%d:%05.2f ",
			local->label,
			dsda_TextColor(TextColorIndex::ExhudTotalTime),
			total_time / TicRate / 60,
			(total_time % (60 * TicRate)) / TicRate,
			dsda_TextColor(TextColorIndex::ExhudLevelTime),
			leveltime / TicRate / 60,
			(float)(leveltime % (60 * TicRate)) / TicRate
		);
	else
		length = snprintf(
			str,
			max_size,
			"%s%s%d:%05.2f ",
			local->label,
			dsda_TextColor(TextColorIndex::ExhudLevelTime),
			leveltime / TicRate / 60,
			(float)(leveltime % (60 * TicRate)) / TicRate
		);

	if(dsda_run_stats.reborn && (demorecording || demoplayback))
	{
		int demo_tic = dsda_DemoTic();

		snprintf(
			str + length,
			max_size - length,
			"%s%d:%02d ",
			dsda_TextColor(TextColorIndex::ExhudDemoLength),
			demo_tic / TicRate / 60,
			(demo_tic % (60 * TicRate)) / TicRate
		);
	}
}

void dsda_InitCompositeTimeHC(int x_offset, int y_offset, PatchTranslation vpt, int* args, int arg_count, void** data)
{
	*data = Z_Calloc(1, sizeof(CompositeTimeComponent));
	local = static_cast<decltype(local)>(*data);

	if(arg_count < 1 || args[0])
		snprintf(local->label, sizeof(local->label), "%stime ", dsda_TextColor(TextColorIndex::ExhudTimeLabel));
	else
		local->label[0] = '\0';

	dsda_InitTextHC(&local->component, x_offset, y_offset, vpt);
}

void dsda_UpdateCompositeTimeHC(void* data)
{
	local = static_cast<CompositeTimeComponent*>(data);

	dsda_UpdateComponentText(local->component.msg, sizeof(local->component.msg));
	dsda_RefreshHudText(&local->component);
}

void dsda_DrawCompositeTimeHC(void* data)
{
	local = static_cast<CompositeTimeComponent*>(data);

	dsda_DrawBasicText(&local->component);
}

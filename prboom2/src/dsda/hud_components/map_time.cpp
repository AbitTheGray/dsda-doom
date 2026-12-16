// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Map Time HUD Component

#include "base.hpp"

#include "map_time.hpp"

struct MapTimeComponent
{
	dsda_text_t component;
};

static MapTimeComponent* local;

static void dsda_UpdateComponentText(char* str, size_t max_size)
{
	int length;
	int level_time;
	int total_time;

	total_time = hexen ? players[consoleplayer].worldTimer : totalleveltimes + leveltime;
	level_time = leveltime;

	total_time /= TicRate;
	level_time /= TicRate;

	length = snprintf(
		str,
		max_size,
		"%s%02d:%02d:%02d\n",
		dsda_TextColor(TextColorIndex::MapTimeLevel),
		level_time / 3600,
		(level_time % 3600) / 60,
		level_time % 60
	);

	if(total_time != level_time)
		snprintf(
			str + length,
			max_size - length,
			"%s%02d:%02d:%02d\n",
			dsda_TextColor(TextColorIndex::MapTimeTotal),
			total_time / 3600,
			(total_time % 3600) / 60,
			total_time % 60
		);
}

void dsda_InitMapTimeHC(int x_offset, int y_offset, PatchTranslation vpt, int* args, int arg_count, void** data)
{
	*data = Z_Calloc(1, sizeof(MapTimeComponent));
	local = static_cast<decltype(local)>(*data);

	dsda_InitBlockyHC(&local->component, x_offset, y_offset, vpt);
}

void dsda_UpdateMapTimeHC(void* data)
{
	local = static_cast<MapTimeComponent*>(data);

	dsda_UpdateComponentText(local->component.msg, sizeof(local->component.msg));
	dsda_RefreshHudText(&local->component);
}

void dsda_DrawMapTimeHC(void* data)
{
	local = static_cast<MapTimeComponent*>(data);

	dsda_DrawBasicText(&local->component);
}

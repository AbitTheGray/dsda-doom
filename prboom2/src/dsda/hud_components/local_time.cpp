// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Local Time HUD Component

#include <time.h>

#include "base.hpp"

#include "local_time.hpp"

struct LocalTimeComponent
{
	dsda_text_t component;
};

static LocalTimeComponent* local;

static void dsda_UpdateComponentText(char* str, size_t max_size)
{
	size_t length;
	time_t now;
	struct tm* local_tm;

	length = snprintf(str, max_size, "%s", dsda_TextColor(TextColorIndex::ExhudLocalTime));

	now = time(nullptr);
	local_tm = localtime(&now);

	strftime(str + length, max_size - length, "%H:%M:%S", local_tm);
}

void dsda_InitLocalTimeHC(int x_offset, int y_offset, PatchTranslation vpt, int* args, int arg_count, void** data)
{
	*data = Z_Calloc(1, sizeof(LocalTimeComponent));
	local = static_cast<decltype(local)>(*data);

	dsda_InitTextHC(&local->component, x_offset, y_offset, vpt);
}

void dsda_UpdateLocalTimeHC(void* data)
{
	local = static_cast<LocalTimeComponent*>(data);

	dsda_UpdateComponentText(local->component.msg, sizeof(local->component.msg));
	dsda_RefreshHudText(&local->component);
}

void dsda_DrawLocalTimeHC(void* data)
{
	local = static_cast<LocalTimeComponent*>(data);

	dsda_DrawBasicText(&local->component);
}

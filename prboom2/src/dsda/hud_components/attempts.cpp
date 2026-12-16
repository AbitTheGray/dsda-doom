// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Attempts HUD Component

#include "dsda/split_tracker.hpp"

#include "base.hpp"

#include "attempts.hpp"

struct AttemptsComponent
{
	dsda_text_t component;
};

static AttemptsComponent* local;

static void dsda_UpdateComponentText(char* str, size_t max_size)
{
	if(!demorecording)
		return;

	snprintf(
		str,
		max_size,
		"%s%d/%d",
		dsda_TextColor(TextColorIndex::ExhudAttempts),
		dsda_SessionAttempts(),
		dsda_DemoAttempts()
	);
}

void dsda_InitAttemptsHC(int x_offset, int y_offset, PatchTranslation vpt, int* args, int arg_count, void** data)
{
	*data = Z_Calloc(1, sizeof(AttemptsComponent));
	local = static_cast<decltype(local)>(*data);

	dsda_InitTextHC(&local->component, x_offset, y_offset, vpt);
}

void dsda_UpdateAttemptsHC(void* data)
{
	local = static_cast<AttemptsComponent*>(data);

	dsda_UpdateComponentText(local->component.msg, sizeof(local->component.msg));
	dsda_RefreshHudText(&local->component);
}

void dsda_DrawAttemptsHC(void* data)
{
	local = static_cast<AttemptsComponent*>(data);

	dsda_DrawBasicText(&local->component);
}

// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Message HUD Component

#include "base.hpp"
#include "dsda/messenger.hpp"

#include "message.hpp"

struct MessageComponent
{
	dsda_text_t component;
	dboolean center;
};

static MessageComponent* local;

static void dsda_UpdateComponentText(char* str, size_t max_size)
{

	char* message;

	message = dsda_PlayerMessage();

	if(message)
		snprintf(
			str,
			max_size,
			"%s%s",
			dsda_TextColor(TextColorIndex::HudMessage),
			message
		);
	else
		str[0] = '\0';
}

void dsda_InitMessageHC(int x_offset, int y_offset, PatchTranslation vpt, int* args, int arg_count, void** data)
{
	*data = Z_Calloc(1, sizeof(MessageComponent));
	local = static_cast<decltype(local)>(*data);

	local->center = arg_count > 0 ? !!args[0] : false;

	dsda_InitBlockyHC(&local->component, x_offset, y_offset, vpt);
}

void dsda_UpdateMessageHC(void* data)
{
	local = static_cast<MessageComponent*>(data);

	dsda_UpdateComponentText(local->component.msg, sizeof(local->component.msg));
	dsda_RefreshHudText(&local->component);

	if(local->center)
		HUlib_setTextXCenter(&local->component.text);
}

void dsda_DrawMessageHC(void* data)
{
	local = static_cast<MessageComponent*>(data);

	dsda_DrawBasicText(&local->component);
}

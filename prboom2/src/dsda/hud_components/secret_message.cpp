// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Secret Message HUD Component

#include "base.hpp"
#include "hu_stuff.hpp"

#include "secret_message.hpp"

struct SecretMessageComponent
{
	dsda_text_t component;
	dboolean center;
};

static SecretMessageComponent* local;

static void dsda_UpdateComponentText(char* str, size_t max_size)
{

	char* message;

	message = HU_SecretMessage();

	if(message)
		snprintf(
			str,
			max_size,
			"%s%s",
			dsda_TextColor(TextColorIndex::HudSecretMessage),
			message
		);
	else
		str[0] = '\0';
}

void dsda_InitSecretMessageHC(int x_offset, int y_offset, PatchTranslation vpt, int* args, int arg_count, void** data)
{
	*data = Z_Calloc(1, sizeof(SecretMessageComponent));
	local = static_cast<decltype(local)>(*data);

	local->center = arg_count > 0 ? !!args[0] : true;

	dsda_InitBlockyHC(&local->component, x_offset, y_offset, vpt);
}

void dsda_UpdateSecretMessageHC(void* data)
{
	local = static_cast<SecretMessageComponent*>(data);

	dsda_UpdateComponentText(local->component.msg, sizeof(local->component.msg));
	dsda_RefreshHudText(&local->component);

	if(local->center)
		HUlib_setTextXCenter(&local->component.text);
}

void dsda_DrawSecretMessageHC(void* data)
{
	local = static_cast<SecretMessageComponent*>(data);

	dsda_DrawBasicText(&local->component);
}

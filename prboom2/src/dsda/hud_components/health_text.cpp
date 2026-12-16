// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Health Text HUD Component

#include "base.hpp"

#include "health_text.hpp"

struct HealthTextComponent
{
	dsda_text_t component;
};

static HealthTextComponent* local;

static void dsda_UpdateComponentText(char* str, size_t max_size)
{
	player_t* player;

	player = &players[displayplayer];

	snprintf(
		str,
		max_size,
		"%sHEL %3d%%",
		player->health <= hud_health_red ? dsda_TextColor(TextColorIndex::ExhudHealthBad) : player->health <= hud_health_yellow ? dsda_TextColor(TextColorIndex::ExhudHealthWarning) : player->health <= hud_health_green ? dsda_TextColor(TextColorIndex::ExhudHealthOk) : dsda_TextColor(TextColorIndex::ExhudHealthSuper),
		player->health
	);
}

void dsda_InitHealthTextHC(int x_offset, int y_offset, PatchTranslation vpt, int* args, int arg_count, void** data)
{
	*data = Z_Calloc(1, sizeof(HealthTextComponent));
	local = static_cast<decltype(local)>(*data);

	dsda_InitTextHC(&local->component, x_offset, y_offset, vpt);
}

void dsda_UpdateHealthTextHC(void* data)
{
	local = static_cast<HealthTextComponent*>(data);

	dsda_UpdateComponentText(local->component.msg, sizeof(local->component.msg));
	dsda_RefreshHudText(&local->component);
}

void dsda_DrawHealthTextHC(void* data)
{
	local = static_cast<HealthTextComponent*>(data);

	dsda_DrawBasicText(&local->component);
}

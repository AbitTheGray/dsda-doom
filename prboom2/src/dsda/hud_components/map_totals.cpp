// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Map Totals HUD Component

#include <format>

#include "base.hpp"
#include "stat_totals.hpp"

#include "map_totals.hpp"

struct MapTotalsComponent
{
	dsda_text_t component;
	dboolean include_kills, include_items, include_secrets;
	dboolean hide_totals;
};

static MapTotalsComponent* local;

static std::string dsda_LevelStats()
{
	const auto color = [](const bool all) { return dsda_TextColor(all ? TextColorIndex::MapTotalsMax : TextColorIndex::MapTotalsValue); };
	std::string text;

	const auto add = [&text, &color](const std::string_view label, const int32_t count, const int32_t total, const bool all)
	{
		if(!text.empty())
			text += "\n";
		text += dsda_PrintStats(label, color(all), count, total, !local->hide_totals || all);
	};

	if(local->include_kills)
		add(std::format("{}Monsters: ", dsda_TextColor(TextColorIndex::MapTotalsLabel)), dsda_GetCurrentKills(), dsda_GetMaxKills(), dsda_IsAllKills());
	if(local->include_items)
		add(std::format("{}Items: ", dsda_TextColor(TextColorIndex::MapTotalsLabel)), dsda_GetCurrentItems(), dsda_GetMaxItems(), dsda_IsAllItems());
	if(local->include_secrets)
		add(std::format("{}Secrets: ", dsda_TextColor(TextColorIndex::MapTotalsLabel)), dsda_GetCurrentSecrets(), dsda_GetMaxSecrets(), dsda_IsAllSecrets());

	return text;
}

static void dsda_UpdateComponentText(char* str, size_t max_size)
{
	dsda_CopyHudText(
		deathmatch ? dsda_PrintDMStats(TextColorIndex::MapTotalsMax, TextColorIndex::MapTotalsValue, " ") : dsda_LevelStats(),
		str, max_size
	);
}

void dsda_InitMapTotalsHC(int x_offset, int y_offset, PatchTranslation vpt, int* args, int arg_count, void** data)
{
	*data = Z_Calloc(1, sizeof(MapTotalsComponent));
	local = static_cast<decltype(local)>(*data);

	local->include_kills = args[0];
	local->include_items = args[1];
	local->include_secrets = args[2];

	local->hide_totals = args[3];

	if(!local->include_kills && !local->include_items && !local->include_secrets)
		local->include_kills = local->include_items = local->include_secrets = true;

	dsda_InitBlockyHC(&local->component, x_offset, y_offset, vpt);
}

void dsda_UpdateMapTotalsHC(void* data)
{
	local = static_cast<MapTotalsComponent*>(data);

	dsda_UpdateComponentText(local->component.msg, sizeof(local->component.msg));
	dsda_RefreshHudText(&local->component);
}

void dsda_DrawMapTotalsHC(void* data)
{
	local = static_cast<MapTotalsComponent*>(data);

	dsda_DrawBasicText(&local->component);
}

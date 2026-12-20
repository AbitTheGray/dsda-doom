// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Stat Totals HUD Component

#include <format>

#include "base.hpp"

#include "stat_totals.hpp"

struct StatTotalsComponent
{
	dsda_text_t component;
	dboolean include_kills, include_items, include_secrets;
	dboolean hide_totals;
	const char* label_k;
	const char* label_i;
	const char* label_s;
	const char* stat_separator;
};

static StatTotalsComponent* local;

std::string dsda_PrintStats(const std::string_view label, const std::string_view color, const int32_t count, const int32_t total, const bool show_total)
{
	if(show_total)
		return std::format("{}{}{}/{}", label, color, count, total);

	return std::format("{}{}{}", label, color, count);
}

std::string dsda_PrintDMStats(const TextColorIndex own_color, const TextColorIndex color, const std::string_view separator)
{
	std::string text;

	for(int32_t i = 0; i < g_maxplayers; ++i)
	{
		if(!playeringame[i])
			continue;

		int32_t result = 0;
		int32_t others = 0;

		for(int32_t p = 0; p < g_maxplayers; ++p)
		{
			if(!playeringame[p])
				continue;

			if(i != p)
			{
				result += players[i].frags[p];
				others -= players[p].frags[i];
			}
			else
			{
				result -= players[i].frags[p];
			}
		}

		if(!text.empty())
			text += separator;
		text += std::format("{}{}/{}", dsda_TextColor(i == displayplayer ? own_color : color), result, others);
	}

	return text;
}

void dsda_CopyHudText(const std::string_view text, char* str, const size_t max_size)
{
	const size_t length = text.copy(str, max_size - 1);
	str[length] = '\0';
}

static std::string dsda_LevelStats()
{
	const auto color = [](const bool all) { return dsda_TextColor(all ? TextColorIndex::ExhudTotalsMax : TextColorIndex::ExhudTotalsValue); };
	std::string text;

	const auto add = [&text, &color](const std::string_view label, const int32_t count, const int32_t total, const bool all)
	{
		if(!text.empty())
			text += local->stat_separator;
		text += dsda_PrintStats(label, color(all), count, total, !local->hide_totals || all);
	};

	if(local->include_kills)
		add(std::format("{}{}", dsda_TextColor(TextColorIndex::ExhudTotalsLabel), local->label_k), dsda_GetCurrentKills(), dsda_GetMaxKills(), dsda_IsAllKills());
	if(local->include_items)
		add(std::format("{}{}", dsda_TextColor(TextColorIndex::ExhudTotalsLabel), local->label_i), dsda_GetCurrentItems(), dsda_GetMaxItems(), dsda_IsAllItems());
	if(local->include_secrets)
		add(std::format("{}{}", dsda_TextColor(TextColorIndex::ExhudTotalsLabel), local->label_s), dsda_GetCurrentSecrets(), dsda_GetMaxSecrets(), dsda_IsAllSecrets());

	return text;
}

static void dsda_UpdateComponentText(char* str, size_t max_size)
{
	dsda_CopyHudText(
		deathmatch ? dsda_PrintDMStats(TextColorIndex::ExhudTotalsMax, TextColorIndex::ExhudTotalsValue, local->stat_separator) : dsda_LevelStats(),
		str, max_size
	);
}

void dsda_InitStatTotalsHC(int x_offset, int y_offset, PatchTranslation vpt, int* args, int arg_count, void** data)
{
	*data = Z_Calloc(1, sizeof(StatTotalsComponent));
	local = static_cast<decltype(local)>(*data);

	local->include_kills = args[0];
	local->include_items = args[1];
	local->include_secrets = args[2];

	// vertical orientation
	local->stat_separator = args[3] ? "\n" : " ";

	if(arg_count < 5 || args[4])
	{
		local->label_k = "K ";
		local->label_i = "I ";
		local->label_s = "S ";
	}
	else
	{
		local->label_k = "";
		local->label_i = "";
		local->label_s = "";
	}

	local->hide_totals = args[5];

	if(!local->include_kills && !local->include_items && !local->include_secrets)
	{
		local->include_kills = local->include_items = local->include_secrets = true;
	}

	dsda_InitTextHC(&local->component, x_offset, y_offset, vpt);
}

void dsda_UpdateStatTotalsHC(void* data)
{
	local = static_cast<StatTotalsComponent*>(data);

	dsda_UpdateComponentText(local->component.msg, sizeof(local->component.msg));
	dsda_RefreshHudText(&local->component);
}

void dsda_DrawStatTotalsHC(void* data)
{
	local = static_cast<StatTotalsComponent*>(data);

	dsda_DrawBasicText(&local->component);
}

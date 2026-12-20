// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Stat Totals HUD Component

#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#include "dsda/text_color.hpp"

// One statistic as HUD text: `label` (with its color), then the count in `color`, with the total behind it if wanted.
[[nodiscard]]
std::string dsda_PrintStats(std::string_view label, std::string_view color, int32_t count, int32_t total, bool show_total);

// The frags of every player in a deathmatch, as "scored/suffered", the displayed player in `own_color`.
[[nodiscard]]
std::string dsda_PrintDMStats(TextColorIndex own_color, TextColorIndex color, std::string_view separator);

// Copies a HUD text to its buffer; what does not fit is cut off.
void dsda_CopyHudText(std::string_view text, char* str, size_t max_size);

#ifdef __cplusplus
extern "C"
{
#endif

void dsda_InitStatTotalsHC(int x_offset, int y_offset, PatchTranslation vpt_flags, int* args, int arg_count, void** data);
void dsda_UpdateStatTotalsHC(void* data);
void dsda_DrawStatTotalsHC(void* data);

#ifdef __cplusplus
}
#endif

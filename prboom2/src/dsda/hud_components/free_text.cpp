// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Free Text HUD Component

#include <utility>

#include "base.hpp"
#include "dsda/hud_components/free_text.hpp"

#include "free_text.hpp"

struct FreeTextComponent
{
	dsda_text_t component;
};

static FreeTextComponent* local;

static char* free_text;

void dsda_UpdateFreeText()
{
	int i, j;
	const char* text;

	text = dsda_StringConfig(ConfigId::FreeText);

	if(free_text)
		Z_Free(free_text);

	free_text = static_cast<char*>(Z_Malloc(strlen(text) + 1));

	for(i = 0, j = 0; text[i]; ++i, ++j)
	{
		if(text[i] == '\\')
		{
			if(text[i + 1] == 'n')
			{
				free_text[j] = '\n';
				++i;
				continue;
			}

			if(text[i + 1] == 'c')
			{
				int color;
				int c10, c1;

				c10 = text[i + 2];
				if(c10 >= '0' && c10 <= '9')
				{
					c10 -= '0';

					c1 = text[i + 3];
					if(c1 >= '0' && c1 <= '9')
					{
						c1 -= '0';
						c10 *= 10;
						i += 3;
					}
					else
					{
						c1 = 0;
						i += 2;
					}

					color = c10 + c1;
				}
				else
				{
					color = 0;
					++i;
				}

				if(color < 0 || color >= std::to_underlying(ColorRange::HudLimit))
					color = 0;

				free_text[j] = '\x1b';
				free_text[j + 1] = HUlib_Color(static_cast<ColorRange>(color));
				++j;

				continue;
			}
		}

		free_text[j] = text[i];
	}

	free_text[j] = '\0';
}

static void dsda_UpdateComponentText(char* str, size_t max_size)
{
	if(free_text)
		snprintf(
			str,
			max_size,
			"%s%s",
			dsda_TextColor(TextColorIndex::ExhudFreeText),
			free_text
		);
	else
		str[0] = '\0';
}

void dsda_InitFreeTextHC(int x_offset, int y_offset, PatchTranslation vpt, int* args, int arg_count, void** data)
{
	*data = Z_Calloc(1, sizeof(FreeTextComponent));
	local = static_cast<decltype(local)>(*data);

	dsda_InitTextHC(&local->component, x_offset, y_offset, vpt);

	dsda_UpdateFreeText();
}

void dsda_UpdateFreeTextHC(void* data)
{
	local = static_cast<FreeTextComponent*>(data);

	dsda_UpdateComponentText(local->component.msg, sizeof(local->component.msg));
	dsda_RefreshHudText(&local->component);
}

void dsda_DrawFreeTextHC(void* data)
{
	local = static_cast<FreeTextComponent*>(data);

	dsda_DrawBasicText(&local->component);
}

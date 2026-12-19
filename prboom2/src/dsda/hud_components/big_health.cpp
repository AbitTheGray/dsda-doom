// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Big Health HUD Component

#include <utility>

#include "base.hpp"

#include "big_health.hpp"

// Doom's layout, in pixels of the 320x200 screen: the step from one digit to the next,
// and the gap right of and the offset below the top of the health icon.
// Nothing uses these; `dsda_InitBigHealthHC` sets the layout of each game.
[[maybe_unused]] static constexpr int32_t BigHealthPatchDeltaX = 14;
[[maybe_unused]] static constexpr int32_t BigHealthPatchSpacing = 2;
[[maybe_unused]] static constexpr int32_t BigHealthPatchVerticalSpacing = 2;

struct BigHealthComponent
{
	dsda_patch_component_t component;
};

static BigHealthComponent* local;

static int health_lump;
static int strength_lump;
static int patch_delta_x;
static int patch_vertical_spacing;
static int patch_spacing;

static void dsda_DrawComponent()
{
	player_t* player;
	int health;
	int x, y;
	ColorRange cm;

	player = &players[displayplayer];
	x = local->component.x;
	y = local->component.y;

	cm = player->health <= hud_health_red ? dsda_TextCR(TextColorIndex::StbarHealthBad) : player->health <= hud_health_yellow ? dsda_TextCR(TextColorIndex::StbarHealthWarning) : player->health <= hud_health_green ? dsda_TextCR(TextColorIndex::StbarHealthOk) : dsda_TextCR(TextColorIndex::StbarHealthSuper);

	V_DrawNumPatch(x, y, FG,
		player->powers[std::to_underlying(PowerType::Strength)] ? strength_lump : health_lump,
		ColorRange::Default, static_cast<PatchTranslation>((PatchTranslation)local->component.vpt));

	x += patch_spacing;
	y += patch_vertical_spacing;

	health = player->health < 0 ? 0 : player->health;

	dsda_DrawBigNumber(x, y, patch_delta_x, 0,
		cm, local->component.vpt, 3, health);
}

void dsda_InitBigHealthHC(int x_offset, int y_offset, PatchTranslation vpt, int* args, int arg_count, void** data)
{
	*data = Z_Calloc(1, sizeof(BigHealthComponent));
	local = static_cast<decltype(local)>(*data);

	if(heretic)
	{
		health_lump = R_NumPatchForSpriteIndex(SpriteId::HereticPtn2);
		strength_lump = health_lump;
		patch_delta_x = 10;
		patch_vertical_spacing = 6;
		patch_spacing = 4;
	}
	else if(hexen)
	{
		health_lump = R_NumPatchForSpriteIndex(SpriteId::HexenPtn2);
		strength_lump = health_lump;
		patch_delta_x = 10;
		patch_vertical_spacing = 6;
		patch_spacing = 4;
	}
	else
	{
		health_lump = R_NumPatchForSpriteIndex(SpriteId::Medi);
		strength_lump = R_NumPatchForSpriteIndex(SpriteId::Pstr);
		patch_delta_x = 14;
		patch_vertical_spacing = 2;
		patch_spacing = 2;
	}
	patch_spacing += R_NumPatchWidth(health_lump);
	dsda_InitPatchHC(&local->component, x_offset, y_offset, vpt);
}

void dsda_UpdateBigHealthHC(void* data)
{
	local = static_cast<BigHealthComponent*>(data);
}

void dsda_DrawBigHealthHC(void* data)
{
	local = static_cast<BigHealthComponent*>(data);

	dsda_DrawComponent();
}

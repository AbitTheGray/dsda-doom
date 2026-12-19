// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Big Ammo HUD Component

#include <utility>

#include "base.hpp"

#include "big_ammo.hpp"

// The step from one digit to the next, in pixels of the 320x200 screen.
static constexpr int32_t BigAmmoPatchDeltaX = 14;

struct BigAmmoComponent
{
	dsda_patch_component_t component;
};

static BigAmmoComponent* local;

static TextColorIndex dsda_AmmoColorBig(player_t* player)
{
	int ammo_percent;

	ammo_percent = P_AmmoPercent(player, player->readyweapon);

	if(ammo_percent < hud_ammo_red)
		return TextColorIndex::StbarAmmoBad;
	else if(ammo_percent < hud_ammo_yellow)
		return TextColorIndex::StbarAmmoWarning;
	else if(ammo_percent < 100)
		return TextColorIndex::StbarAmmoOk;
	else
		return TextColorIndex::StbarAmmoFull;
}

static void dsda_DrawComponent()
{
	player_t* player;
	AmmoType ammo_type;
	int ammo;

	if(hexen)
		return;

	player = &players[displayplayer];
	ammo_type = weaponinfo[std::to_underlying(player->readyweapon)].ammo;

	if(ammo_type == AmmoType::NoAmmo || !player->maxammo[std::to_underlying(ammo_type)])
		return;

	ammo = player->ammo[std::to_underlying(ammo_type)];

	dsda_DrawBigNumber(local->component.x, local->component.y, BigAmmoPatchDeltaX, 0,
		dsda_TextCR(dsda_AmmoColorBig(player)), local->component.vpt, 3, ammo);
}

void dsda_InitBigAmmoHC(int x_offset, int y_offset, PatchTranslation vpt, int* args, int arg_count, void** data)
{
	*data = Z_Calloc(1, sizeof(BigAmmoComponent));
	local = static_cast<decltype(local)>(*data);

	dsda_InitPatchHC(&local->component, x_offset, y_offset, vpt);
}

void dsda_UpdateBigAmmoHC(void* data)
{
	local = static_cast<BigAmmoComponent*>(data);
}

void dsda_DrawBigAmmoHC(void* data)
{
	local = static_cast<BigAmmoComponent*>(data);

	dsda_DrawComponent();
}

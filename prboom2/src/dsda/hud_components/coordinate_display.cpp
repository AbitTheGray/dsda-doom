// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Coordinate Display HUD Component

#include "base.hpp"

#include "coordinate_display.hpp"

// The speeds, in map units per tic, from which the player counts as running with SR40, with SR50, or faster than that.
// The velocity is what is left after friction (x 0.90625), so its thresholds are lower than those of the distance moved.
static constexpr double VelocitySr40Threshold = 15.11;
static constexpr double VelocitySr50Threshold = 19.35;
static constexpr double VelocityFastThreshold = 21.37;

static constexpr double DistanceSr40Threshold = 16.67;
static constexpr double DistanceSr50Threshold = 21.35;
static constexpr double DistanceFastThreshold = 23.58;

struct CoordinateDisplayComponent
{
	dsda_text_t dsda_x_display;
	dsda_text_t dsda_y_display;
	dsda_text_t dsda_z_display;
	dsda_text_t dsda_a_display;
	dsda_text_t dsda_v_display;
	dsda_text_t dsda_vx_display;
	dsda_text_t dsda_vy_display;
	dsda_text_t dsda_d_display;
	dsda_text_t dsda_dx_display;
	dsda_text_t dsda_dy_display;
};

static CoordinateDisplayComponent* local;

static const char* dsda_coordinate_color;
static const char* dsda_velocity_color;
static const char* dsda_distance_color;

static double dsda_CalculateVelocity()
{
	double vx, vy;

	vx = (double)players[displayplayer].mo->momx / FRACUNIT;
	vy = (double)players[displayplayer].mo->momy / FRACUNIT;

	return sqrt(vx * vx + vy * vy);
}

static double dsda_CalculateDistance()
{
	double vx, vy;
	mobj_t* mo;

	mo = players[displayplayer].mo;

	vx = (double)(mo->x - mo->PrevX) / FRACUNIT;
	vy = (double)(mo->y - mo->PrevY) / FRACUNIT;

	return sqrt(vx * vx + vy * vy);
}

static void dsda_WriteCoordinate(dsda_text_t* text, fixed_t x, const char* ch)
{
	char str[FixedStringLength];

	dsda_FixedToString(str, x);

	snprintf(text->msg, sizeof(text->msg), "%s%s: %s", dsda_coordinate_color, ch, str);

	dsda_RefreshHudText(text);
}

static void dsda_WriteAngle(dsda_text_t* text, angle_t x, const char* ch)
{
	dsda_angle_t value;

	value = dsda_SplitAngle(x);

	if(value.frac)
		snprintf(text->msg, sizeof(text->msg), "%s%s: %i.%03i",
			dsda_coordinate_color, ch, value.base, value.frac);
	else
		snprintf(text->msg, sizeof(text->msg), "%s%s: %i",
			dsda_coordinate_color, ch, value.base);

	dsda_RefreshHudText(text);
}

static void dsda_WriteCoordinateSimple(dsda_text_t* text, fixed_t x, const char* ch, const char* color)
{
	dsda_fixed_t value;

	value = dsda_SplitFixed(x);

	if(value.frac)
	{
		if(value.negative && !value.base)
			snprintf(text->msg, sizeof(text->msg), "%s%s: -%i.%03i",
				color, ch, value.base, 1000 * value.frac / 0xffff);
		else
			snprintf(text->msg, sizeof(text->msg), "%s%s: %i.%03i",
				color, ch, value.base, 1000 * value.frac / 0xffff);
	}
	else
		snprintf(text->msg, sizeof(text->msg), "%s%s: %i", color, ch, value.base);

	dsda_RefreshHudText(text);
}

static void dsda_WriteVelocity(dsda_text_t* text)
{
	double v;

	v = dsda_CalculateVelocity();

	dsda_velocity_color =
		v >= VelocityFastThreshold ? dsda_TextColor(TextColorIndex::ExhudCoordsFast) : v >= VelocitySr50Threshold ? dsda_TextColor(TextColorIndex::ExhudCoordsSr50) : v >= VelocitySr40Threshold ? dsda_TextColor(TextColorIndex::ExhudCoordsSr40) : dsda_TextColor(TextColorIndex::ExhudCoordsMf50);

	if(v)
		snprintf(text->msg, sizeof(text->msg), "%sV: %.3f", dsda_velocity_color, v);
	else
		snprintf(text->msg, sizeof(text->msg), "%sV: 0", dsda_velocity_color);

	dsda_RefreshHudText(text);
}

static void dsda_WriteDistance(dsda_text_t* text)
{
	double v;

	v = dsda_CalculateDistance();

	dsda_distance_color =
		v >= DistanceFastThreshold ? dsda_TextColor(TextColorIndex::ExhudCoordsFast) : v >= DistanceSr50Threshold ? dsda_TextColor(TextColorIndex::ExhudCoordsSr50) : v >= DistanceSr40Threshold ? dsda_TextColor(TextColorIndex::ExhudCoordsSr40) : dsda_TextColor(TextColorIndex::ExhudCoordsMf50);

	if(v)
		snprintf(text->msg, sizeof(text->msg), "%sD: %.3f", dsda_distance_color, v);
	else
		snprintf(text->msg, sizeof(text->msg), "%sD: 0", dsda_distance_color);

	dsda_RefreshHudText(text);
}

void dsda_InitCoordinateDisplayHC(int x_offset, int y_offset, PatchTranslation vpt, int* args, int arg_count, void** data)
{
	*data = Z_Calloc(1, sizeof(CoordinateDisplayComponent));
	local = static_cast<decltype(local)>(*data);

	dsda_coordinate_color = dsda_TextColor(TextColorIndex::ExhudCoordsBase);

	dsda_InitTextHC(&local->dsda_x_display, x_offset, y_offset, vpt);
	dsda_InitTextHC(&local->dsda_y_display, x_offset, y_offset + 8, vpt);
	dsda_InitTextHC(&local->dsda_z_display, x_offset, y_offset + 16, vpt);
	dsda_InitTextHC(&local->dsda_a_display, x_offset, y_offset + 24, vpt);
	dsda_InitTextHC(&local->dsda_v_display, x_offset, y_offset + 40, vpt);
	dsda_InitTextHC(&local->dsda_vx_display, x_offset, y_offset + 48, vpt);
	dsda_InitTextHC(&local->dsda_vy_display, x_offset, y_offset + 56, vpt);
	dsda_InitTextHC(&local->dsda_d_display, x_offset, y_offset + 72, vpt);
	dsda_InitTextHC(&local->dsda_dx_display, x_offset, y_offset + 80, vpt);
	dsda_InitTextHC(&local->dsda_dy_display, x_offset, y_offset + 88, vpt);
}

void dsda_UpdateCoordinateDisplayHC(void* data)
{
	mobj_t* mo;

	local = static_cast<CoordinateDisplayComponent*>(data);

	mo = players[displayplayer].mo;

	dsda_WriteCoordinate(&local->dsda_x_display, mo->x, "X");
	dsda_WriteCoordinate(&local->dsda_y_display, mo->y, "Y");
	dsda_WriteCoordinate(&local->dsda_z_display, mo->z, "Z");
	dsda_WriteAngle(&local->dsda_a_display, mo->angle, "A");
	dsda_WriteVelocity(&local->dsda_v_display);
	dsda_WriteCoordinateSimple(&local->dsda_vx_display, mo->momx, "X", dsda_velocity_color);
	dsda_WriteCoordinateSimple(&local->dsda_vy_display, mo->momy, "Y", dsda_velocity_color);
	dsda_WriteDistance(&local->dsda_d_display);
	dsda_WriteCoordinateSimple(&local->dsda_dx_display, mo->x - mo->PrevX, "X", dsda_distance_color);
	dsda_WriteCoordinateSimple(&local->dsda_dy_display, mo->y - mo->PrevY, "Y", dsda_distance_color);

	dsda_RefreshHudText(&local->dsda_x_display);
	dsda_RefreshHudText(&local->dsda_y_display);
	dsda_RefreshHudText(&local->dsda_z_display);
	dsda_RefreshHudText(&local->dsda_a_display);
	dsda_RefreshHudText(&local->dsda_v_display);
	dsda_RefreshHudText(&local->dsda_vx_display);
	dsda_RefreshHudText(&local->dsda_vy_display);
	dsda_RefreshHudText(&local->dsda_d_display);
	dsda_RefreshHudText(&local->dsda_dx_display);
	dsda_RefreshHudText(&local->dsda_dy_display);
}

void dsda_DrawCoordinateDisplayHC(void* data)
{
	local = static_cast<CoordinateDisplayComponent*>(data);

	dsda_DrawBasicText(&local->dsda_x_display);
	dsda_DrawBasicText(&local->dsda_y_display);
	dsda_DrawBasicText(&local->dsda_z_display);
	dsda_DrawBasicText(&local->dsda_a_display);
	dsda_DrawBasicText(&local->dsda_v_display);
	dsda_DrawBasicText(&local->dsda_vx_display);
	dsda_DrawBasicText(&local->dsda_vy_display);
	dsda_DrawBasicText(&local->dsda_d_display);
	dsda_DrawBasicText(&local->dsda_dx_display);
	dsda_DrawBasicText(&local->dsda_dy_display);
}

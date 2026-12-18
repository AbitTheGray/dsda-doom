// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *      Renderer main interface.
 */

#pragma once

#include <bit>
#include <numbers>
#include <type_traits>

#include "d_player.hpp"
#include "r_data.hpp"

// SoM: I am really speechless at this... just... why?
// Lighting in doom was originally clamped off to just 16 brightness levels
// for sector lighting. Simply changing the constants is enough to change this
// it seriously bottles the mind why this wasn't done in doom from the start
// except for maybe memory usage savings.

// The most sector light levels the light tables have room for; `LIGHTLEVELS` is the number in use (16 with Doom's
// light maps, otherwise 32).
inline constexpr int32_t LightLevelsMax = 32;
// The number of light rows for walls and sprites, picked by how large they are on the screen.
inline constexpr int32_t MaxLightScale = 48;
// Turns a scale (scaled to a 320-wide view) into light units: walls and sprites take their row from it, and the floor
// and ceiling rows are built with it.
inline constexpr int32_t LightScaleShift = 12;
// The number of light rows for floors and ceilings, picked by distance.
inline constexpr int32_t MaxLightZ = 128;
// Turns a floor or ceiling distance into one of those rows.
inline constexpr int32_t LightZShift = 20;

// The light levels in the COLORMAP lump: map 0 (brightest) to 31 (darkest).
inline constexpr int32_t NumColormaps = 32;
// The index of the invulnerability colormap, right after the light levels.
inline constexpr int32_t InverseColormap = 32;

// 1.6 / 1.333333, about 1.2: the OpenGL renderer multiplies a display aspect ratio by it (`gl_ratio`, `gl_render_ratio`)
// and divides its render multiplier by it.
inline constexpr float RMul = 1.6f / 1.333333f;

// Map units per OpenGL unit.
inline constexpr float MapCoefficient = 128.0f;
// The same in `fixed_t` units.
inline constexpr float MapScale = MapCoefficient * static_cast<float>(FRACUNIT);

// The type degree and radian conversions compute in: `float` for an `int` or a `float`, `double` for a `double`.
template<typename T>
using AngleMath = std::common_type_t<T, float>;

// Degrees to radians, and back: one multiplication by a factor computed at compile time, in the argument's precision.
// Floating point is fine here: these serve rendering and the view, never the game state.
template<typename T>
[[nodiscard]]
inline constexpr auto DegreesToRadians(const T degrees) requires std::is_arithmetic_v<T>
{
	using R = AngleMath<T>;
	return static_cast<R>(degrees) * (std::numbers::pi_v<R> / R{180});
}

template<typename T>
[[nodiscard]]
inline constexpr auto RadiansToDegrees(const T radians) requires std::is_arithmetic_v<T>
{
	using R = AngleMath<T>;
	return static_cast<R>(radians) * (R{180} / std::numbers::pi_v<R>);
}

// The conversions are exact at the points that matter: a full turn is the correctly rounded 2 pi (the value the old
// macro gave in our fast-math build, 0x40c90fdb), half a turn is pi, and pi goes back to 180 degrees.
static_assert(std::bit_cast<uint32_t>(DegreesToRadians(360.0f)) == 0x40c90fdb);
static_assert(DegreesToRadians(180.0f) == std::numbers::pi_v<float> && DegreesToRadians(180.0) == std::numbers::pi);
static_assert(RadiansToDegrees(std::numbers::pi_v<float>) == 180.0f && RadiansToDegrees(std::numbers::pi) == 180.0);

#ifdef __cplusplus
extern "C"
{
#endif

extern int r_frame_count;

//
// POV related.
//

extern fixed_t viewcos;
extern fixed_t viewsin;
extern fixed_t viewtancos;
extern fixed_t viewtansin;
extern int viewwidth;
extern int viewheight;
extern int centerx;
extern int centery;
extern fixed_t globaluclip;
extern fixed_t globaldclip;
extern fixed_t centerxfrac;
extern fixed_t centeryfrac;
extern fixed_t yaspectmul;
extern fixed_t viewheightfrac; //e6y: for correct cliping of things
extern fixed_t projection;
extern fixed_t skyiscale;
// e6y: wide-res
extern int wide_centerx;

// proff 11/06/98: Added for high-res
extern fixed_t projectiony;
extern int validcount;
extern int validcount2;
// e6y: Added for more precise flats drawing
extern fixed_t viewfocratio;

//
// Lighting LUT.
// Used for z-depth cuing per column/row,
//  and other lighting effects (sector ambient, flash).
//

// Lighting constants.

extern int LIGHTSEGSHIFT;
extern int LIGHTBRIGHT;
extern int LIGHTLEVELS;

// killough 3/20/98: Allow colormaps to be dynamic (e.g. underwater)
extern const lighttable_t* (*scalelight)[MaxLightScale];
extern const lighttable_t* (*c_zlight)[LightLevelsMax][MaxLightZ];
extern const lighttable_t* (*zlight)[MaxLightZ];
extern const lighttable_t* fullcolormap;
extern int numcolormaps; // killough 4/4/98: dynamic number of maps
extern const lighttable_t** colormaps;
// killough 3/20/98, 4/4/98: end dynamic colormaps

extern const byte* colormap_lump;

//e6y: for Boom colormaps in OpenGL mode
extern dboolean use_boom_cm;
extern int boom_cm; // current colormap
extern int frame_fixedcolormap;

extern int extralight;
extern const lighttable_t* fixedcolormap;

//
// Utility functions.
//

// pure: only reads its arguments and memory; changes nothing.
[[nodiscard]]
int R_CompatiblePointOnSide(fixed_t x, fixed_t y, const node_t* node);
// pure: only reads its arguments and memory; changes nothing.
[[nodiscard]]
int R_ZDoomPointOnSide(fixed_t x, fixed_t y, const node_t* node);
extern int (*R_PointOnSide)(fixed_t x, fixed_t y, const node_t* node);

// pure: only reads its arguments and memory; changes nothing.
[[nodiscard]]
int R_CompatiblePointOnSegSide(fixed_t x, fixed_t y, const seg_t* line);
// pure: only reads its arguments and memory; changes nothing.
[[nodiscard]]
int R_ZDoomPointOnSegSide(fixed_t x, fixed_t y, const seg_t* line);
extern int (*R_PointOnSegSide)(fixed_t x, fixed_t y, const seg_t* line);

angle_t R_PointToAngle2(fixed_t x1, fixed_t y1, fixed_t x, fixed_t y);
subsector_t* R_PointInSubsector(fixed_t x, fixed_t y);
sector_t* R_PointInSector(fixed_t x, fixed_t y);
void R_SectorCenter(fixed_t* x, fixed_t* y, sector_t* sec);
void R_LineCenter(fixed_t* x, fixed_t* y, line_t* line);

//e6y: made more precise
angle_t R_PointToAngleEx(fixed_t x, fixed_t y);
angle_t R_PointToAngleEx2(fixed_t x1, fixed_t y1, fixed_t x, fixed_t y);
angle_t R_PointToPseudoAngle(fixed_t x, fixed_t y);

//
// REFRESH - the actual rendering functions.
//

void R_ResetColorMap();
void R_RenderPlayerView(player_t* player); // Called by G_Drawer.
void R_Init();                         // Called by startup code.
void R_SetViewSize();                  // Called by M_Responder.
void R_ExecuteSetViewSize();           // cph - called by D_Display to complete a view resize
dboolean R_FullView();
dboolean R_PartialView();
dboolean R_StatusBarVisible();

// The same value as the old `Pi` define.
static_assert(std::numbers::pi_v<float> == 3.14159265358979323846f);

extern int viewport[4];
extern float modelMatrix[16];
extern float projMatrix[16];
int R_Project(float objx, float objy, float objz, float* winx, float* winy, float* winz);

#ifdef __cplusplus
}
#endif

extern dboolean setsizeneeded;

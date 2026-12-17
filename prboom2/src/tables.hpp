// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *      Lookup tables.
 *      Do not try to look them up :-).
 *      In the order of appearance:
 *
 *      int finetangent[4096]   - Tangens LUT.
 *       Should work with BAM fairly well (12 of 16bit,
 *      effectively, by shifting).
 *
 *      int finesine[10240]             - Sine lookup.
 *       Guess what, serves as cosine, too.
 *       Remarkable thing is, how to use BAMs with this?
 *
 *      int tantoangle[2049]    - ArcTan LUT,
 *        maps tan(angle) to angle fast. Gotta search.
 */

#pragma once

#include <numbers>

#include "m_fixed.hpp"

// The same value as the old `M_PI` define.
static_assert(std::numbers::pi == 3.14159265358979323846);

typedef unsigned angle_t;

// Angles in BAM units (binary angle measurement): the full circle is 2^32 units, so an angle wraps around by itself.
inline constexpr angle_t Angle45 = 0x20000000u;
inline constexpr angle_t Angle90 = 0x40000000u;
inline constexpr angle_t Angle135 = 0x60000000u;
inline constexpr angle_t Angle180 = 0x80000000u;
inline constexpr angle_t Angle225 = 0xa0000000u;
inline constexpr angle_t Angle270 = 0xc0000000u;
inline constexpr angle_t Angle315 = 0xe0000000u;
// One degree and 60 degrees, rounded down: the full circle is not a multiple of 360 units.
inline constexpr angle_t Angle1 = Angle45 / 45;
inline constexpr angle_t Angle60 = Angle180 / 3;
// The largest angle, one unit short of the full circle.
inline constexpr angle_t AngleMax = 0xffffffffu;

// The number of fine angles in a full circle (the angle unit of the trig tables `finesine` and `finetangent`).
inline constexpr int32_t FineAngles = 8192;
// Wraps a fine angle into one full circle.
inline constexpr int32_t FineMask = FineAngles - 1;
// Turns an angle into a fine angle: keeps the top 13 of its 32 bits (0x100000000 units become 0x2000).
inline constexpr int32_t AngleToFineShift = 19;

// Pi as a `fixed_t`, rounded down.
inline constexpr fixed_t FixedPi = static_cast<fixed_t>(std::numbers::pi * FRACUNIT);
static_assert(FixedPi == 205887);

// The `tantoangle` index of slope 1 (45 degrees): `SlopeDiv` scales a slope from 0 to 1 to an index from 0 to this,
// and clamps steeper ones to it.
inline constexpr int32_t SlopeRange = 2048;
// The fraction bits of a slope as a `tantoangle` index.
inline constexpr int32_t SlopeBits = 11;
// Turns a `fixed_t` slope (FRACBITS fraction bits) into a `tantoangle` index (SlopeBits fraction bits).
inline constexpr int32_t DBits = FRACBITS - SlopeBits;

// An angle as a signed number of BAM units.
// For the places that work with signed angles (a pitch from -90 to +90 degrees, an AngleDifference):
// compared with, or computed from, an unsigned `Angle*` constant they would otherwise be treated as unsigned.
[[nodiscard]]
inline constexpr int32_t SignedAngle(const angle_t angle)
{
	return static_cast<int32_t>(angle);
}

// An angle in degrees, from 0 up to 360, at the precision of the fine angles.
[[nodiscard]]
inline constexpr float AngleToPitchFloat(const angle_t angle)
{
	return static_cast<float>(angle >> AngleToFineShift) * 360.0f / FineAngles;
}

// A pitch as a look direction (`player_t::lookdir`): the inverse of pitch = -lookdir * Angle1 / pi.
[[nodiscard]]
inline constexpr int32_t AngleToLookDir(const angle_t angle)
{
	return static_cast<int32_t>(-(SignedAngle(angle) * std::numbers::pi / Angle1));
}

#ifdef __cplusplus
extern "C"
{
#endif

// Angles are modular, so the difference between two of them has to be computed
// in unsigned arithmetic and only then reinterpreted as signed. Casting each
// angle to int32_t first overflows whenever they are more than half a circle
// apart - which is exactly the wraparound case this is used for - and signed
// overflow is undefined behaviour: the optimiser assumes it cannot happen and
// gets the sign, and so the turn direction, wrong.
constexpr int32_t AngleDifference(angle_t left, angle_t right)
{
	return static_cast<int32_t>(left - right);
}

// Magnitude of an AngleDifference. abs() is undefined for the exact half
// circle (INT32_MIN), so negate through uint32_t instead, which reproduces the
// two's complement result the recorded demos were made against.
constexpr int32_t AngleAbs(int32_t difference)
{
	return difference >= 0
		? difference
		: static_cast<int32_t>(0u - static_cast<uint32_t>(difference));
}

// lookdir range is -110 (down) to 90 (up)
// pitch is -lookdir * ang1 / pi
// precomputed to avoid compiler-dependent floating point operation!
static const angle_t raven_angle_down_limit = 0x18e70000; // (angle_t) (int) (110 * Angle1 / std::numbers::pi);
static const angle_t raven_angle_up_limit = 0xeba00000;   // (angle_t) (int) (-90 * Angle1 / std::numbers::pi);

// Load trig tables if needed
void R_LoadTrigTables();

// Effective size is 10240.
extern fixed_t finesine[5 * FineAngles / 4];

// Re-use data, is just PI/2 phase shift.
static fixed_t* const finecosine = finesine + (FineAngles / 4);

// Effective size is 4096.
extern fixed_t finetangent[FineAngles / 2];

// Effective size is 2049;
// The +1 size is to handle the case when x==y without additional checking.

extern angle_t tantoangle[SlopeRange + 1];

// Utility function, called by R_PointToAngle.
typedef int (*slope_div_fn)(unsigned int num, unsigned int den);
int SlopeDiv(unsigned int num, unsigned int den);
int SlopeDivEx(unsigned int num, unsigned int den);

// More utility functions, courtesy of Quasar (James Haley).
// These are straight from Eternity so demos stay in sync.
inline static angle_t FixedToAngle(fixed_t a)
{
	return (angle_t)(((uint64_t)a * Angle1) >> FRACBITS);
}

inline static fixed_t AngleToFixed(angle_t a)
{
	return (fixed_t)(((uint64_t)a << FRACBITS) / Angle1);
}

// [XA] Clamped angle->slope, for convenience
inline static fixed_t AngleToSlope(int a)
{
	if(a > SignedAngle(Angle90))
		return finetangent[0];
	else if(-a > SignedAngle(Angle90))
		return finetangent[FineAngles / 2 - 1];
	else
		return finetangent[(Angle90 - static_cast<angle_t>(a)) >> AngleToFineShift];
}

// [XA] Ditto, using fixed-point-degrees input
inline static fixed_t DegToSlope(fixed_t a)
{
	if(a >= 0)
		return AngleToSlope(FixedToAngle(a));
	else
		return AngleToSlope(-(int)FixedToAngle(-a));
}

#ifdef __cplusplus
}
#endif

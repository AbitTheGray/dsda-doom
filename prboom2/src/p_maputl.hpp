// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *      Map utility functions
 */

#pragma once

#include "r_defs.hpp"
#include "doomstat.hpp"
#include "m_bbox.hpp"

#include "cpp/Util.hpp"

// What P_PathTraverse collects along its line.
enum struct PathTraverseFlag : uint8_t
{
	AddLines = Bit<uint8_t>(0u),
	AddThings = Bit<uint8_t>(1u),
	EarlyOut = Bit<uint8_t>(2u),
};
ENUM_FLAGS_FUNC(PathTraverseFlag)

/* mapblocks are used to check movement against lines and things */
inline constexpr int32_t MapBlockUnits = 128;
inline constexpr fixed_t MapBlockSize = MapBlockUnits * FRACUNIT;
inline constexpr int32_t MapBlockShift = FRACBITS + 7;
[[maybe_unused]] inline constexpr fixed_t MapBlockMask = MapBlockSize - 1;
inline constexpr int32_t MapBlockToFrac = MapBlockShift - FRACBITS;

inline constexpr int32_t NumAutomapLineTraces = 64;
inline constexpr int32_t NumAutomapRectangleTraces = 64;

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct
{
	fixed_t top;
	fixed_t bottom;
	fixed_t range;
	fixed_t lowfloor;
	sector_t* frontsector;
	sector_t* backsector;

	dboolean touchmidtex;
	dboolean abovemidtex;
} line_opening_t;

typedef struct
{
	fixed_t x;
	fixed_t y;
	fixed_t dx;
	fixed_t dy;
} divline_t;

typedef struct
{
	fixed_t frac; /* along trace line */
	dboolean isaline;

	union
	{
		mobj_t* thing;
		line_t* line;
	} d;
} intercept_t;

typedef dboolean (*traverser_t)(intercept_t* in);

// pure: only reads its arguments and memory; changes nothing.
[[nodiscard]]
int P_CompatiblePointOnLineSide(fixed_t x, fixed_t y, const line_t* line);
// pure: only reads its arguments and memory; changes nothing.
[[nodiscard]]
int P_ZDoomPointOnLineSide(fixed_t x, fixed_t y, const line_t* line);
extern int (*P_PointOnLineSide)(fixed_t x, fixed_t y, const line_t* line);

extern intercept_t *intercepts, *intercept_p;
void P_MakeDivline(const line_t* li, divline_t* dl);

// pure: only reads its arguments and memory; changes nothing.
[[nodiscard]]
int P_CompatiblePointOnDivlineSide(fixed_t x, fixed_t y, const divline_t* line);
// pure: only reads its arguments and memory; changes nothing.
[[nodiscard]]
int P_ZDoomPointOnDivlineSide(fixed_t x, fixed_t y, const divline_t* line);
extern int (*P_PointOnDivlineSide)(fixed_t x, fixed_t y, const divline_t* line);

void check_intercept();

void P_LineOpening(const line_t* linedef, const mobj_t* actor);
void P_UnsetThingPosition(mobj_t* thing);
void P_SetThingPosition(mobj_t* thing);
dboolean P_BlockLinesIterator(int x, int y, dboolean func(line_t*));
dboolean P_BlockLinesIterator2(int x, int y, dboolean func(line_t*));
dboolean P_BlockThingsIterator(int x, int y, dboolean func(mobj_t*));
dboolean P_PathTraverse(fixed_t x1, fixed_t y1, fixed_t x2, fixed_t y2,
	PathTraverseFlag flags, dboolean trav(intercept_t*));

angle_t P_PointToAngle(fixed_t xo, fixed_t yo, fixed_t x, fixed_t y);
mobj_t* P_RoughTargetSearch(mobj_t* mo, angle_t fov, int distance);

// MAES: support 512x512 blockmaps.
int P_GetSafeBlockX(int coord);
int P_GetSafeBlockY(int coord);

extern line_opening_t line_opening;
extern divline_t trace;

dboolean P_GetMidTexturePosition(const line_t* line, int sideno, fixed_t* top, fixed_t* bottom);

// bes 01/20/24: foul hacks to draw these lines on automap
//  bes 02/28/24: moved this to maputl.h and renamed pathtrace to amlinetrace
typedef struct
{
	fixed_t x1, y1, x2, y2;
	int when;
} amlinetrace_t;

void P_ResetTeleptFromSector(int i);
void P_ResetTeleptList();

extern amlinetrace_t amlinetraces[NumAutomapLineTraces];
extern unsigned int cur_amlinetrace;

// bes 02/28/24: automap rectangle traces for blocks (itc ovf blockmap tiles)
typedef struct
{
	fixed_t x1, y1, x2, y2;
	int when;
} amrecttrace_t;

extern amrecttrace_t amrecttraces[NumAutomapRectangleTraces];
extern unsigned int cur_amrecttrace;

#ifdef __cplusplus
}
#endif

// Defined here so the compiler sees the bodies at every call site (they are const or pure, see the comments).

//
// P_AproxDistance
// Gives an estimation of distance (not exact)
//

// const: the result depends only on the arguments; nothing else is read or changed.
[[nodiscard]]
inline fixed_t P_AproxDistance(fixed_t dx, fixed_t dy)
{
	dx = WrappingAbs(dx);
	dy = WrappingAbs(dy);
	if(dx < dy)
		return WrappingSub(WrappingAdd(dx, dy), dx >> 1);
	return WrappingSub(WrappingAdd(dx, dy), dy >> 1);
}

//
// P_BoxOnLineSide
// Considers the line to be infinite
// Returns side 0 or 1, -1 if box crosses the line.
//
// killough 5/3/98: reformatted, cleaned up

// pure: only reads its arguments and memory; changes nothing.
[[nodiscard]]
inline int P_BoxOnLineSide(const fixed_t* tmbox, const line_t* ld)
{
	switch(ld->slopetype)
	{
			int p;
		default: // shut up compiler warnings -- killough
		case SlopeType::Horizontal:
			return
				(tmbox[std::to_underlying(BoxEdge::Bottom)] > ld->v1->y) == (p = tmbox[std::to_underlying(BoxEdge::Top)] > ld->v1->y) ? p ^ (ld->dx < 0) : -1;
		case SlopeType::Vertical:
			return
				(tmbox[std::to_underlying(BoxEdge::Left)] < ld->v1->x) == (p = tmbox[std::to_underlying(BoxEdge::Right)] < ld->v1->x) ? p ^ (ld->dy < 0) : -1;
		case SlopeType::Positive:
			return
				P_PointOnLineSide(tmbox[std::to_underlying(BoxEdge::Right)], tmbox[std::to_underlying(BoxEdge::Bottom)], ld) ==
				(p = P_PointOnLineSide(tmbox[std::to_underlying(BoxEdge::Left)], tmbox[std::to_underlying(BoxEdge::Top)], ld))
				? p
				: -1;
		case SlopeType::Negative:
			return
				(P_PointOnLineSide(tmbox[std::to_underlying(BoxEdge::Left)], tmbox[std::to_underlying(BoxEdge::Bottom)], ld)) ==
				(p = P_PointOnLineSide(tmbox[std::to_underlying(BoxEdge::Right)], tmbox[std::to_underlying(BoxEdge::Top)], ld))
				? p
				: -1;
	}
}

//
// P_InterceptVector
// Returns the fractional intercept point
// along the first divline.
// This is only called by the addthings
// and addlines traversers.
//

/* cph - this is killough's 4/19/98 version of P_InterceptVector and
 *  P_InterceptVector2 (which were interchangeable). We still use this
 *  in compatibility mode. */
// pure: only reads its arguments and memory; changes nothing.
[[nodiscard]]
inline fixed_t P_InterceptVector2(const divline_t* v2, const divline_t* v1)
{
	const fixed_t den = WrappingSub(FixedMul(v1->dy >> 8, v2->dx), FixedMul(v1->dx >> 8, v2->dy));
	if(den == 0)
		return 0;

	const fixed_t num = WrappingAdd(
		FixedMul(WrappingSub(v1->x, v2->x) >> 8, v1->dy),
		FixedMul(WrappingSub(v2->y, v1->y) >> 8, v1->dx)
	);
	return FixedDiv(num, den);
}

// pure: only reads its arguments and memory; changes nothing.
[[nodiscard]]
inline fixed_t P_InterceptVector(const divline_t* v2, const divline_t* v1)
{
	if(compatibility_level < CompLevel::Prboom4)
		return P_InterceptVector2(v2, v1);
	else
	{
		/* cph - This was introduced at prboom_4_compatibility - no precision/overflow problems */
		int64_t den = (int64_t)v1->dy * v2->dx - (int64_t)v1->dx * v2->dy;
		den >>= 16;
		if(!den)
			return 0;
		return (fixed_t)(((int64_t)(v1->x - v2->x) * v1->dy - (int64_t)(v1->y - v2->y) * v1->dx) / den);
	}
}

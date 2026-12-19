// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *      LineOfSight/Visibility checks, uses REJECT Lookup Table.
 */

#include <utility>

#include "doomstat.hpp"
#include "doomtype.hpp"
#include "r_main.hpp"
#include "p_map.hpp"
#include "p_maputl.hpp"
#include "p_setup.hpp"
#include "m_bbox.hpp"
#include "lprintf.hpp"
#include "g_overflow.hpp"
#include "e6y.hpp" //e6y
#include "hexen/po_man.hpp"

#include "dsda/map_format.hpp"

/*
==============================================================================

P_CheckSight
This uses specialized forms of the maputils routines for optimized performance

==============================================================================
*/

static fixed_t sightzstart;           // eye z of looker
static fixed_t topslope, bottomslope; // slopes to top and bottom of target
static int sightcounts[3];

CrossSubsectorFunc P_CrossSubsector;

/*
==============
=
= PTR_SightTraverse
=
==============
*/

static dboolean PTR_SightTraverse(intercept_t* in)
{
	line_t* li;
	fixed_t slope;

	li = in->d.line;

	//
	// crosses a two sided line
	//
	P_LineOpening(li, nullptr);

	if(line_opening.bottom >= line_opening.top) // quick test for totally closed doors
		return false;                           // stop

	if(li->frontsector->floorheight != li->backsector->floorheight)
	{
		slope = FixedDiv(line_opening.bottom - sightzstart, in->frac);
		if(slope > bottomslope)
			bottomslope = slope;
	}

	if(li->frontsector->ceilingheight != li->backsector->ceilingheight)
	{
		slope = FixedDiv(line_opening.top - sightzstart, in->frac);
		if(slope < topslope)
			topslope = slope;
	}

	if(topslope <= bottomslope)
		return false; // stop

	return true; // keep going
}



/*
==================
=
= P_SightBlockLinesIterator
=
===================
*/

static dboolean P_SightCheckLine(line_t* ld)
{
	int s1, s2;
	divline_t dl;

	if(ld->validcount == validcount)
		return true; // line has already been checked

	ld->validcount = validcount;

	s1 = P_PointOnDivlineSide(ld->v1->x, ld->v1->y, &trace);
	s2 = P_PointOnDivlineSide(ld->v2->x, ld->v2->y, &trace);
	if(s1 == s2)
		return true; // line isn't crossed

	P_MakeDivline(ld, &dl);

	s1 = P_PointOnDivlineSide(trace.x, trace.y, &dl);
	s2 = P_PointOnDivlineSide(WrappingAdd(trace.x, trace.dx), WrappingAdd(trace.y, trace.dy), &dl);
	if(s1 == s2)
		return true; // line isn't crossed

	if(!ld->backsector)
		return false; // stop checking

	check_intercept(); // killough

	// store the line for later intersection testing
	intercept_p->d.line = ld;
	intercept_p++;

	return true;
}

static dboolean P_SightBlockLinesIterator(int x, int y)
{
	int offset;
	int* list;

	offset = y * bmapwidth + x;

	// Invalid block, ignore this one
	if(offset < 0)
		return true;

	if(map_format.polyobjs)
	{
		polyblock_t* polyLink;
		seg_t** segList;
		int i;

		polyLink = PolyBlockMap[offset];
		while(polyLink)
		{
			if(polyLink->polyobj)
			{
				// only check non-empty links
				if(polyLink->polyobj->validcount != validcount)
				{
					segList = polyLink->polyobj->segs;

					for(i = 0; i < polyLink->polyobj->numsegs; i++, segList++)
						if(!P_SightCheckLine((*segList)->linedef))
							return false;

					polyLink->polyobj->validcount = validcount;
				}
			}
			polyLink = polyLink->next;
		}
	}

	offset = *(blockmap + offset);

	for(list = blockmaplump + offset; *list != -1; list++)
		if(!P_SightCheckLine(&lines[*list]))
			return false;

	return true; // everything was checked
}

/*
====================
=
= P_SightTraverseIntercepts
=
= Returns true if the traverser function returns true for all lines
====================
*/

static dboolean P_SightTraverseIntercepts()
{
	int count;
	fixed_t dist;
	intercept_t *scan, *in;
	divline_t dl;

	count = intercept_p - intercepts;
	//
	// calculate intercept distance
	//
	for(scan = intercepts; scan < intercept_p; scan++)
	{
		P_MakeDivline(scan->d.line, &dl);
		scan->frac = P_InterceptVector(&trace, &dl);
	}

	//
	// go through in order
	//
	in = nullptr; // shut up compiler warning

	while(count--)
	{
		dist = INT_MAX;
		for(scan = intercepts; scan < intercept_p; scan++)
			if(scan->frac < dist)
			{
				dist = scan->frac;
				in = scan;
			}

		if(!PTR_SightTraverse(in))
			return false; // don't bother going farther
		in->frac = INT_MAX;
	}

	return true; // everything was traversed
}



/*
==================
=
= P_SightPathTraverse
=
= Traces a line from x1,y1 to x2,y2, calling the traverser function for each
= Returns true if the traverser function returns true for all lines
==================
*/

static dboolean P_SightPathTraverse(fixed_t x1, fixed_t y1, fixed_t x2, fixed_t y2)
{
	fixed_t xt1, yt1, xt2, yt2;
	fixed_t xstep, ystep;
	fixed_t partial;
	fixed_t xintercept, yintercept;
	int mapx, mapy, mapxstep, mapystep;
	int count;

	validcount++;
	intercept_p = intercepts;

	if((WrappingSub(x1, bmaporgx) & (MapBlockSize - 1)) == 0)
		x1 = WrappingAdd(x1, FRACUNIT); // don't side exactly on a line
	if((WrappingSub(y1, bmaporgy) & (MapBlockSize - 1)) == 0)
		y1 = WrappingAdd(y1, FRACUNIT); // don't side exactly on a line
	trace.x = x1;
	trace.y = y1;
	trace.dx = WrappingSub(x2, x1);
	trace.dy = WrappingSub(y2, y1);

	x1 = WrappingSub(x1, bmaporgx);
	y1 = WrappingSub(y1, bmaporgy);
	xt1 = P_GetSafeBlockX(x1);
	yt1 = P_GetSafeBlockY(y1);

	x2 = WrappingSub(x2, bmaporgx);
	y2 = WrappingSub(y2, bmaporgy);
	xt2 = P_GetSafeBlockX(x2);
	yt2 = P_GetSafeBlockY(y2);

	// points should never be out of bounds, but check once instead of
	// each block
	if(xt1 < 0 || yt1 < 0 || xt1 >= bmapwidth || yt1 >= bmapheight
		|| xt2 < 0 || yt2 < 0 || xt2 >= bmapwidth || yt2 >= bmapheight)
		return false;

	if(xt2 > xt1)
	{
		mapxstep = 1;
		partial = FRACUNIT - ((x1 >> MapBlockToFrac) & (FRACUNIT - 1));
		ystep = FixedDiv(WrappingSub(y2, y1), WrappingAbs(WrappingSub(x2, x1)));
	}
	else if(xt2 < xt1)
	{
		mapxstep = -1;
		partial = (x1 >> MapBlockToFrac) & (FRACUNIT - 1);
		ystep = FixedDiv(WrappingSub(y2, y1), WrappingAbs(WrappingSub(x2, x1)));
	}
	else
	{
		mapxstep = 0;
		partial = FRACUNIT;
		ystep = 256 * FRACUNIT;
	}
	yintercept = WrappingAdd(y1 >> MapBlockToFrac, FixedMul(partial, ystep));


	if(yt2 > yt1)
	{
		mapystep = 1;
		partial = FRACUNIT - ((y1 >> MapBlockToFrac) & (FRACUNIT - 1));
		xstep = FixedDiv(WrappingSub(x2, x1), WrappingAbs(WrappingSub(y2, y1)));
	}
	else if(yt2 < yt1)
	{
		mapystep = -1;
		partial = (y1 >> MapBlockToFrac) & (FRACUNIT - 1);
		xstep = FixedDiv(WrappingSub(x2, x1), WrappingAbs(WrappingSub(y2, y1)));
	}
	else
	{
		mapystep = 0;
		partial = FRACUNIT;
		xstep = 256 * FRACUNIT;
	}
	xintercept = WrappingAdd(x1 >> MapBlockToFrac, FixedMul(partial, xstep));


	//
	// step through map blocks
	// Count is present to prevent a round off error from skipping the break
	mapx = xt1;
	mapy = yt1;


	for(count = 0; count < 64; count++)
	{
		if(!P_SightBlockLinesIterator(mapx, mapy))
		{
			sightcounts[1]++;
			return false; // early out
		}

		if(mapx == xt2 && mapy == yt2)
			break;

		if((yintercept >> FRACBITS) == mapy)
		{
			yintercept = WrappingAdd(yintercept, ystep);
			mapx += mapxstep;
		}
		else if((xintercept >> FRACBITS) == mapx)
		{
			xintercept = WrappingAdd(xintercept, xstep);
			mapy += mapystep;
		}
	}


	//
	// couldn't early out, so go through the sorted list
	//
	sightcounts[2]++;

	return P_SightTraverseIntercepts();
}



/*
=====================
=
= P_CheckSight
=
= Returns true if a straight line between t1 and t2 is unobstructed
= look from eyes of t1 to any part of t2
=
=====================
*/

static dboolean P_CheckSight_12(mobj_t* t1, mobj_t* t2)
{
	int s1, s2;
	int pnum, bytenum, bitnum;

	//
	// check for trivial rejection
	//
	s1 = (t1->subsector->sector->iSectorID);
	s2 = (t2->subsector->sector->iSectorID);
	pnum = s1 * numsectors + s2;
	bytenum = pnum >> 3;
	bitnum = 1 << (pnum & 7);

	if(rejectmatrix[bytenum] & bitnum)
	{
		sightcounts[0]++;
		return false; // can't possibly be connected
	}

	//
	// check precisely
	//
	sightzstart = t1->z + t1->height - (t1->height >> 2);
	topslope = (t2->z + t2->height) - sightzstart;
	bottomslope = (t2->z) - sightzstart;

	return P_SightPathTraverse(t1->x, t1->y, t2->x, t2->y);
}

//
// P_CheckSight
//
// killough 4/19/98:
// Convert LOS info to struct for reentrancy and efficiency of data locality

typedef struct
{
	fixed_t sightzstart, t2x, t2y; // eye z of looker
	divline_t strace;              // from t1 to t2
	fixed_t topslope, bottomslope; // slopes to top and bottom of target
	fixed_t bbox[4];
	fixed_t maxz, minz; // cph - z optimisations for 2sided lines
} los_t;

static los_t los; // cph - made static

//
// P_DivlineSide
// Returns side 0 (front), 1 (back), or 2 (on).
//
// killough 4/19/98: made static, cleaned up

inline static int P_DivlineSide(fixed_t x, fixed_t y, const divline_t* node)
{
	fixed_t left, right;
	return
		!node->dx
		? x == node->x
		? 2
		: x <= node->x
		? node->dy > 0
		: node->dy < 0
		: !node->dy
		? (compatibility_level < CompLevel::Prboom4 ? x : y) == node->y
		? 2
		: y <= node->y
		? node->dx < 0
		: node->dx > 0
		: (right = (WrappingSub(y, node->y) >> FRACBITS) * (node->dx >> FRACBITS)) <
		(left = (WrappingSub(x, node->x) >> FRACBITS) * (node->dy >> FRACBITS))
		? 0
		: right == left
		? 2
		: 1;
}

inline static int P_DivlineCrossed(fixed_t x1, fixed_t y1, fixed_t x2, fixed_t y2, divline_t* node)
{
	return (P_DivlineSide(x1, y1, node) == P_DivlineSide(x2, y2, node));
}


//
// P_CrossSubsector
// Returns true
//  if strace crosses the given subsector successfully.
//
// killough 4/19/98: made static and cleaned up

static dboolean P_CrossSubsector_Poly(int num)
{
	if(map_format.zdoom && subsectors[num].poly)
	{
		int polyCount;
		seg_t** polySeg;

		polyCount = subsectors[num].poly->numsegs;
		polySeg = subsectors[num].poly->segs;

		while(polyCount--)
		{
			divline_t divl;
			line_t* line;

			line = (*polySeg++)->linedef;
			if(line->validcount == validcount)
				continue;

			// OPTIMIZE: killough 4/20/98: Added quick bounding-box rejection test

			if(line->bbox[std::to_underlying(BoxEdge::Left)] > los.bbox[std::to_underlying(BoxEdge::Right)] ||
				line->bbox[std::to_underlying(BoxEdge::Right)] < los.bbox[std::to_underlying(BoxEdge::Left)] ||
				line->bbox[std::to_underlying(BoxEdge::Bottom)] > los.bbox[std::to_underlying(BoxEdge::Top)] ||
				line->bbox[std::to_underlying(BoxEdge::Top)] < los.bbox[std::to_underlying(BoxEdge::Bottom)])
			{
				line->validcount = validcount;
				continue;
			}

			// line isn't crossed?
			if(P_DivlineCrossed(line->v1->x, line->v1->y, line->v2->x, line->v2->y, &los.strace))
			{
				line->validcount = validcount;
				continue;
			}

			divl.dx = WrappingSub(line->v2->x, divl.x = line->v1->x);
			divl.dy = WrappingSub(line->v2->y, divl.y = line->v1->y);

			// line isn't crossed?
			if(P_DivlineCrossed(los.strace.x, los.strace.y, los.t2x, los.t2y, &divl))
			{
				line->validcount = validcount;
				continue;
			}

			// already checked other side?
			if(line->validcount == validcount)
				continue;

			line->validcount = validcount;

			// stop because it is not two sided anyway
			return false;
		}
	}

	return true;
}

dboolean P_CrossSubsector_PrBoom(int num)
{
	ssline_t* ssline = &sslines[sslines_indexes[num]];
	const ssline_t* ssline_last = &sslines[sslines_indexes[num + 1]];
	fixed_t opentop = 0, openbottom = 0;
	const sector_t *front = nullptr, *back = nullptr;

#ifdef RANGECHECK
	if(num >= numsubsectors)
		Log::Fatal("P_CrossSubsector: ss {} with numss = {}", num, numsubsectors);
#endif

	// check lines
	for(; ssline < ssline_last; ssline++)
	{
		divline_t divl;

		/* OPTIMIZE: killough 4/20/98: Added quick bounding-box rejection test
		* cph - this is causing demo desyncs on original Doom demos.
		*  Who knows why. Exclude test for those.
		*/
		if(ssline->bbox[std::to_underlying(BoxEdge::Left)] > los.bbox[std::to_underlying(BoxEdge::Right)] ||
			ssline->bbox[std::to_underlying(BoxEdge::Right)] < los.bbox[std::to_underlying(BoxEdge::Left)] ||
			ssline->bbox[std::to_underlying(BoxEdge::Bottom)] > los.bbox[std::to_underlying(BoxEdge::Top)] ||
			ssline->bbox[std::to_underlying(BoxEdge::Top)] < los.bbox[std::to_underlying(BoxEdge::Bottom)])
		{
			ssline->linedef->validcount = validcount;
			continue;
		}

		// Forget this line if it doesn't cross the line of sight
		if(P_DivlineCrossed(ssline->x1, ssline->y1, ssline->x2, ssline->y2, &los.strace))
		{
			ssline->linedef->validcount = validcount;
			continue;
		}

		divl.dx = WrappingSub(ssline->x2, divl.x = ssline->x1);
		divl.dy = WrappingSub(ssline->y2, divl.y = ssline->y1);

		// line isn't crossed?
		if(P_DivlineCrossed(los.strace.x, los.strace.y, los.t2x, los.t2y, &divl))
		{
			ssline->linedef->validcount = validcount;
			continue;
		}

		// allready checked other side?
		if(ssline->linedef->validcount == validcount)
			continue;

		ssline->linedef->validcount = validcount;

		// cph - do what we can before forced to check intersection
		if((ssline->linedef->flags & LineFlag::TwoSided) != LineFlag{})
		{
			// crosses a two sided line
			front = ssline->seg->frontsector;
			back = ssline->seg->backsector;

			// no wall to block sight with?
			if(front->floorheight == back->floorheight
				&& front->ceilingheight == back->ceilingheight)
				continue;

			// possible occluder
			// because of ceiling height differences
			opentop = MIN(front->ceilingheight, back->ceilingheight);

			// because of floor height differences
			openbottom = MAX(front->floorheight, back->floorheight);

			// cph - reject if does not intrude in the z-space of the possible LOS
			if((opentop >= los.maxz) && (openbottom <= los.minz))
				continue;
		}

		// cph - if bottom >= top or top < minz or bottom > maxz then it must be
		// solid wrt this LOS
		if((ssline->linedef->flags & LineFlag::TwoSided) == LineFlag{} || (openbottom >= opentop) ||
			(prboom_comp[std::to_underlying(PrboomComp::ForceLxdoomDemoCompatibility)].state ? (opentop <= los.minz) || (openbottom >= los.maxz) : (opentop < los.minz) || (openbottom > los.maxz)))
			return false;

		{
			// crosses a two sided line
			/* cph 2006/07/15 - oops, we missed this in 2.4.0 & .1;
			*  use P_InterceptVector2 for those compat levels only. */
			fixed_t frac = (compatibility_level == CompLevel::Prboom5 || compatibility_level == CompLevel::Prboom6) ? P_InterceptVector2(&los.strace, &divl) : P_InterceptVector(&los.strace, &divl);

			if(front->floorheight != back->floorheight)
			{
				fixed_t slope = FixedDiv(openbottom - los.sightzstart, frac);
				if(slope > los.bottomslope)
					los.bottomslope = slope;
			}

			if(front->ceilingheight != back->ceilingheight)
			{
				fixed_t slope = FixedDiv(opentop - los.sightzstart, frac);
				if(slope < los.topslope)
					los.topslope = slope;
			}

			if(los.topslope <= los.bottomslope)
				return false; // stop
		}
	}
	// passed the subsector ok
	return true;
}

dboolean P_CrossSubsector_Doom(int num)
{
	ssline_t* ssline = &sslines[sslines_indexes[num]];
	const ssline_t* ssline_last = &sslines[sslines_indexes[num + 1]];

#ifdef RANGECHECK
	if(num >= numsubsectors)
		Log::Fatal("P_CrossSubsector: ss {} with numss = {}", num, numsubsectors);
#endif

	for(; ssline < ssline_last; ssline++)
	{
		divline_t divl;
		fixed_t opentop, openbottom;
		const sector_t *front, *back;
		fixed_t frac;

		// line isn't crossed?
		if(P_DivlineCrossed(ssline->x1, ssline->y1, ssline->x2, ssline->y2, &los.strace))
		{
			ssline->linedef->validcount = validcount;
			continue;
		}

		divl.dx = WrappingSub(ssline->x2, divl.x = ssline->x1);
		divl.dy = WrappingSub(ssline->y2, divl.y = ssline->y1);

		// line isn't crossed?
		if(P_DivlineCrossed(los.strace.x, los.strace.y, los.t2x, los.t2y, &divl))
		{
			ssline->linedef->validcount = validcount;
			continue;
		}

		// allready checked other side?
		if(ssline->linedef->validcount == validcount)
			continue;

		ssline->linedef->validcount = validcount;

		// stop because it is not two sided anyway
		if((ssline->linedef->flags & LineFlag::TwoSided) == LineFlag{})
			return false;

		// crosses a two sided line
		front = ssline->seg->frontsector;
		back = ssline->seg->backsector;

		// missed back side on two-sided lines.
		if(!back)
		{
			back = GetSectorAtNullAddress();
		}

		// no wall to block sight with?
		if(front->floorheight == back->floorheight
			&& front->ceilingheight == back->ceilingheight)
			continue;

		// possible occluder
		// because of ceiling height differences
		opentop = MIN(front->ceilingheight, back->ceilingheight);

		// because of floor height differences
		openbottom = MAX(front->floorheight, back->floorheight);

		// quick test for totally closed doors
		if(openbottom >= opentop)
			return false; // stop

		frac = P_InterceptVector2(&los.strace, &divl);

		if(front->floorheight != back->floorheight)
		{
			fixed_t slope = FixedDiv(openbottom - los.sightzstart, frac);
			if(slope > los.bottomslope)
				los.bottomslope = slope;
		}

		if(front->ceilingheight != back->ceilingheight)
		{
			fixed_t slope = FixedDiv(opentop - los.sightzstart, frac);
			if(slope < los.topslope)
				los.topslope = slope;
		}

		if(los.topslope <= los.bottomslope)
			return false; // stop
	}
	// passed the subsector ok
	return true;
}

dboolean P_CrossSubsector_Boom(int num)
{
	ssline_t* ssline = &sslines[sslines_indexes[num]];
	const ssline_t* ssline_last = &sslines[sslines_indexes[num + 1]];

#ifdef RANGECHECK
	if(num >= numsubsectors)
		Log::Fatal("P_CrossSubsector: ss {} with numss = {}", num, numsubsectors);
#endif

	for(; ssline < ssline_last; ssline++)
	{
		divline_t divl;
		fixed_t opentop, openbottom;
		const sector_t *front, *back;
		fixed_t frac;

		// OPTIMIZE: killough 4/20/98: Added quick bounding-box rejection test

		if(ssline->bbox[std::to_underlying(BoxEdge::Left)] > los.bbox[std::to_underlying(BoxEdge::Right)] ||
			ssline->bbox[std::to_underlying(BoxEdge::Right)] < los.bbox[std::to_underlying(BoxEdge::Left)] ||
			ssline->bbox[std::to_underlying(BoxEdge::Bottom)] > los.bbox[std::to_underlying(BoxEdge::Top)] ||
			ssline->bbox[std::to_underlying(BoxEdge::Top)] < los.bbox[std::to_underlying(BoxEdge::Bottom)])
		{
			ssline->linedef->validcount = validcount;
			continue;
		}

		// line isn't crossed?
		if(P_DivlineCrossed(ssline->x1, ssline->y1, ssline->x2, ssline->y2, &los.strace))
		{
			ssline->linedef->validcount = validcount;
			continue;
		}

		divl.dx = WrappingSub(ssline->x2, divl.x = ssline->x1);
		divl.dy = WrappingSub(ssline->y2, divl.y = ssline->y1);

		// line isn't crossed?
		if(P_DivlineCrossed(los.strace.x, los.strace.y, los.t2x, los.t2y, &divl))
		{
			ssline->linedef->validcount = validcount;
			continue;
		}

		// allready checked other side?
		if(ssline->linedef->validcount == validcount)
			continue;

		ssline->linedef->validcount = validcount;

		// stop because it is not two sided anyway
		if((ssline->linedef->flags & LineFlag::TwoSided) == LineFlag{} ||
			(ssline->linedef->flags & (LineFlag::BlockEverything | LineFlag::BlockSight)) != LineFlag{})
			return false;

		// crosses a two sided line
		front = ssline->seg->frontsector;
		back = ssline->seg->backsector;

		// no wall to block sight with?
		if(front->floorheight == back->floorheight
			&& front->ceilingheight == back->ceilingheight)
			continue;

		// possible occluder
		// because of ceiling height differences
		opentop = MIN(front->ceilingheight, back->ceilingheight);

		// because of floor height differences
		openbottom = MAX(front->floorheight, back->floorheight);

		// quick test for totally closed doors
		if(openbottom >= opentop)
			return false; // stop

		frac = P_InterceptVector2(&los.strace, &divl);

		if(front->floorheight != back->floorheight)
		{
			fixed_t slope = FixedDiv(openbottom - los.sightzstart, frac);
			if(slope > los.bottomslope)
				los.bottomslope = slope;
		}

		if(front->ceilingheight != back->ceilingheight)
		{
			fixed_t slope = FixedDiv(opentop - los.sightzstart, frac);
			if(slope < los.topslope)
				los.topslope = slope;
		}

		if(los.topslope <= los.bottomslope)
			return false; // stop
	}

	if(!P_CrossSubsector_Poly(num))
		return false;

	// passed the subsector ok
	return true;
}

//
// P_CrossBSPNode
// Returns true
//  if strace crosses the given node successfully.
//
// killough 4/20/98: rewritten to remove tail recursion, clean up, and optimize
// cph - Made to use R_PointOnSide instead of P_DivlineSide, since the latter
//  could return 2 which was ambigous, and the former is
//  better optimised; also removes two casts :-)

static dboolean P_CrossBSPNode_LxDoom(int bspnum)
{
	while(!(bspnum & NodeSubsectorFlag))
	{
		const node_t* bsp = nodes + bspnum;
		int side, side2;
		side = R_PointOnSide(los.strace.x, los.strace.y, bsp);
		side2 = R_PointOnSide(los.t2x, los.t2y, bsp);
		if(side == side2)
			bspnum = bsp->children[side]; // doesn't touch the other side
		else                              // the partition plane is crossed here
			if(!P_CrossBSPNode_LxDoom(bsp->children[side]))
				return 0; // cross the starting side
			else
				bspnum = bsp->children[side ^ 1]; // cross the ending side
	}
	return P_CrossSubsector(bspnum == -1 ? 0 : bspnum & ~NodeSubsectorFlag);
}

static dboolean P_CrossBSPNode_PrBoom(int bspnum)
{
	while(!(bspnum & NodeSubsectorFlag))
	{
		const node_t* bsp = nodes + bspnum;
		int side, side2;
		side = P_DivlineSide(los.strace.x, los.strace.y, (const divline_t*)bsp) & 1;
		side2 = P_DivlineSide(los.t2x, los.t2y, (const divline_t*)bsp);
		if(side == side2)
			bspnum = bsp->children[side]; // doesn't touch the other side
		else                              // the partition plane is crossed here
			if(!P_CrossBSPNode_PrBoom(bsp->children[side]))
				return 0; // cross the starting side
			else
				bspnum = bsp->children[side ^ 1]; // cross the ending side
	}
	return P_CrossSubsector(bspnum == -1 ? 0 : bspnum & ~NodeSubsectorFlag);
}

/* proff - Moved the compatibility check outside the functions
 * this gives a slight speedup
 */
static dboolean P_CrossBSPNode(int bspnum)
{
	/* cph - LxDoom used some R_* funcs here */
	if(compatibility_level == CompLevel::Lxdoom1 || prboom_comp[std::to_underlying(PrboomComp::ForceLxdoomDemoCompatibility)].state)
		return P_CrossBSPNode_LxDoom(bspnum);
	else
		return P_CrossBSPNode_PrBoom(bspnum);
}

//
// P_CheckSight
// Returns true
//  if a straight line between t1 and t2 is unobstructed.
// Uses REJECT.
//
// killough 4/20/98: cleaned up, made to use new LOS struct

dboolean P_CheckSight(mobj_t* t1, mobj_t* t2)
{
	const sector_t *s1, *s2;
	int pnum;

	if(compatibility_level == CompLevel::Doom12)
	{
		return P_CheckSight_12(t1, t2);
	}

	s1 = t1->subsector->sector;
	s2 = t2->subsector->sector;
	pnum = (s1->iSectorID) * numsectors + (s2->iSectorID);

	// First check for trivial rejection.
	// Determine subsector entries in REJECT table.
	//
	// Check in REJECT table.

	if(rejectmatrix[pnum >> 3] & (1 << (pnum & 7))) // can't possibly be connected
		return false;

	// killough 4/19/98: make fake floors and ceilings block monster view

	if((s1->heightsec != -1 &&
			((t1->z + t1->height <= sectors[s1->heightsec].floorheight &&
					t2->z >= sectors[s1->heightsec].floorheight) ||
				(t1->z >= sectors[s1->heightsec].ceilingheight &&
					t2->z + t1->height <= sectors[s1->heightsec].ceilingheight)))
		||
		(s2->heightsec != -1 &&
			((t2->z + t2->height <= sectors[s2->heightsec].floorheight &&
					t1->z >= sectors[s2->heightsec].floorheight) ||
				(t2->z >= sectors[s2->heightsec].ceilingheight &&
					t1->z + t2->height <= sectors[s2->heightsec].ceilingheight))))
		return false;

	/* killough 11/98: shortcut for melee situations
	* same subsector? obviously visible
	* cph - compatibility optioned for demo sync, cf HR06-UV.LMP */
	if((t1->subsector == t2->subsector) &&
		(compatibility_level >= CompLevel::Mbf))
		return true;

	// An unobstructed LOS is possible.
	// Now look from eyes of t1 to any part of t2.

	validcount++;

	los.topslope = (los.bottomslope = t2->z - (los.sightzstart =
		t1->z + t1->height -
		(t1->height >> 2))) + t2->height;
	los.strace.dx = WrappingSub(los.t2x = t2->x, los.strace.x = t1->x);
	los.strace.dy = WrappingSub(los.t2y = t2->y, los.strace.y = t1->y);

	if(t1->x > t2->x)
		los.bbox[std::to_underlying(BoxEdge::Right)] = t1->x, los.bbox[std::to_underlying(BoxEdge::Left)] = t2->x;
	else
		los.bbox[std::to_underlying(BoxEdge::Right)] = t2->x, los.bbox[std::to_underlying(BoxEdge::Left)] = t1->x;

	if(t1->y > t2->y)
		los.bbox[std::to_underlying(BoxEdge::Top)] = t1->y, los.bbox[std::to_underlying(BoxEdge::Bottom)] = t2->y;
	else
		los.bbox[std::to_underlying(BoxEdge::Top)] = t2->y, los.bbox[std::to_underlying(BoxEdge::Bottom)] = t1->y;

	/* cph - calculate min and max z of the potential line of sight
	* For old demos, we disable this optimisation by setting them to
	* the extremes */
	if(compatibility_level == CompLevel::Lxdoom1 || prboom_comp[std::to_underlying(PrboomComp::ForceLxdoomDemoCompatibility)].state)
	{
		if(los.sightzstart < t2->z)
		{
			los.maxz = t2->z + t2->height;
			los.minz = los.sightzstart;
		}
		else if(los.sightzstart > t2->z + t2->height)
		{
			los.maxz = los.sightzstart;
			los.minz = t2->z;
		}
		else
		{
			los.maxz = t2->z + t2->height;
			los.minz = t2->z;
		}
	}
	else
	{
		los.maxz = INT_MAX;
		los.minz = INT_MIN;
	}

	// the head node is the last node output
	return P_CrossBSPNode(numnodes - 1);
}

//
// P_CheckFov
// Returns true if t2 is within t1's field of view.
// Not directly related to P_CheckSight, but often
// used in tandem.
//
// Adapted from Eternity, so big thanks to Quasar
//
dboolean P_CheckFov(mobj_t* t1, mobj_t* t2, angle_t fov)
{
	angle_t angle, minang, maxang;

	angle = R_PointToAngle2(t1->x, t1->y, t2->x, t2->y);
	minang = t1->angle - fov / 2;
	maxang = t1->angle + fov / 2;

	return ((minang > maxang)
		? angle >= minang || angle <= maxang
		: angle >= minang && angle <= maxang);
}

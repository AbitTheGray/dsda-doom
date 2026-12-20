// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *  General plane mover and floor mover action routines
 *  Floor motion, pure changer types, raising stairs. donuts, elevators
 */

#include <utility>

#include "doomstat.hpp"
#include "r_main.hpp"
#include "p_map.hpp"
#include "p_spec.hpp"
#include "p_tick.hpp"
#include "s_sound.hpp"
#include "sounds.hpp"
#include "lprintf.hpp"
#include "g_overflow.hpp"
#include "e6y.hpp"//e6y
#include "p_mobj.hpp"

#include "dsda/id_list.hpp"
#include "dsda/map_format.hpp"

#include "hexen/p_acs.hpp"
#include "hexen/sn_sonix.hpp"

///////////////////////////////////////////////////////////////////////
//
// Floor motion and Elevator action routines
//
///////////////////////////////////////////////////////////////////////

//
// T_MoveFloorPlane()
//
// Move a floor plane and check for crushing. Called
// every tick by all actions that move floors.
//
// Passed the sector to move a plane in, the speed to move it at,
// the dest height it is to achieve, whether it crushes obstacles,
// and the direction up or down to move.
//
// Returns a result_e:
//  ok - plane moved normally, has not achieved destination yet
//  pastdest - plane moved normally and is now at destination height
//  crushed - plane encountered an obstacle, is holding until removed
//
MoveResult T_MoveFloorPlane
(sector_t* sector,
	fixed_t speed,
	fixed_t dest,
	int crush,
	int direction,
	dboolean hexencrush)
{
	dboolean flag;
	fixed_t lastpos;
	fixed_t destheight; //jff 02/04/98 used to keep floors from moving thru each other

	if(V_IsOpenGLMode())
	{
		gld_UpdateSplitData(sector);
	}

	switch(direction)
	{
		case -1:
			// Moving a floor down
			if(sector->floorheight - speed < dest)
			{
				lastpos = sector->floorheight;
				sector->floorheight = dest;
				flag = P_CheckSector(sector, crush); //jff 3/19/98 use faster chk
				if(flag == true)
				{
					sector->floorheight = lastpos;
					P_CheckSector(sector, crush); //jff 3/19/98 use faster chk
				}
				return MoveResult::PastDest;
			}
			else
			{
				lastpos = sector->floorheight;
				sector->floorheight -= speed;
				flag = P_CheckSector(sector, crush); //jff 3/19/98 use faster chk
				/* cph - make more compatible with original Doom, by
				*  reintroducing this code. This means floors can't lower
				*  if objects are stuck in the ceiling */
				if((flag == true) && comp[std::to_underlying(CompOption::Floors)])
				{
					sector->floorheight = lastpos;
					P_ChangeSector(sector, crush);
					return MoveResult::Crushed;
				}
			}
			break;

		case 1:
			// Moving a floor up
			// jff 02/04/98 keep floor from moving thru ceilings
			// jff 2/22/98 weaken check to demo_compatibility
			destheight = (comp[std::to_underlying(CompOption::Floors)] || dest < sector->ceilingheight) ? dest : sector->ceilingheight;
			if(sector->floorheight + speed > destheight)
			{
				lastpos = sector->floorheight;
				sector->floorheight = destheight;
				flag = P_CheckSector(sector, crush); //jff 3/19/98 use faster chk
				if(flag == true)
				{
					sector->floorheight = lastpos;
					P_CheckSector(sector, crush); //jff 3/19/98 use faster chk
				}
				return MoveResult::PastDest;
			}
			else
			{
				// crushing is possible
				lastpos = sector->floorheight;
				sector->floorheight += speed;
				flag = P_CheckSector(sector, crush); //jff 3/19/98 use faster chk
				if(flag == true)
				{
					/* jff 1/25/98 fix floor crusher */
					if(!hexencrush && comp[std::to_underlying(CompOption::Floors)])
					{
						//e6y: warning about potential desynch
						if(crush == StairsUninitializedCrushFieldValue)
						{
							Log::Warn("T_MoveFloorPlane: Stairs which can potentially crush may lead to desynch in compatibility mode.\n");
							Log::Warn(" gametic: {}, sector: {}, complevel: {}\n", gametic, sector->iSectorID, std::to_underlying(compatibility_level));
						}

						if(crush >= 0)
							return MoveResult::Crushed;
					}
					sector->floorheight = lastpos;
					P_CheckSector(sector, crush); //jff 3/19/98 use faster chk
					return MoveResult::Crushed;
				}
			}
			break;
	}

	return MoveResult::Ok;
}

//
// T_MoveFloor()
//
// Move a floor to it's destination (up or down).
// Called once per tick for each moving floor.
//
// Passed a floormove_t structure that contains all pertinent info about the
// move. See P_SPEC.H for fields.
// No return.
//
// jff 02/08/98 all cases with labels beginning with gen added to support
// generalized line type behaviors.

void T_MoveCompatibleFloor(floormove_t* floor)
{
	MoveResult res;

	// [RH] Handle resetting stairs
	if(floor->type == FloorKind::FloorBuildStair || floor->type == FloorKind::FloorWaitStair)
	{
		if(floor->resetDelayCount)
		{
			floor->resetDelayCount--;
			if(!floor->resetDelayCount)
			{
				floor->floordestheight = floor->resetHeight;
				floor->direction = -floor->direction;
				floor->type = FloorKind::FloorResetStair;
				floor->delayCount = 0;
			}
		}
		if(floor->delayCount)
		{
			floor->delayCount--;
			return;
		}

		if(floor->type == FloorKind::FloorWaitStair)
			return;
	}

	res = T_MoveFloorPlane
	(
		floor->sector,
		floor->speed,
		floor->floordestheight,
		floor->crush,
		floor->direction,
		floor->hexencrush
	);

	if(floor->delayTotal && floor->type == FloorKind::FloorBuildStair)
	{
		if(
			(floor->direction == 1 && floor->sector->floorheight >= floor->stairsDelayHeight) ||
			(floor->direction == -1 && floor->sector->floorheight <= floor->stairsDelayHeight)
		)
		{
			floor->delayCount = floor->delayTotal;
			floor->stairsDelayHeight += floor->stairsDelayHeightDelta;
		}
	}

	if(!(leveltime & 7)) // make the floormove sound
		S_LoopSectorSound(floor->sector, g_sfx_stnmov, 8);

	if(res == MoveResult::PastDest) // if destination height is reached
	{
		if(heretic && floor->type == FloorKind::BuildStair)
		{
			S_StartSectorSound(floor->sector, SfxId::HereticPstop);
		}

		if(floor->type == FloorKind::FloorBuildStair)
			floor->type = FloorKind::FloorWaitStair;

		if(floor->type != FloorKind::FloorWaitStair || !floor->resetDelayCount)
		{
			if(floor->direction == 1) // going up
			{
				switch(floor->type) // handle texture/type changes
				{
					case FloorKind::DonutRaise:
					case FloorKind::GenFloorChgT:
					case FloorKind::GenFloorChg0:
						P_TransferSpecial(floor->sector, &floor->newspecial);
					//fall thru
					case FloorKind::GenFloorChg:
						floor->sector->floorpic = floor->texture;
						break;
					default:
						break;
				}
			}
			else if(floor->direction == -1) // going down
			{
				switch(floor->type) // handle texture/type changes
				{
					case FloorKind::FloorLowerAndChange:
					case FloorKind::LowerAndChange:
					case FloorKind::GenFloorChgT:
					case FloorKind::GenFloorChg0:
						P_TransferSpecial(floor->sector, &floor->newspecial);
					//fall thru
					case FloorKind::GenFloorChg:
						floor->sector->floorpic = floor->texture;
						break;
					default:
						break;
				}
			}

			floor->sector->floordata = nullptr;  //jff 2/22/98
			P_RemoveThinker(&floor->thinker); //remove this floor from list of movers

			//jff 2/26/98 implement stair retrigger lockout while still building
			// note this only applies to the retriggerable generalized stairs

			if(floor->sector->stairlock == -2) // if this sector is stairlocked
			{
				sector_t* sec = floor->sector;
				sec->stairlock = -1; // thinker done, promote lock to -1

				while(sec->prevsec != -1 && sectors[sec->prevsec].stairlock != -2)
					sec = &sectors[sec->prevsec]; // search for a non-done thinker
				if(sec->prevsec == -1)            // if all thinkers previous are done
				{
					sec = floor->sector; // search forward
					while(sec->nextsec != -1 && sectors[sec->nextsec].stairlock != -2)
						sec = &sectors[sec->nextsec];
					if(sec->nextsec == -1) // if all thinkers ahead are done too
					{
						while(sec->prevsec != -1) // clear all locks
						{
							sec->stairlock = 0;
							sec = &sectors[sec->prevsec];
						}
						sec->stairlock = 0;
					}
				}
			}

			// Moving floors (but not plats) in versions <= v1.2 did not
			// make floor stop sound
			if(compatibility_level > CompLevel::Doom12)
				S_StartSectorSound(floor->sector, SfxId::Pstop);
		}
	}
}

void T_MoveHexenFloor(floormove_t* floor)
{
	MoveResult res;

	if(floor->resetDelayCount)
	{
		floor->resetDelayCount--;
		if(!floor->resetDelayCount)
		{
			floor->floordestheight = floor->resetHeight;
			floor->direction = -floor->direction;
			floor->resetDelay = 0;
			floor->delayCount = 0;
			floor->delayTotal = 0;
		}
	}
	if(floor->delayCount)
	{
		floor->delayCount--;
		if(!floor->delayCount && floor->textureChange)
		{
			floor->sector->floorpic += floor->textureChange;
		}
		return;
	}

	res = T_MoveFloorPlane(floor->sector, floor->speed,
		floor->floordestheight, floor->crush,
		floor->direction, true);

	if(floor->type == FloorKind::FlevRaisebuildstep)
	{
		if((floor->direction == 1 && floor->sector->floorheight >=
			floor->stairsDelayHeight) || (floor->direction == -1 &&
			floor->sector->floorheight <=
			floor->stairsDelayHeight))
		{
			floor->delayCount = floor->delayTotal;
			floor->stairsDelayHeight += floor->stairsDelayHeightDelta;
		}
	}
	if(res == MoveResult::PastDest)
	{
		SN_StopSequence((mobj_t*)&floor->sector->soundorg);
		if(floor->delayTotal)
		{
			floor->delayTotal = 0;
		}
		if(floor->resetDelay)
		{
			return;
		}
		// [AR] Hexen clears both floor and ceiling
		floor->sector->floordata = nullptr;
		floor->sector->ceilingdata = nullptr;
		if(floor->textureChange)
		{
			floor->sector->floorpic -= floor->textureChange;
		}
		P_TagFinished(floor->sector->tag);
		P_RemoveThinker(&floor->thinker);
	}
}

void T_MoveFloor(floormove_t* floor)
{
	map_format.t_move_floor(floor);
}

//
// T_MoveElevator()
//
// Move an elevator to it's destination (up or down)
// Called once per tick for each moving floor.
//
// Passed an elevator_t structure that contains all pertinent info about the
// move. See P_SPEC.H for fields.
// No return.
//
// jff 02/22/98 added to support parallel floor/ceiling motion
//
void T_MoveElevator(elevator_t* elevator)
{
	MoveResult res;

	if(elevator->direction < 0) // moving down
	{
		res = T_MoveCeilingPlane //jff 4/7/98 reverse order of ceiling/floor
		(
			elevator->sector,
			elevator->speed,
			elevator->ceilingdestheight,
			NoCrush,
			elevator->direction,
			false
		);
		if(res == MoveResult::Ok || res == MoveResult::PastDest) // jff 4/7/98 don't move ceil if blocked
			T_MoveFloorPlane
			(
				elevator->sector,
				elevator->speed,
				elevator->floordestheight,
				NoCrush,
				elevator->direction,
				false
			);
	}
	else // up
	{
		res = T_MoveFloorPlane //jff 4/7/98 reverse order of ceiling/floor
		(
			elevator->sector,
			elevator->speed,
			elevator->floordestheight,
			NoCrush,
			elevator->direction,
			false
		);
		if(res == MoveResult::Ok || res == MoveResult::PastDest) // jff 4/7/98 don't move floor if blocked
			T_MoveCeilingPlane
			(
				elevator->sector,
				elevator->speed,
				elevator->ceilingdestheight,
				NoCrush,
				elevator->direction,
				false
			);
	}

	// make floor move sound
	if(!(leveltime & 7))
		S_LoopSectorSound(elevator->sector, SfxId::Stnmov, 8);

	if(res == MoveResult::PastDest) // if destination height acheived
	{
		elevator->sector->floordata = nullptr;   //jff 2/22/98
		elevator->sector->ceilingdata = nullptr; //jff 2/22/98
		P_RemoveThinker(&elevator->thinker);  // remove elevator from actives

		// make floor stop sound
		S_StartSectorSound(elevator->sector, SfxId::Pstop);
	}
}

///////////////////////////////////////////////////////////////////////
//
// Floor motion linedef handlers
//
///////////////////////////////////////////////////////////////////////

//
// EV_DoFloor()
//
// Handle regular and extended floor types
//
// Passed the line that activated the floor and the type of floor motion
// Returns true if a thinker was created.
//
int EV_DoFloor
(line_t* line,
	FloorKind floortype)
{
	const int* id_p;
	int rtn;
	int i;
	sector_t* sec;
	floormove_t* floor;

	rtn = 0;

	// move all floors with the same tag as the linedef
	FIND_SECTORS(id_p, line->special_args[0])
	{
		sec = &sectors[*id_p];

		// Don't start a second thinker on the same floor
		if(P_FloorActive(sec)) //jff 2/23/98
			continue;

		// new floor thinker
		rtn = 1;
		floor = static_cast<floormove_t*>(Z_MallocLevel(sizeof(*floor)));
		memset(floor, 0, sizeof(*floor));
		P_AddThinker(&floor->thinker);
		sec->floordata = floor; //jff 2/22/98
		floor->thinker.function = reinterpret_cast<think_t>(T_MoveFloor);
		floor->type = floortype;
		floor->crush = NoCrush;

		// setup the thinker according to the linedef type
		switch(floortype)
		{
			case FloorKind::LowerFloor:
				floor->direction = -1;
				floor->sector = sec;
				floor->speed = FloorSpeed;
				floor->floordestheight = P_FindHighestFloorSurrounding(sec);
				break;

			//jff 02/03/30 support lowering floor by 24 absolute
			case FloorKind::LowerFloor24:
				floor->direction = -1;
				floor->sector = sec;
				floor->speed = FloorSpeed;
				floor->floordestheight = floor->sector->floorheight + 24 * FRACUNIT;
				break;

			//jff 02/03/30 support lowering floor by 32 absolute (fast)
			case FloorKind::LowerFloor32Turbo:
				floor->direction = -1;
				floor->sector = sec;
				floor->speed = FloorSpeed * 4;
				floor->floordestheight = floor->sector->floorheight + 32 * FRACUNIT;
				break;

			case FloorKind::LowerFloorToLowest:
				floor->direction = -1;
				floor->sector = sec;
				floor->speed = FloorSpeed;
				floor->floordestheight = P_FindLowestFloorSurrounding(sec);
				break;

			//jff 02/03/30 support lowering floor to next lowest floor
			case FloorKind::LowerFloorToNearest:
				floor->direction = -1;
				floor->sector = sec;
				floor->speed = FloorSpeed;
				floor->floordestheight =
					P_FindNextLowestFloor(sec, floor->sector->floorheight);
				break;

			case FloorKind::TurboLower:
				floor->direction = -1;
				floor->sector = sec;
				floor->speed = FloorSpeed * 4;
				floor->floordestheight = P_FindHighestFloorSurrounding(sec);
				if(compatibility_level == CompLevel::Doom12 ||
					floor->floordestheight != sec->floorheight)
					floor->floordestheight += 8 * FRACUNIT;
				break;

			case FloorKind::RaiseFloorCrush:
				floor->crush = DoomCrush;
			// fallthrough
			case FloorKind::RaiseFloor:
				floor->direction = 1;
				floor->sector = sec;
				floor->speed = FloorSpeed;
				floor->floordestheight = P_FindLowestCeilingSurrounding(sec);
				if(floor->floordestheight > sec->ceilingheight)
					floor->floordestheight = sec->ceilingheight;
				floor->floordestheight -= (8 * FRACUNIT) * (floortype == FloorKind::RaiseFloorCrush);
				break;

			case FloorKind::RaiseFloorTurbo:
				floor->direction = 1;
				floor->sector = sec;
				floor->speed = FloorSpeed * 4;
				floor->floordestheight = P_FindNextHighestFloor(sec, sec->floorheight);
				break;

			case FloorKind::RaiseFloorToNearest:
				floor->direction = 1;
				floor->sector = sec;
				floor->speed = FloorSpeed;
				floor->floordestheight = P_FindNextHighestFloor(sec, sec->floorheight);
				break;

			case FloorKind::RaiseFloor24:
				floor->direction = 1;
				floor->sector = sec;
				floor->speed = FloorSpeed;
				floor->floordestheight = floor->sector->floorheight + 24 * FRACUNIT;
				break;

			// jff 2/03/30 support straight raise by 32 (fast)
			case FloorKind::RaiseFloor32Turbo:
				floor->direction = 1;
				floor->sector = sec;
				floor->speed = FloorSpeed * 4;
				floor->floordestheight = floor->sector->floorheight + 32 * FRACUNIT;
				break;

			case FloorKind::RaiseFloor512:
				floor->direction = 1;
				floor->sector = sec;
				floor->speed = FloorSpeed;
				floor->floordestheight = floor->sector->floorheight + 512 * FRACUNIT;
				break;

			case FloorKind::RaiseFloor24AndChange:
				floor->direction = 1;
				floor->sector = sec;
				floor->speed = FloorSpeed;
				floor->floordestheight = floor->sector->floorheight + 24 * FRACUNIT;
				sec->floorpic = line->frontsector->floorpic;
				P_CopySectorSpecial(sec, line->frontsector);
				break;

			case FloorKind::RaiseToTexture:
			{
				int minsize = INT_MAX;
				side_t* side;

				/* jff 3/13/98 no ovf */
				if(!comp[std::to_underlying(CompOption::Model)]) minsize = 32000 << FRACBITS;
				floor->direction = 1;
				floor->sector = sec;
				floor->speed = FloorSpeed;
				for(i = 0; i < sec->linecount; i++)
				{
					if(twoSided(*id_p, i))
					{
						side = getSide(*id_p, i, 0);
						// jff 8/14/98 don't scan texture 0, its not real
						if(side->bottomtexture > 0 ||
							(comp[std::to_underlying(CompOption::Model)] && !side->bottomtexture))
							if(textureheight[side->bottomtexture] < minsize)
								minsize = textureheight[side->bottomtexture];
						side = getSide(*id_p, i, 1);
						// jff 8/14/98 don't scan texture 0, its not real
						if(side->bottomtexture > 0 ||
							(comp[std::to_underlying(CompOption::Model)] && !side->bottomtexture))
							if(textureheight[side->bottomtexture] < minsize)
								minsize = textureheight[side->bottomtexture];
					}
				}
				if(comp[std::to_underlying(CompOption::Model)])
					floor->floordestheight = floor->sector->floorheight + minsize;
				else
				{
					floor->floordestheight =
						(floor->sector->floorheight >> FRACBITS) + (minsize >> FRACBITS);
					if(floor->floordestheight > 32000)
						floor->floordestheight = 32000;  //jff 3/13/98 do not
					floor->floordestheight <<= FRACBITS; // allow height overflow
				}
			}
			break;

			case FloorKind::LowerAndChange:
				floor->direction = -1;
				floor->sector = sec;
				floor->speed = FloorSpeed;
				floor->floordestheight = P_FindLowestFloorSurrounding(sec);
				floor->texture = sec->floorpic;

				// jff 1/24/98 make sure floor->newspecial gets initialized
				// in case no surrounding sector is at floordestheight
				// --> should not affect compatibility <--
				P_CopyTransferSpecial(&floor->newspecial, sec);

				//jff 5/23/98 use model subroutine to unify fixes and handling
				sec = P_FindModelFloorSector(floor->floordestheight, sec->iSectorID);
				if(sec)
				{
					floor->texture = sec->floorpic;
					P_CopyTransferSpecial(&floor->newspecial, sec);
				}
				break;
			default:
				break;
		}
	}
	return rtn;
}

//
// EV_DoChange()
//
// Handle pure change types. These change floor texture and sector type
// by trigger or numeric model without moving the floor.
//
// The linedef causing the change and the type of change is passed
// Returns true if any sector changes
//
// jff 3/15/98 added to better support generalized sector types
//
int EV_DoChange
(line_t* line,
	ChangeKind changetype,
	int tag)
{
	const int* id_p;
	int rtn;
	sector_t* sec;
	sector_t* secm;

	rtn = 0;
	// change all sectors with the same tag as the linedef
	FIND_SECTORS(id_p, tag)
	{
		sec = &sectors[*id_p];

		rtn = 1;

		// handle trigger or numeric change type
		switch(changetype)
		{
			case ChangeKind::TriggerOnly:
				if(line)
				{
					sec->floorpic = line->frontsector->floorpic;
					P_CopySectorSpecial(sec, line->frontsector);
				}
				break;
			case ChangeKind::NumericOnly:
				secm = P_FindModelFloorSector(sec->floorheight, *id_p);
				if(secm) // if no model, no change
				{
					sec->floorpic = secm->floorpic;
					P_CopySectorSpecial(sec, secm);
				}
				break;
			default:
				break;
		}
	}
	return rtn;
}

/*
 * EV_BuildStairs()
 *
 * Handles staircase building. A sequence of sectors chosen by algorithm
 * rise at a speed indicated to a height that increases by the stepsize
 * each step.
 *
 * Passed the linedef triggering the stairs and the type of stair rise
 * Returns true if any thinkers are created
 *
 * cph 2001/09/21 - compatibility nightmares again
 * There are three different ways this function has, during its history, stepped
 * through all the stairs to be triggered by the single switch
 * - original Doom used a linear search, but failed to preserve
 * the index of the previous sector found, so instead it would restart its
 * linear search from the last sector of the previous staircase
 * - cl11-13 with comp_stairs failed to emulate this with its chained hash search.
 * It started following the hash chain from the last sector of the previous
 * staircase, which would (probably) have the wrong tag, so it missed further stairs
 * - Boom fixed the bug, cl11-13 without comp_stairs works right, and cl14+ works right
 */

int EV_BuildStairs
(line_t* line,
	StairType type)
{
	/* cph 2001/09/22 - cleaned up this function to save my sanity. A separate
	* outer loop index makes the logic much cleared, and local variables moved
	* into the inner blocks helps too */
	const int* id_p;
	int rtn = 0;

	//e6y
	int oldsecnum;
	sector_t* sec;

	// start a stair at each sector tagged the same as the linedef
	FIND_SECTORS(id_p, line->special_args[0])
	{
		//e6y sector_t*
		sec = &sectors[*id_p];

		oldsecnum = *id_p;

		// don't start a stair if the first step's floor is already moving
		if(!P_FloorActive(sec))
		{
			//jff 2/22/98
			floormove_t* floor;
			int texture, height;
			fixed_t stairsize;
			fixed_t speed;
			int crush;
			int ok;

			// create new floor thinker for first step
			rtn = 1;
			floor = static_cast<floormove_t*>(Z_MallocLevel(sizeof(*floor)));
			memset(floor, 0, sizeof(*floor));
			P_AddThinker(&floor->thinker);
			sec->floordata = floor;
			floor->thinker.function = reinterpret_cast<think_t>(T_MoveFloor);
			floor->direction = 1;
			floor->sector = sec;
			floor->type = FloorKind::BuildStair; //jff 3/31/98 do not leave uninited
			floor->crush = NoCrush;
			crush = floor->crush;

			// set up the speed and stepsize according to the stairs type
			switch(type)
			{
				default: // killough -- prevent compiler warning
				case StairType::Build8:
					speed = FloorSpeed / 4;
					stairsize = 8 * FRACUNIT;
					if(!demo_compatibility)
						crush = NoCrush; //jff 2/27/98 fix uninitialized crush field
					// e6y
					// Uninitialized crush field will not be equal to 0 or 1 (true)
					// with high probability. So, initialize it with any other value
					// There is no more desync on icarus.wad/ic29uv.lmp
					// http://competn.doom2.net/pub/sda/i-o/icuvlmps.zip
					// http://www.doomworld.com/idgames/index.php?id=5191
					else
					{
						if(!prboom_comp[std::to_underlying(PrboomComp::UninitializeCrushFieldForStairs)].state)
							crush = StairsUninitializedCrushFieldValue;
					}

					break;
				case StairType::Turbo16:
					speed = FloorSpeed * 4;
					stairsize = 16 * FRACUNIT;
					if(!demo_compatibility)
						crush = DoomCrush; //jff 2/27/98 fix uninitialized crush field
					// e6y
					// Uninitialized crush field will not be equal to 0 or 1 (true)
					// with high probability. So, initialize it with any other value
					else
					{
						if(!prboom_comp[std::to_underlying(PrboomComp::UninitializeCrushFieldForStairs)].state)
							crush = StairsUninitializedCrushFieldValue;
					}

					break;
				case StairType::HereticBuild8:
					speed = FloorSpeed;
					stairsize = 8 * FRACUNIT;
					crush = StairsUninitializedCrushFieldValue; // heretic_note: I guess

					break;
				case StairType::HereticTurbo16:
					speed = FloorSpeed;
					stairsize = 16 * FRACUNIT;
					crush = StairsUninitializedCrushFieldValue; // heretic_note: I guess

					break;
			}
			floor->speed = speed;
			floor->crush = crush;
			height = sec->floorheight + stairsize;
			floor->floordestheight = height;

			texture = sec->floorpic;

			// Find next sector to raise
			//   1. Find 2-sided line with same sector side[0] (lowest numbered)
			//   2. Other side is the next sector to raise
			//   3. Unless already moving, or different texture, then stop building
			do
			{
				int i;
				ok = 0;

				for(i = 0; i < sec->linecount; i++)
				{
					sector_t* tsec = (sec->lines[i])->frontsector;
					int newsecnum;
					if(((sec->lines[i])->flags & LineFlag::TwoSided) == LineFlag{})
						continue;

					newsecnum = tsec->iSectorID;

					if(oldsecnum != newsecnum)
						continue;

					tsec = (sec->lines[i])->backsector;
					if(!tsec) continue; //jff 5/7/98 if no backside, continue
					newsecnum = tsec->iSectorID;

					// if sector's floor is different texture, look for another
					if(tsec->floorpic != texture)
						continue;

					/* jff 6/19/98 prevent double stepsize
					* killough 10/98: intentionally left this way [MBF comment]
					* cph 2001/02/06: stair bug fix should be controlled by comp_stairs,
					*  except if we're emulating MBF which perversly reverted the fix
					*/
					if(comp[std::to_underlying(CompOption::Stairs)] || (compatibility_level == CompLevel::Mbf))
						height += stairsize; // jff 6/28/98 change demo compatibility

					// if sector's floor already moving, look for another
					if(P_FloorActive(tsec)) //jff 2/22/98
						continue;

					/* cph - see comment above - do this iff we didn't do so above */
					if(!comp[std::to_underlying(CompOption::Stairs)] && (compatibility_level != CompLevel::Mbf))
						height += stairsize;

					sec = tsec;
					oldsecnum = newsecnum;

					// create and initialize a thinker for the next step
					floor = static_cast<floormove_t*>(Z_MallocLevel(sizeof(*floor)));
					memset(floor, 0, sizeof(*floor));
					P_AddThinker(&floor->thinker);

					sec->floordata = floor; //jff 2/22/98
					floor->thinker.function = reinterpret_cast<think_t>(T_MoveFloor);
					floor->direction = 1;
					floor->sector = sec;
					floor->speed = speed;
					floor->floordestheight = height;
					floor->type = FloorKind::BuildStair; //jff 3/31/98 do not leave uninited
					floor->crush = crush;     //jff 2/27/98 fix uninitialized crush field

					ok = 1;
					break;
				}
			}
			while(ok); // continue until no next step is found
		}
		/* killough 10/98: compatibility option */
		if(comp[std::to_underlying(CompOption::Stairs)])
		{
			id_p = dsda_FindSectorsFromID(line->special_args[0]);

			/* cph 2001/09/22 - emulate buggy MBF comp_stairs for demos, with logic
			* reversed since we now have a separate outer loop index.
			* DEMOSYNC - what about boom_compatibility_compatibility?
			*/
			if(
				compatibility_level >= CompLevel::Mbf &&
				compatibility_level < CompLevel::Prboom3
			)
			{
				// Trash outer loop index
				for(; *id_p >= 0; id_p++)
					if(*id_p == oldsecnum || id_p[1] < 0)
						break;
			}
			else
			{
				/* cph 2001/09/22 - now the correct comp_stairs - Doom used a linear
				* search from the last secnum, so we set that as a minimum value and do
				* a fresh tag search
				*/
				for(; *id_p >= 0; id_p++)
					if(id_p[1] > oldsecnum || id_p[1] < 0)
						break;
			}
		}
	}
	return rtn;
}

//
// EV_DoDonut()
//
// Handle donut function: lower pillar, raise surrounding pool, both to height,
// texture and type of the sector surrounding the pool.
//
// Passed the linedef that triggered the donut
// Returns whether a thinker was created
//

static int P_SpawnDonut(int secnum, line_t* line, fixed_t pillarspeed, fixed_t slimespeed)
{
	int i;
	int rtn = 0;
	sector_t* s1;
	sector_t* s2;
	sector_t* s3;
	short s3_floorpic;
	fixed_t s3_floorheight;
	floormove_t* floor;

	s1 = &sectors[secnum]; // s1 is pillar's sector

	// do not start the donut if the pillar is already moving
	if(P_FloorActive(s1))
		return 0;

	// heretic_note: rtn = 1; // probably doesn't matter?

	s2 = getNextSector(s1->lines[0], s1); // s2 is pool's sector

	// note lowest numbered line around
	// pillar must be two-sided
	if(!s2)
	{
		if(demo_compatibility)
		{
			Log::Error("EV_DoDonut: lowest numbered line (linedef: {}) "
				"around pillar (sector: {}) must be two-sided. "
				"Unexpected behavior may occur in Vanilla Doom.\n",
				s1->lines[0]->iLineID, s1->iSectorID);
			return 0;
		}
		else
		{
			return 0;
		}
	}

	/* do not start the donut if the pool is already moving
	* cph - DEMOSYNC - was !compatibility */
	if(!comp[std::to_underlying(CompOption::Floors)] && P_FloorActive(s2))
		return 0;

	// find a two sided line around the pool whose other side isn't the pillar
	for(i = 0; i < s2->linecount; i++)
	{
		//jff 3/29/98 use true two-sidedness, not the flag
		// killough 4/5/98: changed demo_compatibility to compatibility
		if(comp[std::to_underlying(CompOption::Model)])
		{
			// original code:   !s2->lines[i]->flags & ML_TWOSIDED
			// equivalent to:   (!s2->lines[i]->flags) & ML_TWOSIDED , i.e. 0
			// should be:       !(s2->lines[i]->flags & ML_TWOSIDED)
			// Only the backsector test remains, as the flag test was always 0.
			if(s2->lines[i]->backsector == s1)
				continue;
		}
		else if(!s2->lines[i]->backsector || s2->lines[i]->backsector == s1)
			continue;

		rtn = 1; //jff 1/26/98 no donut action - no switch change on return

		s3 = s2->lines[i]->backsector; // s3 is model sector for changes

		if(!s3)
		{
			// e6y
			// s3->floorheight is an int at 0000:0000
			// s3->floorpic is a short at 0000:0008
			// Trying to emulate
			Log::Error("EV_DoDonut: Access violation at linedef {}, sector {}. "
				"Unexpected behavior may occur in Vanilla Doom.\n",
				line->iLineID, s1->iSectorID);
			if(DonutOverrun(&s3_floorheight, &s3_floorpic))
			{
				Log::Warn("EV_DoDonut: Emulated with floorheight {}, floor pic {}.\n",
					s3_floorheight >> FRACBITS, s3_floorpic);
			}
			else
			{
				Log::Warn("EV_DoDonut: Not emulated.\n");
				break;
			}
		}
		else
		{
			s3_floorheight = s3->floorheight;
			s3_floorpic = s3->floorpic;
		}

		//  Spawn rising slime
		floor = static_cast<floormove_t*>(Z_MallocLevel(sizeof(*floor)));
		memset(floor, 0, sizeof(*floor));
		P_AddThinker(&floor->thinker);
		s2->floordata = floor; //jff 2/22/98
		floor->thinker.function = reinterpret_cast<think_t>(T_MoveFloor);
		floor->type = FloorKind::DonutRaise;
		floor->crush = NoCrush;
		floor->direction = 1;
		floor->sector = s2;
		floor->speed = slimespeed;
		floor->texture = s3_floorpic;
		floor->floordestheight = s3_floorheight;

		//  Spawn lowering donut-hole pillar
		floor = static_cast<floormove_t*>(Z_MallocLevel(sizeof(*floor)));
		memset(floor, 0, sizeof(*floor));
		P_AddThinker(&floor->thinker);
		s1->floordata = floor; //jff 2/22/98
		floor->thinker.function = reinterpret_cast<think_t>(T_MoveFloor);
		floor->type = FloorKind::LowerFloor;
		floor->crush = NoCrush;
		floor->direction = -1;
		floor->sector = s1;
		floor->speed = pillarspeed;
		floor->floordestheight = s3_floorheight;
		break;
	}

	return rtn;
}

int EV_DoDonut(line_t* line)
{
	const int* id_p;
	int rtn = 0;

	// do function on all sectors with same tag as linedef
	FIND_SECTORS(id_p, line->special_args[0])
		rtn |= P_SpawnDonut(*id_p, line, FloorSpeed / 2, FloorSpeed / 2);

	return rtn;
}

int EV_DoZDoomDonut(int tag, line_t* line, fixed_t pillarspeed, fixed_t slimespeed)
{
	const int* id_p;
	int rtn = 0;

	FIND_SECTORS2(id_p, tag, line)
		rtn |= P_SpawnDonut(*id_p, line, pillarspeed, slimespeed);

	return rtn;
}

//
// EV_DoElevator
//
// Handle elevator linedef types
//
// Passed the linedef that triggered the elevator and the elevator action
//
// jff 2/22/98 new type to move floor and ceiling in parallel
//

static void P_SpawnElevator(sector_t* sec, line_t* line, ElevatorType type, fixed_t speed, fixed_t height)
{
	elevator_t* elevator;

	elevator = static_cast<elevator_t*>(Z_MallocLevel(sizeof(*elevator)));
	memset(elevator, 0, sizeof(*elevator));
	P_AddThinker(&elevator->thinker);
	sec->floordata = elevator;   //jff 2/22/98
	sec->ceilingdata = elevator; //jff 2/22/98
	elevator->thinker.function = reinterpret_cast<think_t>(T_MoveElevator);
	elevator->type = type;
	elevator->speed = speed;
	elevator->sector = sec;

	switch(type)
	{
		case ElevatorType::Down:
			elevator->direction = -1;
			elevator->floordestheight = P_FindNextLowestFloor(sec, sec->floorheight);
			elevator->ceilingdestheight = sec->ceilingheight +
				elevator->floordestheight - sec->floorheight;
			break;
		case ElevatorType::Up:
			elevator->direction = 1;
			elevator->floordestheight = P_FindNextHighestFloor(sec, sec->floorheight);
			elevator->ceilingdestheight = sec->ceilingheight +
				elevator->floordestheight - sec->floorheight;
			break;
		case ElevatorType::Current:
			elevator->floordestheight = line->frontsector->floorheight;
			elevator->ceilingdestheight = sec->ceilingheight +
				elevator->floordestheight - sec->floorheight;
			elevator->direction = elevator->floordestheight > sec->floorheight ? 1 : -1;
			break;
		case ElevatorType::Raise:
			elevator->direction = 1;
			elevator->floordestheight = sec->floorheight + height;
			elevator->ceilingdestheight = sec->ceilingheight + height;
			break;
		case ElevatorType::Lower:
			elevator->direction = -1;
			elevator->floordestheight = sec->floorheight - height;
			elevator->ceilingdestheight = sec->ceilingheight - height;
			break;
	}
}

int EV_DoZDoomElevator(line_t* line, ElevatorType type, fixed_t speed, fixed_t height, int tag)
{
	const int* id_p;
	int rtn = 0;
	sector_t* sec;

	height *= FRACUNIT;

	if(!line && type == ElevatorType::Current)
		return 0;

	FIND_SECTORS2(id_p, tag, line)
	{
		sec = &sectors[*id_p];

		if(P_FloorActive(sec) || P_CeilingActive(sec))
			continue;

		rtn = 1;
		P_SpawnElevator(sec, line, type, speed, height);
	}

	return rtn;
}

int EV_DoElevator
(line_t* line,
	ElevatorType elevtype)
{
	const int* id_p;
	int rtn;
	sector_t* sec;

	rtn = 0;
	// act on all sectors with the same tag as the triggering linedef
	FIND_SECTORS(id_p, line->special_args[0])
	{
		sec = &sectors[*id_p];

		// If either floor or ceiling is already activated, skip it
		if(sec->floordata || sec->ceilingdata) //jff 2/22/98
			continue;

		rtn = 1;
		P_SpawnElevator(sec, line, elevtype, ElevatorSpeed, 0);
	}
	return rtn;
}

// hexen

static void P_SetFloorChangeType(floormove_t* floor, sector_t* sec, int change)
{
	floor->texture = sec->floorpic;

	switch(change & 3)
	{
		case 0:
			break;
		case 1:
			P_ResetTransferSpecial(&floor->newspecial);
			floor->type = FloorKind::GenFloorChg0;
			break;
		case 2:
			floor->type = FloorKind::GenFloorChg;
			break;
		case 3:
			P_CopyTransferSpecial(&floor->newspecial, sec);
			floor->type = FloorKind::GenFloorChgT;
			break;
	}
}

static void P_SpawnZDoomFloor(sector_t* sec, FloorKind floortype, line_t* line,
	fixed_t speed, fixed_t height, int crush, int change,
	dboolean hexencrush, dboolean hereticlower)
{
	floormove_t* floor;

	floor = static_cast<floormove_t*>(Z_MallocLevel(sizeof(*floor)));
	memset(floor, 0, sizeof(*floor));
	P_AddThinker(&floor->thinker);
	sec->floordata = floor;
	floor->thinker.function = reinterpret_cast<think_t>(T_MoveFloor);
	floor->type = floortype;
	floor->crush = crush;
	floor->speed = speed;
	floor->sector = sec;
	floor->hexencrush = hexencrush;

	switch(floortype)
	{
		case FloorKind::FloorLowerToHighest:
			floor->direction = -1;
			floor->floordestheight = P_FindHighestFloorSurrounding(sec);
			if(hereticlower || floor->floordestheight != sec->floorheight)
				floor->floordestheight += height;
			break;
		case FloorKind::FloorLowerToLowest:
			floor->direction = -1;
			floor->floordestheight = P_FindLowestFloorSurrounding(sec);
			break;
		case FloorKind::FloorLowerToNearest:
			floor->direction = -1;
			floor->floordestheight = P_FindNextLowestFloor(sec, sec->floorheight);
			break;
		case FloorKind::FloorLowerInstant:
			floor->speed = height;
		case FloorKind::FloorLowerByValue:
			floor->direction = -1;
			floor->floordestheight = sec->floorheight - height;
			break;
		case FloorKind::FloorRaiseInstant:
			floor->speed = height;
		case FloorKind::FloorRaiseByValue:
			floor->direction = 1;
			floor->floordestheight = sec->floorheight + height;
			break;
		case FloorKind::FloorMoveToValue:
			floor->floordestheight = height;
			floor->direction = (floor->floordestheight > sec->floorheight) ? 1 : -1;
			break;
		case FloorKind::FloorRaiseAndCrushDoom:
			height = 8 * FRACUNIT;
		case FloorKind::FloorRaiseToLowestCeiling:
			floor->direction = 1;
			floor->floordestheight = P_FindLowestCeilingSurrounding(sec) - height;
			if(floor->floordestheight > sec->ceilingheight)
				floor->floordestheight = sec->ceilingheight - height;
			break;
		case FloorKind::FloorRaiseToHighest:
			floor->direction = 1;
			floor->floordestheight = P_FindHighestFloorSurrounding(sec);
			break;
		case FloorKind::FloorRaiseToNearest:
			floor->direction = 1;
			floor->floordestheight = P_FindNextHighestFloor(sec, sec->floorheight);
			break;
		case FloorKind::FloorRaiseToLowest:
			floor->direction = 1;
			floor->floordestheight = P_FindLowestFloorSurrounding(sec);
			break;
		case FloorKind::FloorRaiseAndCrush:
			height = 8 * FRACUNIT;
		case FloorKind::FloorRaiseToCeiling:
			floor->direction = 1;
			floor->floordestheight = sec->ceilingheight - height;
			break;
		case FloorKind::FloorLowerToLowestCeiling:
			floor->direction = -1;
			floor->floordestheight = P_FindLowestCeilingSurrounding(sec);
			break;
		case FloorKind::FloorLowerByTexture:
			floor->direction = -1;
			floor->floordestheight = sec->floorheight - P_FindShortestTextureAround(sec->iSectorID);
			break;
		case FloorKind::FloorRaiseByTexture:
			floor->direction = 1;
			floor->floordestheight = sec->floorheight + P_FindShortestTextureAround(sec->iSectorID);
			break;
		case FloorKind::FloorLowerToCeiling:
			floor->direction = -1;
			floor->floordestheight = sec->ceilingheight - height;
			break;
		case FloorKind::FloorRaiseAndChange:
			floor->direction = 1;
			floor->floordestheight = sec->floorheight + height;
			if(line)
			{
				sec->floorpic = line->frontsector->floorpic;
				P_CopySectorSpecial(sec, line->frontsector);
			}
			else
			{
				P_ResetSectorSpecial(sec);
			}
			break;
		case FloorKind::FloorLowerAndChange:
		{
			sector_t* modelsec;

			floor->direction = -1;
			floor->floordestheight = P_FindLowestFloorSurrounding(sec);
			floor->texture = sec->floorpic;
			P_CopyTransferSpecial(&floor->newspecial, sec);

			modelsec = P_FindModelFloorSector(floor->floordestheight, sec->iSectorID);
			if(modelsec)
			{
				floor->texture = modelsec->floorpic;
				P_CopyTransferSpecial(&floor->newspecial, modelsec);
			}
		}
		break;
		default:
			break;
	}

	// hexen and zdoom emit sound at this point, but not doom

	if(change & 3)
	{
		// [RH] Need to do some transferring
		if(change & 4)
		{
			// Numeric model change
			sector_t* modelsec;

			modelsec = (
					floortype == FloorKind::FloorRaiseToLowestCeiling ||
					floortype == FloorKind::FloorLowerToLowestCeiling ||
					floortype == FloorKind::FloorRaiseToCeiling ||
					floortype == FloorKind::FloorLowerToCeiling
				)
				? P_FindModelCeilingSector(floor->floordestheight, sec->iSectorID)
				: P_FindModelFloorSector(floor->floordestheight, sec->iSectorID);

			if(modelsec)
			{
				P_SetFloorChangeType(floor, modelsec, change);
			}
		}
		else if(line)
		{
			// Trigger model change
			P_SetFloorChangeType(floor, line->frontsector, change);
		}
	}
}

int EV_DoZDoomFloor(FloorKind floortype, line_t* line, int tag, fixed_t speed, fixed_t height,
	int crush, int change, dboolean hexencrush, dboolean hereticlower)
{
	sector_t* sec;
	const int* id_p;
	int retcode = 0;

	speed *= FRACUNIT / 8;
	height *= FRACUNIT;

	FIND_SECTORS2(id_p, tag, line)
	{
		sec = &sectors[*id_p];
		if(sec->floordata)
		{
			continue;
		}
		retcode = 1;
		P_SpawnZDoomFloor(sec, floortype, line, speed, height,
			crush, change, hexencrush, hereticlower);
	}

	return retcode;
}

int Hexen_EV_DoFloor(line_t* line, byte* args, FloorKind floortype)
{
	const int* id_p;
	int rtn;
	sector_t* sec;
	floormove_t* floor = nullptr;

	rtn = 0;
	FIND_SECTORS(id_p, args[0])
	{
		sec = &sectors[*id_p];

		//      ALREADY MOVING?  IF SO, KEEP GOING...
		if(sec->floordata || sec->ceilingdata)
			continue;

		//
		//      new floor thinker
		//
		rtn = 1;
		floor = static_cast<floormove_t*>(Z_MallocLevel(sizeof(*floor)));
		memset(floor, 0, sizeof(*floor));
		P_AddThinker(&floor->thinker);
		sec->floordata = floor;
		sec->ceilingdata = nullptr;
		floor->thinker.function = reinterpret_cast<think_t>(T_MoveFloor);
		floor->type = floortype;
		floor->crush = NoCrush;
		floor->speed = args[1] * (FRACUNIT / 8);
		if(floortype == FloorKind::FlevLowertimes8instant ||
			floortype == FloorKind::FlevRaisetimes8instant)
		{
			floor->speed = 2000 << FRACBITS;
		}
		switch(floortype)
		{
			case FloorKind::FlevLowerfloor:
				floor->direction = -1;
				floor->sector = sec;
				floor->floordestheight = P_FindHighestFloorSurrounding(sec);
				break;
			case FloorKind::FlevLowerfloortolowest:
				floor->direction = -1;
				floor->sector = sec;
				floor->floordestheight = P_FindLowestFloorSurrounding(sec);
				break;
			case FloorKind::FlevLowerfloorbyvalue:
				floor->direction = -1;
				floor->sector = sec;
				floor->floordestheight = floor->sector->floorheight -
					args[2] * FRACUNIT;
				break;
			case FloorKind::FlevLowertimes8instant:
			case FloorKind::FlevLowerbyvaluetimes8:
				floor->direction = -1;
				floor->sector = sec;
				floor->floordestheight = floor->sector->floorheight -
					args[2] * FRACUNIT * 8;
				break;
			case FloorKind::FlevRaisefloorcrush:
				floor->crush = P_ConvertHexenCrush(args[2]); // arg[2] = crushing value
				floor->direction = 1;
				floor->sector = sec;
				floor->floordestheight = sec->ceilingheight - 8 * FRACUNIT;
				break;
			case FloorKind::FlevRaisefloor:
				floor->direction = 1;
				floor->sector = sec;
				floor->floordestheight = P_FindLowestCeilingSurrounding(sec);
				if(floor->floordestheight > sec->ceilingheight)
					floor->floordestheight = sec->ceilingheight;
				break;
			case FloorKind::FlevRaisefloortonearest:
				floor->direction = 1;
				floor->sector = sec;
				floor->floordestheight =
					P_FindNextHighestFloor(sec, sec->floorheight);
				break;
			case FloorKind::FlevRaisefloorbyvalue:
				floor->direction = 1;
				floor->sector = sec;
				floor->floordestheight = floor->sector->floorheight +
					args[2] * FRACUNIT;
				break;
			case FloorKind::FlevRaisetimes8instant:
			case FloorKind::FlevRaisebyvaluetimes8:
				floor->direction = 1;
				floor->sector = sec;
				floor->floordestheight = floor->sector->floorheight +
					args[2] * FRACUNIT * 8;
				break;
			case FloorKind::FlevMovetovaluetimes8:
				floor->sector = sec;
				floor->floordestheight = args[2] * FRACUNIT * 8;
				if(args[3])
				{
					floor->floordestheight = -floor->floordestheight;
				}
				if(floor->floordestheight > floor->sector->floorheight)
				{
					floor->direction = 1;
				}
				else if(floor->floordestheight < floor->sector->floorheight)
				{
					floor->direction = -1;
				}
				else
				{
					// already at lowest position
					rtn = 0;
				}
				break;
			default:
				rtn = 0;
				break;
		}
	}
	if(rtn)
	{
		SN_StartSequence((mobj_t*)&floor->sector->soundorg,
			std::to_underlying(SoundSequence::Platform) + static_cast<int>(floor->sector->seqType));
	}
	return rtn;
}

int EV_DoFloorAndCeiling(line_t* line, byte* args, dboolean raise)
{
	dboolean floor, ceiling;
	const int* id_p;
	sector_t* sec;

	if(raise)
	{
		floor = Hexen_EV_DoFloor(line, args, FloorKind::FlevRaisefloorbyvalue);
		FIND_SECTORS(id_p, args[0])
		{
			sec = &sectors[*id_p];
			sec->floordata = nullptr;
			sec->ceilingdata = nullptr;
		}
		ceiling = Hexen_EV_DoCeiling(line, args, CeilingKind::ClevRaisebyvalue);
	}
	else
	{
		floor = Hexen_EV_DoFloor(line, args, FloorKind::FlevLowerfloorbyvalue);
		FIND_SECTORS(id_p, args[0])
		{
			sec = &sectors[*id_p];
			sec->floordata = nullptr;
			sec->ceilingdata = nullptr;
		}
		ceiling = Hexen_EV_DoCeiling(line, args, CeilingKind::ClevLowerbyvalue);
	}
	return (floor | ceiling);
}

static constexpr int32_t StairSectorType = 26;
static constexpr int32_t StairQueueSize = 32;

struct
{
	sector_t* sector;
	int type;
	int height;
} StairQueue[StairQueueSize];

static int QueueHead;
static int QueueTail;

static int StepDelta;
static int Direction;
static int Speed;
static int Texture;
static int StartDelayDelta;
static int StartHeight;

static void QueueStairSector(sector_t* sec, int type, int height)
{
	if((QueueTail + 1) % StairQueueSize == QueueHead)
	{
		Log::Fatal("BuildStairs:  Too many branches located.\n");
	}
	StairQueue[QueueTail].sector = sec;
	StairQueue[QueueTail].type = type;
	StairQueue[QueueTail].height = height;

	QueueTail = (QueueTail + 1) % StairQueueSize;
}

static sector_t* DequeueStairSector(int* type, int* height)
{
	sector_t* sec;

	if(QueueHead == QueueTail)
	{
		// queue is empty
		return nullptr;
	}
	*type = StairQueue[QueueHead].type;
	*height = StairQueue[QueueHead].height;
	sec = StairQueue[QueueHead].sector;
	QueueHead = (QueueHead + 1) % StairQueueSize;

	return sec;
}

static void ProcessStairSector(sector_t* sec, int type, int height,
	StairsMode stairsType, int delay, int resetDelay)
{
	int i;
	sector_t* tsec;
	floormove_t* floor;

	//
	// new floor thinker
	//
	height += StepDelta;
	floor = static_cast<floormove_t*>(Z_MallocLevel(sizeof(*floor)));
	memset(floor, 0, sizeof(*floor));
	P_AddThinker(&floor->thinker);
	sec->floordata = floor;
	sec->ceilingdata = nullptr;
	floor->thinker.function = reinterpret_cast<think_t>(T_MoveFloor);
	floor->type = FloorKind::FlevRaisebuildstep;
	floor->direction = Direction;
	floor->sector = sec;
	floor->floordestheight = height;
	floor->crush = NoCrush;
	switch(stairsType)
	{
		case StairsMode::Normal:
			floor->speed = Speed;
			if(delay)
			{
				floor->delayTotal = delay;
				floor->stairsDelayHeight = sec->floorheight + StepDelta;
				floor->stairsDelayHeightDelta = StepDelta;
			}
			floor->resetDelay = resetDelay;
			floor->resetDelayCount = resetDelay;
			floor->resetHeight = sec->floorheight;
			break;
		case StairsMode::Sync:
			floor->speed = FixedMul(Speed, FixedDiv(height - StartHeight,
				StepDelta));
			floor->resetDelay = delay; //arg4
			floor->resetDelayCount = delay;
			floor->resetHeight = sec->floorheight;
			break;
		default:
			break;
	}
	SN_StartSequence((mobj_t*)&sec->soundorg, std::to_underlying(SoundSequence::Platform) + static_cast<int>(sec->seqType));
	//
	// Find next sector to raise
	// Find nearby sector with sector special equal to type
	//
	for(i = 0; i < sec->linecount; i++)
	{
		if(((sec->lines[i])->flags & LineFlag::TwoSided) == LineFlag{})
		{
			continue;
		}
		tsec = (sec->lines[i])->frontsector;
		if(tsec->special == type + StairSectorType && !tsec->floordata && !tsec->ceilingdata
			&& tsec->floorpic == Texture && tsec->validcount != validcount)
		{
			QueueStairSector(tsec, type ^ 1, height);
			tsec->validcount = validcount;
			//tsec->special = 0;
		}
		tsec = (sec->lines[i])->backsector;
		if(tsec->special == type + StairSectorType && !tsec->floordata && !tsec->ceilingdata
			&& tsec->floorpic == Texture && tsec->validcount != validcount)
		{
			QueueStairSector(tsec, type ^ 1, height);
			tsec->validcount = validcount;
			//tsec->special = 0;
		}
	}
}

static sector_t* P_NextSpecialSector(sector_t* sec, ZDoomSectorSpecial special)
{
	int i;
	sector_t* tsec;

	for(i = 0; i < sec->linecount; i++)
	{
		if(((sec->lines[i])->flags & LineFlag::TwoSided) == LineFlag{})
		{
			continue;
		}

		tsec = sec->lines[i]->frontsector;
		if(tsec->special == std::to_underlying(special) && tsec->validcount != validcount)
		{
			tsec->validcount = validcount;
			return tsec;
		}

		tsec = sec->lines[i]->backsector;
		if(tsec->special == std::to_underlying(special) && tsec->validcount != validcount)
		{
			tsec->validcount = validcount;
			return tsec;
		}
	}

	return nullptr;
}

static void P_SpawnZDoomStair(sector_t* sec, StairType type, fixed_t stairstep,
	fixed_t speed, fixed_t height, int delay, int reset, const StairFlag usespecials)
{
	floormove_t* floor;

	floor = static_cast<floormove_t*>(Z_MallocLevel(sizeof(*floor)));
	memset(floor, 0, sizeof(*floor));
	P_AddThinker(&floor->thinker);
	sec->floordata = floor;
	floor->thinker.function = reinterpret_cast<think_t>(T_MoveFloor);
	floor->direction = (type == StairType::BuildUp) ? 1 : -1;
	floor->sector = sec;
	floor->type = FloorKind::FloorBuildStair;

	floor->crush = (
			((usespecials & StairFlag::UseSpecials) == StairFlag{} && speed == 4 * FRACUNIT) ||
			(usespecials & StairFlag::Crush) != StairFlag{}
		)
		? DoomCrush
		: NoCrush;
	floor->hexencrush = false;

	if((usespecials & StairFlag::Sync) != StairFlag{})
	{
		floor->speed = FixedMul(speed, FixedDiv(height - sec->floorheight, stairstep));
	}
	else
	{
		floor->speed = speed;
	}

	floor->floordestheight = height;

	// [RH] Set up delay values
	floor->delayTotal = delay;
	floor->stairsDelayHeight = sec->floorheight + stairstep;
	floor->stairsDelayHeightDelta = stairstep;

	floor->resetDelayCount = reset;        // [RH] Tics until reset (0 if never)
	floor->resetHeight = sec->floorheight; // [RH] Height to reset to
}

int EV_BuildZDoomStairs(int tag, StairType type, line_t* line, fixed_t stairsize,
	fixed_t speed, int delay, int reset, int igntxt, const StairFlag usespecials)
{
	const int* id_p;
	int oldsecnum;
	int newsecnum;
	dboolean rtn = 0;
	fixed_t height;
	fixed_t stairstep;
	int texture;
	int ok;
	sector_t* sec;
	sector_t* tsec;

	if(!speed)
		return 0;

	stairsize *= FRACUNIT;

	validcount++;

	FIND_SECTORS2(id_p, tag, line)
	{
		sec = &sectors[*id_p];

		// ALREADY MOVING?  IF SO, KEEP GOING...
		// jff 2/26/98 add special lockout condition to wait for entire
		// staircase to build before retriggering
		if(P_FloorActive(sec) || sec->stairlock)
		{
			continue;
		}

		rtn = 1;
		texture = sec->floorpic;
		stairstep = (type == StairType::BuildUp) ? stairsize : -stairsize;
		height = sec->floorheight + stairstep;

		P_SpawnZDoomStair(sec, type, stairstep, speed, height, delay, reset, usespecials - StairFlag::Sync);

		// jff 2/26/98 set up lock on current sector
		sec->stairlock = -2;
		sec->nextsec = -1;
		sec->prevsec = -1;
		sec->validcount = validcount;

		oldsecnum = *id_p;

		// Find next sector to raise
		// 1. Find 2-sided line with same sector side[0] (lowest numbered)
		// 2. Other side is the next sector to raise
		// 3. Unless already moving, or different texture, then stop building
		do
		{
			ok = false;

			if((usespecials & StairFlag::UseSpecials) != StairFlag{})
			{
				// [RH] Find the next sector by scanning for special
				tsec = P_NextSpecialSector(sec,
					sec->special == std::to_underlying(ZDoomSectorSpecial::StairsSpecial1) ? ZDoomSectorSpecial::StairsSpecial2 : ZDoomSectorSpecial::StairsSpecial1);

				ok = (tsec != nullptr);
				if(ok)
				{
					height += stairstep;

					// if sector's floor already moving, look for another
					// jff 2/26/98 special lockout condition for retriggering
					if(P_FloorActive(tsec) || tsec->stairlock)
					{
						sec = tsec;
						continue;
					}

					newsecnum = tsec - sectors;
				}
			}
			else
			{
				int i;

				for(i = 0; i < sec->linecount; i++)
				{
					if((sec->lines[i]->flags & LineFlag::TwoSided) == LineFlag{})
						continue;

					tsec = sec->lines[i]->frontsector;
					newsecnum = tsec->iSectorID;

					if(oldsecnum != newsecnum)
						continue;

					tsec = sec->lines[i]->backsector;
					if(!tsec) continue; //jff 5/7/98 if no backside, continue
					newsecnum = tsec->iSectorID;

					// if sector's floor is different texture, look for another
					if(!igntxt && tsec->floorpic != texture)
						continue;

					// if sector's floor already moving, look for another
					// jff 2/26/98 special lockout condition for retriggering
					if(P_FloorActive(tsec) || tsec->stairlock)
						continue;

					height += stairstep;
					ok = true;
					break;
				}
			}

			if(ok)
			{
				// jff 2/26/98
				// link the stair chain in both directions
				// lock the stair sector until building complete
				sec->nextsec = newsecnum;  // link step to next
				tsec->prevsec = oldsecnum; // link next back
				tsec->nextsec = -1;        // set next forward link as end
				tsec->stairlock = -2;      // lock the step

				sec = tsec;
				oldsecnum = newsecnum;

				P_SpawnZDoomStair(sec, type, stairstep, speed, height, delay, reset, usespecials);
			}
		}
		while(ok);

		// [RH] make sure the first sector doesn't point to a previous one, otherwise
		// it can infinite loop when the first sector stops moving.
		sectors[*id_p].prevsec = -1;
	}
	return rtn;
}

int Hexen_EV_BuildStairs(line_t* line, byte* args, int direction, StairsMode stairsType)
{
	const int* id_p;
	int height;
	int delay;
	int resetDelay;
	sector_t* sec;
	sector_t* qSec;
	int type;

	// Set global stairs variables
	Direction = direction;
	StepDelta = Direction * (args[2] * FRACUNIT);
	Speed = args[1] * (FRACUNIT / 8);
	resetDelay = args[4];
	delay = args[3];
	if(stairsType == StairsMode::Phased)
	{
		StartDelayDelta = args[3];
		resetDelay = StartDelayDelta;
		delay = 0;
	}

	validcount++;
	FIND_SECTORS(id_p, args[0])
	{
		sec = &sectors[*id_p];

		Texture = sec->floorpic;
		StartHeight = sec->floorheight;

		// ALREADY MOVING?  IF SO, KEEP GOING...
		if(sec->floordata || sec->ceilingdata)
			continue;

		QueueStairSector(sec, 0, sec->floorheight);
		P_ClearNonGeneralizedSectorSpecial(sec);
	}
	while((qSec = DequeueStairSector(&type, &height)) != nullptr)
	{
		ProcessStairSector(qSec, type, height, stairsType, delay, resetDelay);
	}
	return (1);
}

void T_BuildHexenPillar(pillar_t* pillar)
{
	MoveResult res1;
	MoveResult res2;

	// First, raise the floor
	res1 = T_MoveFloorPlane(pillar->sector, pillar->floorSpeed, pillar->floordest,
		pillar->crush, pillar->direction, true);
	// Then, lower the ceiling
	res2 = T_MoveCeilingPlane(pillar->sector, pillar->ceilingSpeed, pillar->ceilingdest,
		pillar->crush, -pillar->direction, true);
	if(res1 == MoveResult::PastDest && res2 == MoveResult::PastDest)
	{
		// [AR] Hexen clears both floor and ceiling
		pillar->sector->floordata = nullptr;
		pillar->sector->ceilingdata = nullptr;
		SN_StopSequence((mobj_t*)&pillar->sector->soundorg);
		P_TagFinished(pillar->sector->tag);
		P_RemoveThinker(&pillar->thinker);
	}
}

void T_BuildZDoomPillar(pillar_t* pillar)
{
	MoveResult res1, res2;
	fixed_t oldfloorheight, oldceilingheight;

	oldfloorheight = pillar->sector->floorheight;
	oldceilingheight = pillar->sector->ceilingheight;

	res1 = !pillar->floorSpeed
		? MoveResult::PastDest
		: T_MoveFloorPlane(pillar->sector, pillar->floorSpeed, pillar->floordest,
			pillar->crush, pillar->direction, pillar->hexencrush);

	res2 = !pillar->ceilingSpeed
		? MoveResult::PastDest
		: T_MoveCeilingPlane(pillar->sector, pillar->ceilingSpeed, pillar->ceilingdest,
			pillar->crush, -pillar->direction, pillar->hexencrush);

	if(!(leveltime & 7))
		S_LoopSectorSound(pillar->sector, g_sfx_stnmov, 8);

	if(res1 == MoveResult::PastDest && res2 == MoveResult::PastDest)
	{
		pillar->sector->floordata = nullptr;
		pillar->sector->ceilingdata = nullptr;
		P_RemoveThinker(&pillar->thinker);

		// make floor stop sound
		S_StartSectorSound(pillar->sector, SfxId::Pstop);
	}
	else
	{
		if(res1 == MoveResult::Crushed)
		{
			T_MoveFloorPlane(pillar->sector, pillar->floorSpeed, oldfloorheight,
				NoCrush, -1, pillar->hexencrush);
		}

		if(res2 == MoveResult::Crushed)
		{
			T_MoveCeilingPlane(pillar->sector, pillar->ceilingSpeed, oldceilingheight,
				NoCrush, 1, pillar->hexencrush);
		}
	}
}

void T_BuildPillar(pillar_t* pillar)
{
	map_format.t_build_pillar(pillar);
}

static void P_SpawnZDoomPillar(sector_t* sec, PillarType type, fixed_t speed,
	fixed_t floordist, fixed_t ceilingdist, int crush, dboolean hexencrush)
{
	pillar_t* pillar;

	pillar = static_cast<pillar_t*>(Z_MallocLevel(sizeof(*pillar)));
	memset(pillar, 0, sizeof(*pillar));
	sec->floordata = pillar;
	sec->ceilingdata = pillar;
	P_AddThinker(&pillar->thinker);
	pillar->thinker.function = reinterpret_cast<think_t>(T_BuildPillar);
	pillar->sector = sec;
	pillar->direction = (type == PillarType::Build ? 1 : -1);
	pillar->crush = crush;
	pillar->hexencrush = hexencrush;

	if(type == PillarType::Build)
	{
		// If the pillar height is 0, have the floor and ceiling meet halfway
		if(!floordist)
		{
			floordist = (sec->ceilingheight - sec->floorheight) / 2;
		}

		pillar->floordest = sec->floorheight + floordist;
		pillar->ceilingdest = pillar->floordest;
		ceilingdist = sec->ceilingheight - pillar->ceilingdest;
	}
	else
	{
		// If one of the heights is 0, figure it out based on the
		// surrounding sectors
		if(!floordist)
		{
			floordist = sec->floorheight - P_FindLowestFloorSurrounding(sec);
		}
		pillar->floordest = sec->floorheight - floordist;

		if(!ceilingdist)
		{
			ceilingdist = P_FindHighestCeilingSurrounding(sec) - sec->ceilingheight;
		}
		pillar->ceilingdest = sec->ceilingheight + ceilingdist;
	}

	// The speed parameter applies to whichever part of the pillar
	// travels the farthest. The other part's speed is then set so
	// that it arrives at its destination at the same time.
	if(floordist > ceilingdist)
	{
		pillar->floorSpeed = speed;
		pillar->ceilingSpeed = FixedMul(speed, FixedDiv(ceilingdist, floordist));
	}
	else
	{
		pillar->ceilingSpeed = speed;
		pillar->floorSpeed = FixedMul(speed, FixedDiv(floordist, ceilingdist));
	}
}

int EV_DoZDoomPillar(PillarType type, line_t* line, int tag, fixed_t speed,
	fixed_t floordist, fixed_t ceilingdist, int crush, dboolean hexencrush)
{
	const int* id_p;
	sector_t* sec;
	dboolean rtn = 0;

	floordist *= FRACUNIT;
	ceilingdist *= FRACUNIT;

	FIND_SECTORS2(id_p, tag, line)
	{
		sec = &sectors[*id_p];

		if(P_FloorActive(sec) || P_CeilingActive(sec))
			continue;

		if(type == PillarType::Build && sec->floorheight == sec->ceilingheight)
			continue;

		if(type == PillarType::Open && sec->floorheight != sec->ceilingheight)
			continue;

		rtn = 1;

		P_SpawnZDoomPillar(sec, type, speed, floordist, ceilingdist, crush, hexencrush);
	}

	return rtn;
}

int EV_BuildPillar(line_t* line, byte* args, int crush)
{
	const int* id_p;
	sector_t* sec;
	pillar_t* pillar;
	int newHeight;
	int rtn;

	rtn = 0;
	FIND_SECTORS(id_p, args[0])
	{
		sec = &sectors[*id_p];
		if(sec->floordata || sec->ceilingdata)
			continue; // already moving
		if(sec->floorheight == sec->ceilingheight)
		{
			// pillar is already closed
			continue;
		}
		rtn = 1;
		if(!args[2])
		{
			newHeight = sec->floorheight +
				((sec->ceilingheight - sec->floorheight) / 2);
		}
		else
		{
			newHeight = sec->floorheight + (args[2] << FRACBITS);
		}

		pillar = static_cast<pillar_t*>(Z_MallocLevel(sizeof(*pillar)));
		memset(pillar, 0, sizeof(*pillar));
		sec->floordata = pillar;
		sec->ceilingdata = nullptr;
		P_AddThinker(&pillar->thinker);
		pillar->thinker.function = reinterpret_cast<think_t>(T_BuildPillar);
		pillar->sector = sec;
		if(!args[2])
		{
			pillar->ceilingSpeed = pillar->floorSpeed =
				args[1] * (FRACUNIT / 8);
		}
		else if(newHeight - sec->floorheight >
			sec->ceilingheight - newHeight)
		{
			pillar->floorSpeed = args[1] * (FRACUNIT / 8);
			pillar->ceilingSpeed = FixedMul(sec->ceilingheight - newHeight,
				FixedDiv(pillar->floorSpeed,
					newHeight -
					sec->floorheight));
		}
		else
		{
			pillar->ceilingSpeed = args[1] * (FRACUNIT / 8);
			pillar->floorSpeed = FixedMul(newHeight - sec->floorheight,
				FixedDiv(pillar->ceilingSpeed,
					sec->ceilingheight -
					newHeight));
		}
		pillar->floordest = newHeight;
		pillar->ceilingdest = newHeight;
		pillar->direction = 1;
		pillar->crush = P_ConvertHexenCrush(crush * args[3]);
		SN_StartSequence((mobj_t*)&pillar->sector->soundorg,
			std::to_underlying(SoundSequence::Platform) + static_cast<int>(pillar->sector->seqType));
	}
	return rtn;
}

int EV_OpenPillar(line_t* line, byte* args)
{
	const int* id_p;
	sector_t* sec;
	pillar_t* pillar;
	int rtn;

	rtn = 0;
	FIND_SECTORS(id_p, args[0])
	{
		sec = &sectors[*id_p];
		if(sec->floordata || sec->ceilingdata)
			continue; // already moving
		if(sec->floorheight != sec->ceilingheight)
		{
			// pillar isn't closed
			continue;
		}
		rtn = 1;
		pillar = static_cast<pillar_t*>(Z_MallocLevel(sizeof(*pillar)));
		memset(pillar, 0, sizeof(*pillar));
		sec->floordata = pillar;
		sec->ceilingdata = nullptr;
		P_AddThinker(&pillar->thinker);
		pillar->thinker.function = reinterpret_cast<think_t>(T_BuildPillar);
		pillar->sector = sec;
		pillar->crush = NoCrush;
		if(!args[2])
		{
			pillar->floordest = P_FindLowestFloorSurrounding(sec);
		}
		else
		{
			pillar->floordest = sec->floorheight - (args[2] << FRACBITS);
		}
		if(!args[3])
		{
			pillar->ceilingdest = P_FindHighestCeilingSurrounding(sec);
		}
		else
		{
			pillar->ceilingdest = sec->ceilingheight + (args[3] << FRACBITS);
		}
		if(sec->floorheight - pillar->floordest >= pillar->ceilingdest -
			sec->ceilingheight)
		{
			pillar->floorSpeed = args[1] * (FRACUNIT / 8);
			pillar->ceilingSpeed = FixedMul(sec->ceilingheight -
				pillar->ceilingdest,
				FixedDiv(pillar->floorSpeed,
					pillar->floordest -
					sec->floorheight));
		}
		else
		{
			pillar->ceilingSpeed = args[1] * (FRACUNIT / 8);
			pillar->floorSpeed =
				FixedMul(pillar->floordest - sec->floorheight,
					FixedDiv(pillar->ceilingSpeed,
						sec->ceilingheight - pillar->ceilingdest));
		}
		pillar->direction = -1; // open the pillar
		SN_StartSequence((mobj_t*)&pillar->sector->soundorg,
			std::to_underlying(SoundSequence::Platform) + static_cast<int>(pillar->sector->seqType));
	}
	return rtn;
}

int EV_ZDoomFloorStop(int tag, line_t* line)
{
	const int* id_p;

	FIND_SECTORS2(id_p, tag, line)
	{
		sector_t* sec = &sectors[*id_p];
		floormove_t* floor = (floormove_t*)sec->floordata;

		if(floor)
		{
			sec->floordata = nullptr;
			P_RemoveThinker(&floor->thinker);
		}
	}

	return 1;
}

int EV_ZDoomFloorCrushStop(int tag)
{
	const int* id_p;

	FIND_SECTORS(id_p, tag)
	{
		sector_t* sec = &sectors[*id_p];
		floormove_t* floor = (floormove_t*)sec->floordata;

		if(floor &&
			floor->thinker.function == reinterpret_cast<think_t>(T_MoveFloor) &&
			floor->type == FloorKind::FloorRaiseAndCrush)
		{
			sec->floordata = nullptr;
			P_RemoveThinker(&floor->thinker);
		}
	}

	return 1;
}

int EV_FloorCrushStop(line_t* line, byte* args)
{
	thinker_t* think;
	floormove_t* floor;
	dboolean rtn;

	rtn = 0;
	for(think = thinkercap.next; think != &thinkercap; think = think->next)
	{
		if(think->function != reinterpret_cast<think_t>(T_MoveFloor))
		{
			continue;
		}
		floor = (floormove_t*)think;
		if(floor->type != FloorKind::FlevRaisefloorcrush)
		{
			continue;
		}
		// Completely remove the crushing floor
		SN_StopSequence((mobj_t*)&floor->sector->soundorg);
		// [AR] Hexen clears both floor and ceiling
		floor->sector->floordata = nullptr;
		floor->sector->ceilingdata = nullptr;
		P_TagFinished(floor->sector->tag);
		P_RemoveThinker(&floor->thinker);
		rtn = 1;
	}
	return rtn;
}

static void T_PlaneWaggle(planeWaggle_t* waggle, fixed_t* planeheight, void** planedata)
{
	switch(waggle->state)
	{
		case WaggleState::Expand:
			if((waggle->scale += waggle->scaleDelta) >= waggle->targetScale)
			{
				waggle->scale = waggle->targetScale;
				waggle->state = WaggleState::Stable;
			}
			break;
		case WaggleState::Reduce:
			if((waggle->scale -= waggle->scaleDelta) <= 0)
			{
				// Remove
				(*planeheight) = waggle->originalHeight;
				P_ChangeSector(waggle->sector, true);
				(*planedata) = nullptr;
				// [AR] Hexen clears both floor and ceiling
				if(hexen && !map_format.zdoom)
				{
					waggle->sector->floordata = nullptr;
					waggle->sector->ceilingdata = nullptr;
				}
				P_TagFinished(waggle->sector->tag);
				P_RemoveThinker(&waggle->thinker);
				return;
			}
			break;
		case WaggleState::Stable:
			if(waggle->ticker != -1)
			{
				if(!--waggle->ticker)
				{
					waggle->state = WaggleState::Reduce;
				}
			}
			break;
	}
	waggle->accumulator += waggle->accDelta;
	(*planeheight) = waggle->originalHeight +
		FixedMul(FloatBobOffsets[(waggle->accumulator >> FRACBITS) & 63], waggle->scale);
	P_ChangeSector(waggle->sector, true);
}

void T_FloorWaggle(planeWaggle_t* waggle)
{
	T_PlaneWaggle(waggle, &waggle->sector->floorheight, &waggle->sector->floordata);
}

void T_CeilingWaggle(planeWaggle_t* waggle)
{
	T_PlaneWaggle(waggle, &waggle->sector->ceilingheight, &waggle->sector->ceilingdata);
}

static void P_SpawnPlaneWaggle(sector_t* sector, int height, int speed,
	int offset, int timer, dboolean ceiling)
{
	planeWaggle_t* waggle;

	waggle = static_cast<planeWaggle_t*>(Z_MallocLevel(sizeof(*waggle)));
	memset(waggle, 0, sizeof(*waggle));
	if(ceiling)
	{
		sector->ceilingdata = waggle;
		if(hexen && !map_format.zdoom)
			sector->floordata = nullptr;
		waggle->thinker.function = reinterpret_cast<think_t>(T_CeilingWaggle);
		waggle->originalHeight = sector->ceilingheight;
	}
	else
	{
		sector->floordata = waggle;
		if(hexen && !map_format.zdoom)
			sector->ceilingdata = nullptr;
		waggle->thinker.function = reinterpret_cast<think_t>(T_FloorWaggle);
		waggle->originalHeight = sector->floorheight;
	}
	waggle->sector = sector;
	waggle->accumulator = offset * FRACUNIT;
	waggle->accDelta = speed << 10;
	waggle->scale = 0;
	waggle->targetScale = height << 10;
	waggle->scaleDelta = waggle->targetScale / (TicRate + ((3 * TicRate) * height) / 255);
	waggle->ticker = timer ? timer * TicRate : -1;
	waggle->state = WaggleState::Expand;
	P_AddThinker(&waggle->thinker);
}

dboolean EV_StartPlaneWaggle(int tag, line_t* line, int height,
	int speed, int offset, int timer, dboolean ceiling)
{
	const int* id_p;
	sector_t* sector;
	dboolean retCode;

	retCode = false;
	FIND_SECTORS2(id_p, tag, line)
	{
		sector = &sectors[*id_p];
		if(ceiling ? P_CeilingActive(sector) : P_FloorActive(sector))
		{
			// Already busy with another thinker
			continue;
		}
		retCode = true;
		P_SpawnPlaneWaggle(sector, height, speed, offset, timer, ceiling);
	}

	return retCode;
}

//==========================================================================
//
// EV_StartFloorWaggle
//
//==========================================================================

dboolean EV_StartFloorWaggle(int tag, int height, int speed, int offset,
	int timer)
{
	const int* id_p;
	sector_t* sector;
	dboolean retCode;

	retCode = false;
	FIND_SECTORS(id_p, tag)
	{
		sector = &sectors[*id_p];
		if(sector->floordata || sector->ceilingdata)
		{
			// Already busy with another thinker
			continue;
		}
		retCode = true;
		P_SpawnPlaneWaggle(sector, height, speed, offset, timer, false);
	}
	return retCode;
}

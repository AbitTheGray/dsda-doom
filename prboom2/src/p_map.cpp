// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *  Movement, collision handling.
 *  Shooting and aiming.
 */

#include <algorithm>
#include <array>
#include <functional>
#include <utility>

#include "doomstat.hpp"
#include "r_main.hpp"
#include "p_mobj.hpp"
#include "p_maputl.hpp"
#include "p_map.hpp"
#include "p_setup.hpp"
#include "p_spec.hpp"
#include "s_sound.hpp"
#include "sounds.hpp"
#include "p_inter.hpp"
#include "m_random.hpp"
#include "m_bbox.hpp"
#include "lprintf.hpp"
#include "g_game.hpp"
#include "p_tick.hpp"
#include "g_overflow.hpp"
#include "am_map.hpp"
#include "p_user.hpp"
#include "z_zone.hpp"

#include "e6y.hpp"//e6y

#include "dsda.hpp"
#include "dsda/destructible.hpp"
#include "dsda/excmd.hpp"
#include "dsda/map_format.hpp"
#include "dsda/mapinfo.hpp"
#include "dsda/line_special.hpp"

#include "heretic/def.hpp"

static mobj_t* tmthing;
static mobj_t* tsthing; // hexen
static fixed_t tmx;
static fixed_t tmy;
static int pe_x; // Pain Elemental position for Lost Soul checks // phares
static int pe_y; // Pain Elemental position for Lost Soul checks // phares
static int ls_x; // Lost Soul position for Lost Soul checks      // phares
static int ls_y; // Lost Soul position for Lost Soul checks      // phares

//
// SECTOR HEIGHT CHANGING
// After modifying a sectors floor or ceiling height,
// call this routine to adjust the positions
// of all things that touch the sector.
//
// If anything doesn't fit anymore, true will be returned.
// If crunch is true, they will take damage
//  as they are being crushed.
// If Crunch is false, you should set the sector height back
//  the way it was and call P_ChangeSector again
//  to undo the changes.
//

static int crushchange;
static dboolean nofit;

// If "floatok" true, move would be ok
// if within "tmfloorz - tmceilingz".

dboolean floatok;

/* killough 11/98: if "felldown" true, object was pushed down ledge */
dboolean felldown;

// The tm* items are used to hold information globally, usually for
// line or object intersection checking

fixed_t tmbbox[4];  // bounding box for line intersection checks
fixed_t tmfloorz;   // floor you'd hit if free to fall
fixed_t tmceilingz; // ceiling of sector you're in
static fixed_t tmdropoffz; // dropoff on other side of line you're crossing

// heretic
static MobjFlag tmflags;

// hexen
int tmfloorpic;
mobj_t* BlockingMobj;

// keep track of the line that lowers the ceiling,
// so missiles don't explode against sky hack walls

line_t* ceilingline;
line_t* blockline;    /* killough 8/11/98: blocking linedef */
line_t* floorline;    /* killough 8/1/98: Highest touched floor */
static int tmunstuck; /* killough 8/1/98: whether to allow unsticking */

// keep track of special lines as they are hit,
// but don't process them until the move is proven valid

// 1/11/98 killough: removed limit on special lines crossed
line_t** spechit;       // new code -- killough
static int spechit_max; // killough

int numspechit;

// Temporary holder for thing_sectorlist threads
msecnode_t* sector_list = nullptr; // phares 3/16/98

//
// TELEPORT MOVE
//

//
// PIT_StompThing
//

static dboolean telefrag; /* killough 8/9/98: whether to telefrag at exit */

static dboolean PIT_StompThing(mobj_t* thing)
{
	fixed_t blockdist;

	// phares 9/10/98: moved this self-check to start of routine

	// don't clip against self

	if(thing == tmthing)
		return true;

	if((thing->flags & MobjFlag::Shootable) == MobjFlag{}) // Can't shoot it? Can't stomp it!
		return true;

	blockdist = thing->radius + tmthing->radius;

	if(D_abs(thing->x - tmx) >= blockdist || D_abs(thing->y - tmy) >= blockdist)
		return true; // didn't hit it

	// monsters don't stomp things except on boss level
	// killough 8/9/98: make consistent across all levels
	// TODO: possible "monster telefrag" mapinfo flag
	if(!telefrag && (tmthing->flags2 & MobjFlag2::TeleStomp) == MobjFlag2{})
		return false;

	P_DamageMobj(thing, tmthing, tmthing, 10000); // Stomp!

	return true;
}


/*
 * killough 8/28/98:
 *
 * P_GetFriction()
 *
 * Returns the friction associated with a particular mobj.
 */

int P_GetFriction(const mobj_t* mo, int* frictionfactor)
{
	int friction = OriginalFriction;
	int movefactor = OriginalFrictionFactor;
	const msecnode_t* m;
	const sector_t* sec;

	/* Assign the friction value to objects on the floor, non-floating,
	* and clipped. Normally the object's friction value is kept at
	* OriginalFriction and this thinker changes it for icy or muddy floors.
	*
	* When the object is straddling sectors with the same
	* floorheight that have different frictions, use the lowest
	* friction value (muddy has precedence over icy).
	*/

	if((mo->flags & MobjFlag::Fly) != MobjFlag{})
	{
		friction = FrictionFly;
	}
	else
	{
		if(
			(mo->flags & (MobjFlag::NoClip | MobjFlag::NoGravity)) == MobjFlag{} &&
			(mbf_features || (mo->player && !compatibility)) &&
			variable_friction
		)
			for(m = mo->touching_sectorlist; m; m = m->m_tnext)
				if(
					((sec = m->m_sector)->flags & SectorFlag::Friction) != SectorFlag{} &&
					(sec->friction < friction || friction == OriginalFriction) &&
					(
						mo->z <= sec->floorheight ||
						(
							sec->heightsec != -1 &&
							mo->z <= sectors[sec->heightsec].floorheight &&
							mbf_features
						)
					)
				)
				{
					friction = sec->friction;
					movefactor = sec->movefactor;
				}
	}

	if(frictionfactor)
		*frictionfactor = movefactor;

	return friction;
}

/* phares 3/19/98
 * P_GetMoveFactor() returns the value by which the x,y
 * movements are multiplied to add to player movement.
 *
 * killough 8/28/98: rewritten
 */

int P_GetMoveFactor(mobj_t* mo, int* frictionp)
{
	int movefactor, friction;

	//e6y
	if(!mbf_features && !prboom_comp[std::to_underlying(PrboomComp::PrboomFriction)].state)
	{
		int momentum;

		movefactor = OriginalFrictionFactor;

		if(!compatibility && variable_friction &&
			(mo->flags & (MobjFlag::NoGravity | MobjFlag::NoClip)) == MobjFlag{})
		{
			friction = mo->friction;
			if(friction == OriginalFriction) // normal floor
				;
			else if(friction > OriginalFriction) // ice
			{
				movefactor = mo->movefactor;
				((mobj_t*)mo)->movefactor = OriginalFrictionFactor; // reset
			}
			else // sludge
			{
				// phares 3/11/98: you start off slowly, then increase as
				// you get better footing

				momentum = (P_AproxDistance(mo->momx, mo->momy));
				movefactor = mo->movefactor;
				if(momentum > MoreFrictionMomentum << 2)
					movefactor <<= 3;

				else if(momentum > MoreFrictionMomentum << 1)
					movefactor <<= 2;

				else if(momentum > MoreFrictionMomentum)
					movefactor <<= 1;

				((mobj_t*)mo)->movefactor = OriginalFrictionFactor; // reset
			}
		} //     ^

		return (movefactor); //     |
	}

	// If the floor is icy or muddy, it's harder to get moving. This is where
	// the different friction factors are applied to 'trying to move'. In
	// p_mobj.c, the friction factors are applied as you coast and slow down.

	if((friction = P_GetFriction(mo, &movefactor)) < OriginalFriction)
	{
		// phares 3/11/98: you start off slowly, then increase as
		// you get better footing

		int momentum = P_AproxDistance(mo->momx, mo->momy);

		if(momentum > MoreFrictionMomentum << 2)
			movefactor <<= 3;
		else if(momentum > MoreFrictionMomentum << 1)
			movefactor <<= 2;
		else if(momentum > MoreFrictionMomentum)
			movefactor <<= 1;
	}

	if(frictionp)
		*frictionp = friction;

	return movefactor;
}

dboolean P_MoveThing(mobj_t* thing, fixed_t x, fixed_t y, fixed_t z, dboolean fog)
{
	sector_t* newsec;
	fixed_t oldx, oldy, oldz;
	fixed_t oldfloorz, oldceilingz, olddropoffz;

	oldx = thing->x;
	oldy = thing->y;
	oldz = thing->z;
	oldfloorz = thing->floorz;
	oldceilingz = thing->ceilingz;
	olddropoffz = thing->dropoffz;

	newsec = R_PointInSector(x, y);

	thing->x = x;
	thing->y = y;
	thing->z = z;
	thing->floorz = newsec->floorheight;
	thing->ceilingz = newsec->ceilingheight;
	thing->dropoffz = thing->floorz;

	if(P_TestMobjLocation(thing))
	{
		P_UnsetThingPosition(thing);
		P_SetThingPosition(thing);

		if(fog)
		{
			mobj_t* telefog;

			telefog = P_SpawnMobj(oldx,
				oldy,
				oldfloorz + g_telefog_height,
				static_cast<MobjType>(g_mt_tfog));
			S_StartMobjSound(telefog, g_sfx_telept);
			telefog = P_SpawnMobj(thing->x,
				thing->y,
				thing->floorz + g_telefog_height,
				static_cast<MobjType>(g_mt_tfog));
			S_StartMobjSound(telefog, g_sfx_telept);
		}

		thing->PrevX = x;
		thing->PrevY = y;
		thing->PrevZ = z;

		return true;
	}
	else
	{
		thing->x = oldx;
		thing->y = oldy;
		thing->z = oldz;
		thing->floorz = oldfloorz;
		thing->ceilingz = oldceilingz;
		thing->dropoffz = olddropoffz;

		return false;
	}
}

void P_UnqualifiedMove(mobj_t* thing, fixed_t x, fixed_t y)
{
	sector_t* sector;

	P_UnsetThingPosition(thing);
	thing->x = x;
	thing->y = y;
	sector = R_PointInSector(thing->x, thing->y);
	thing->z = thing->floorz = sector->floorheight;
	thing->ceilingz = sector->ceilingheight;
	P_SetThingPosition(thing);
}

//
// P_TeleportMove
//

dboolean P_TeleportMove(mobj_t* thing, fixed_t x, fixed_t y, dboolean boss)
{
	int xl;
	int xh;
	int yl;
	int yh;
	int bx;
	int by;

	sector_t* newsec;

	/* killough 8/9/98: make telefragging more consistent, preserve compatibility */
	telefrag = !raven &&
		(thing->player || (!comp[std::to_underlying(CompOption::Telefrag)] ? boss : (gamemap == 30)));

	// kill anything occupying the position

	tmthing = thing;
	tmflags = thing->flags;

	tmx = x;
	tmy = y;

	tmbbox[std::to_underlying(BoxEdge::Top)] = WrappingAdd(y, tmthing->radius);
	tmbbox[std::to_underlying(BoxEdge::Bottom)] = WrappingSub(y, tmthing->radius);
	tmbbox[std::to_underlying(BoxEdge::Right)] = WrappingAdd(x, tmthing->radius);
	tmbbox[std::to_underlying(BoxEdge::Left)] = WrappingSub(x, tmthing->radius);

	newsec = R_PointInSector(x, y);
	ceilingline = nullptr;

	// The base floor/ceiling is from the sector
	// that contains the point.
	// Any contacted lines the step closer together
	// will adjust them.

	tmfloorz = tmdropoffz = newsec->floorheight;
	tmceilingz = newsec->ceilingheight;
	tmfloorpic = newsec->floorpic;

	validcount++;
	numspechit = 0;

	// stomp on any things contacted

	xl = P_GetSafeBlockX(WrappingSub(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Left)], bmaporgx), MaxRadius));
	xh = P_GetSafeBlockX(WrappingAdd(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Right)], bmaporgx), MaxRadius));
	yl = P_GetSafeBlockY(WrappingSub(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Bottom)], bmaporgy), MaxRadius));
	yh = P_GetSafeBlockY(WrappingAdd(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Top)], bmaporgy), MaxRadius));

	for(bx = xl; bx <= xh; bx++)
		for(by = yl; by <= yh; by++)
			if(!P_BlockThingsIterator(bx, by, PIT_StompThing))
				return false;

	// the move is ok,
	// so unlink from the old position & link into the new position

	P_UnsetThingPosition(thing);

	thing->floorz = tmfloorz;
	thing->ceilingz = tmceilingz;
	thing->dropoffz = tmdropoffz; // killough 11/98

	thing->x = x;
	thing->y = y;

	P_SetThingPosition(thing);

	thing->PrevX = x;
	thing->PrevY = y;
	thing->PrevZ = thing->floorz;

	return true;
}


//
// MOVEMENT ITERATOR FUNCTIONS
//

//                                                                  // phares
// PIT_CrossLine                                                    //   |
// Checks to see if a PE->LS trajectory line crosses a blocking     //   V
// line. Returns false if it does.
//
// tmbbox holds the bounding box of the trajectory. If that box
// does not touch the bounding box of the line in question,
// then the trajectory is not blocked. If the PE is on one side
// of the line and the LS is on the other side, then the
// trajectory is blocked.
//
// Currently this assumes an infinite line, which is not quite
// correct. A more correct solution would be to check for an
// intersection of the trajectory and the line, but that takes
// longer and probably really isn't worth the effort.
//

static // killough 3/26/98: make static
dboolean PIT_CrossLine(line_t* ld)
{
	if((ld->flags & LineFlag::TwoSided) == LineFlag{} ||
		(ld->flags & (LineFlag::Blocking | LineFlag::BlockMonsters)) != LineFlag{})
		if(!(tmbbox[std::to_underlying(BoxEdge::Left)] > ld->bbox[std::to_underlying(BoxEdge::Right)] ||
			tmbbox[std::to_underlying(BoxEdge::Right)] < ld->bbox[std::to_underlying(BoxEdge::Left)] ||
			tmbbox[std::to_underlying(BoxEdge::Top)] < ld->bbox[std::to_underlying(BoxEdge::Bottom)] ||
			tmbbox[std::to_underlying(BoxEdge::Bottom)] > ld->bbox[std::to_underlying(BoxEdge::Top)]))
			if(P_PointOnLineSide(pe_x, pe_y, ld) != P_PointOnLineSide(ls_x, ls_y, ld))
				return (false); // line blocks trajectory                   //   ^
	return (true);              // line doesn't block trajectory                    //   |
}                               // phares


/* killough 8/1/98: used to test intersection between thing and line
 * assuming NO movement occurs -- used to avoid sticky situations.
 */

static int untouched(line_t* ld)
{
	fixed_t x, y, tmbbox[4];
	return
		(tmbbox[std::to_underlying(BoxEdge::Right)] = WrappingAdd(x = tmthing->x, tmthing->radius)) <= ld->bbox[std::to_underlying(BoxEdge::Left)] ||
		(tmbbox[std::to_underlying(BoxEdge::Left)] = WrappingSub(x, tmthing->radius)) >= ld->bbox[std::to_underlying(BoxEdge::Right)] ||
		(tmbbox[std::to_underlying(BoxEdge::Top)] = WrappingAdd(y = tmthing->y, tmthing->radius)) <= ld->bbox[std::to_underlying(BoxEdge::Bottom)] ||
		(tmbbox[std::to_underlying(BoxEdge::Bottom)] = WrappingSub(y, tmthing->radius)) >= ld->bbox[std::to_underlying(BoxEdge::Top)] ||
		P_BoxOnLineSide(tmbbox, ld) != -1;
}

//
// PIT_CheckLine
// Adjusts tmfloorz and tmceilingz as lines are contacted
//

static void CheckForDamageSpecial(line_t* line, mobj_t* mo)
{
	int damage;

	// TODO: bouncing against a damage line
	// TODO: lost souls don't damage walls in gzdoom
	if(
		!line->health ||
		(mo->flags & (/* MF_SKULLFLY |*/ MobjFlag::Missile /*| MF_BOUNCES */)) == MobjFlag{} ||
		!mo->info->damage
	)
	{
		return;
	}

	damage = ((P_Random(RandomClass::Damage) % 8) + 1) * mo->info->damage;
	dsda_DamageLinedef(line, mo->target, damage);
}

static void CheckForPushSpecial(line_t* line, int side, mobj_t* mobj);

static // killough 3/26/98: make static
dboolean PIT_CheckLine(line_t* ld)
{
	dboolean rail = false;

	if(tmbbox[std::to_underlying(BoxEdge::Right)] <= ld->bbox[std::to_underlying(BoxEdge::Left)]
		|| tmbbox[std::to_underlying(BoxEdge::Left)] >= ld->bbox[std::to_underlying(BoxEdge::Right)]
		|| tmbbox[std::to_underlying(BoxEdge::Top)] <= ld->bbox[std::to_underlying(BoxEdge::Bottom)]
		|| tmbbox[std::to_underlying(BoxEdge::Bottom)] >= ld->bbox[std::to_underlying(BoxEdge::Top)])
		return true; // didn't hit it

	if(P_BoxOnLineSide(tmbbox, ld) != -1)
		return true; // didn't hit it

	// A line has been hit

	// The moving thing's destination position will cross the given line.
	// If this should not be allowed, return false.
	// If the line is special, keep track of it
	// to process later if the move is proven ok.
	// NOTE: specials are NOT sorted by order,
	// so two special lines that are only 8 pixels apart
	// could be crossed in either order.

	// killough 7/24/98: allow player to move out of 1s wall, to prevent sticking
	if(!ld->backsector) // one sided line
	{
		if(heretic)
		{
			if((tmthing->flags & MobjFlag::Missile) != MobjFlag{})
			{
				// Missiles can trigger impact specials
				if(ld->special)
				{
					P_AppendSpecHit(ld);
				}
			}
		}
		else if(map_format.hexen)
		{
			if((tmthing->flags2 & MobjFlag2::Blasted) != MobjFlag2{})
			{
				P_DamageMobj(tmthing, nullptr, nullptr, tmthing->info->mass >> 5);
			}
			CheckForPushSpecial(ld, 0, tmthing);
			CheckForDamageSpecial(ld, tmthing);
		}
		blockline = ld;
		return tmunstuck && !untouched(ld) &&
			FixedMul(tmx - tmthing->x, ld->dy) > FixedMul(tmy - tmthing->y, ld->dx);
	}

	// killough 8/10/98: allow bouncing objects to pass through as missiles
	if((tmthing->flags & (MobjFlag::Missile | MobjFlag::Bounces)) == MobjFlag{} ||
		(ld->flags & (LineFlag::BlockProjectiles | LineFlag::BlockEverything)) != LineFlag{})
	{
		if((ld->flags & LineFlag::JumpOver) != LineFlag{})
		{
			rail = true;
		}
		else
		{
			// explicitly blocking everything
			// or blocking player
			// or blocking projectile
			if(
				(ld->flags & LineFlag::Blocking) != LineFlag{} ||
				(mbf21 && tmthing->player && (ld->flags & LineFlag::BlockPlayers) != LineFlag{}) ||
				(tmthing->flags & (MobjFlag::Missile | MobjFlag::Bounces)) != MobjFlag{}
			)
			{
				if(map_format.hexen)
				{
					if((tmthing->flags2 & MobjFlag2::Blasted) != MobjFlag2{})
					{
						P_DamageMobj(tmthing, nullptr, nullptr, tmthing->info->mass >> 5);
					}
					CheckForPushSpecial(ld, 0, tmthing);
					CheckForDamageSpecial(ld, tmthing);
				}
				return tmunstuck && !untouched(ld); // killough 8/1/98: allow escape
			}

			// killough 8/9/98: monster-blockers don't affect friends
			if(
				!((tmthing->flags & MobjFlag::Friend) != MobjFlag{} || tmthing->player) &&
				(
					(ld->flags & LineFlag::BlockMonsters) != LineFlag{} ||
					(mbf21 && (ld->flags & LineFlag::BlockLandMonsters) != LineFlag{} && (tmthing->flags & MobjFlag::Float) == MobjFlag{}) ||
					((ld->flags & LineFlag::BlockFloaters) != LineFlag{} && (tmthing->flags & MobjFlag::Float) != MobjFlag{})
				) &&
				(!heretic || tmthing->type != MobjType::HereticPod)
			)
			{
				if((tmthing->flags2 & MobjFlag2::Blasted) != MobjFlag2{})
				{
					P_DamageMobj(tmthing, nullptr, nullptr, tmthing->info->mass >> 5);
				}
				return false; // block monsters only
			}
		}
	}

	// defines a 'window' from one sector to another across this line

	P_LineOpening(ld, tmthing);

	if(rail && line_opening.bottom == tmfloorz)
	{
		line_opening.bottom += (32 << FRACBITS);
	}

	// adjust floor & ceiling heights

	if(line_opening.top < tmceilingz)
	{
		tmceilingz = line_opening.top;
		ceilingline = ld;
		blockline = ld;
	}

	if(line_opening.bottom > tmfloorz)
	{
		tmfloorz = line_opening.bottom;
		floorline = ld; // killough 8/1/98: remember floor linedef
		blockline = ld;
	}

	if(line_opening.lowfloor < tmdropoffz)
		tmdropoffz = line_opening.lowfloor;

	// if contacted a special line, add it to the list
	if(ld->special)
		P_AppendSpecHit(ld);

	return true;
}

//
// PIT_CheckThing
//

static dboolean P_ProjectileImmune(mobj_t* target, mobj_t* source)
{
	return
		( // PG_GROUPLESS means no immunity, even to own species
			mobjinfo[std::to_underlying(target->type)].projectile_group != std::to_underlying(ProjectileGroup::Groupless) ||
			target == source
		) &&
		(
			( // target type has default behaviour, and things are the same type
				mobjinfo[std::to_underlying(target->type)].projectile_group == std::to_underlying(ProjectileGroup::Default) &&
				source->type == target->type
			) ||
			( // target type has special behaviour, and things have the same group
				mobjinfo[std::to_underlying(target->type)].projectile_group != std::to_underlying(ProjectileGroup::Default) &&
				mobjinfo[std::to_underlying(target->type)].projectile_group == mobjinfo[std::to_underlying(source->type)].projectile_group
			)
		);
}

static dboolean PIT_CheckThing(mobj_t* thing) // killough 3/26/98: make static
{
	fixed_t blockdist;
	int damage;

	// killough 11/98: add touchy things
	if((thing->flags & (MobjFlag::Solid | MobjFlag::Special | MobjFlag::Shootable | MobjFlag::Touchy)) == MobjFlag{})
		return true;

	blockdist = thing->radius + tmthing->radius;

	if(D_abs(thing->x - tmx) >= blockdist || D_abs(thing->y - tmy) >= blockdist)
		return true; // didn't hit it

	// killough 11/98:
	//
	// This test has less information content (it's almost always false), so it
	// should not be moved up to first, as it adds more overhead than it removes.

	// don't clip against self

	if(thing == tmthing)
		return true;

	if(map_format.hexen)
		BlockingMobj = thing;

	/* killough 11/98:
	*
	* TOUCHY flag, for mines or other objects which die on contact with solids.
	* If a solid object of a different type comes in contact with a touchy
	* thing, and the touchy thing is not the sole one moving relative to fixed
	* surroundings such as walls, then the touchy thing dies immediately.
	*/

	if((thing->flags & MobjFlag::Touchy) != MobjFlag{} &&                // touchy object
		(tmthing->flags & MobjFlag::Solid) != MobjFlag{} &&              // solid object touches it
		thing->health > 0 &&                      // touchy object is alive
		((thing->intflags & MobjIntFlag::Armed) != MobjIntFlag{} || // Thing is an armed mine
			sentient(thing)) &&                   // ... or a sentient thing
		(thing->type != tmthing->type ||          // only different species
			thing->type == g_mt_player) &&        // ... or different players
		thing->z + thing->height >= tmthing->z && // touches vertically
		tmthing->z + tmthing->height >= thing->z &&
		(std::to_underlying(thing->type) ^ std::to_underlying(MobjType::Pain)) |     // PEs and lost souls
		(std::to_underlying(tmthing->type) ^ std::to_underlying(MobjType::Skull)) && // are considered same
		(std::to_underlying(thing->type) ^ std::to_underlying(MobjType::Skull)) |    // (but Barons & Knights
		(std::to_underlying(tmthing->type) ^ std::to_underlying(MobjType::Pain)))    // are intentionally not)
	{
		P_DamageMobj(thing, nullptr, nullptr, thing->health); // kill object
		return true;
	}

	if((tmthing->flags2 & MobjFlag2::PassMobj) != MobjFlag2{})
	{
		// check if a mobj passed over/under another object
		if(raven)
		{
			if((tmthing->type == MobjType::HereticImp || tmthing->type == MobjType::HereticWizard)
				&& (thing->type == MobjType::HereticImp || thing->type == MobjType::HereticWizard))
			{
				// don't let imps/wizards fly over other imps/wizards
				return false;
			}

			if(tmthing->type == MobjType::HexenBishop && thing->type == MobjType::HexenBishop)
			{
				// don't let bishops fly over other bishops
				return false;
			}
		}

		if(
			(map_format.hexen
				? tmthing->z >= thing->z + thing->height
				: tmthing->z > thing->z + thing->height)
			&& (thing->flags & MobjFlag::Special) == MobjFlag{}
		)
		{
			return (true);
		}
		else if(
			(map_format.zdoom
				? tmthing->z + tmthing->height <= thing->z
				: tmthing->z + tmthing->height < thing->z)
			&& (thing->flags & MobjFlag::Special) == MobjFlag{})
		{
			// under thing
			return (true);
		}
	}

	// check for skulls slamming into things

	if((tmthing->flags & MobjFlag::SkullFly) != MobjFlag{})
	{
		// A flying skull is smacking something.
		// Determine damage amount, and the skull comes to a dead stop.

		StateId new_state;
		int damage;

		if(hexen)
		{
			if(tmthing->type == MobjType::HexenMinotaur)
			{
				// Slamming minotaurs shouldn't move non-creatures
				if((thing->flags & MobjFlag::CountKill) == MobjFlag{})
				{
					return (false);
				}
			}
			else if(tmthing->type == MobjType::HexenHolyFx)
			{
				if((thing->flags & MobjFlag::Shootable) != MobjFlag{} && thing != tmthing->target)
				{
					if(netgame && !deathmatch && thing->player)
					{
						// don't attack other co-op players
						return true;
					}
					if((thing->flags2 & MobjFlag2::Reflective) != MobjFlag2{}
						&& (thing->player || (thing->flags2 & MobjFlag2::Boss) != MobjFlag2{}))
					{
						P_SetTarget(&tmthing->special1.m, tmthing->target);
						P_SetTarget(&tmthing->target, thing);
						return true;
					}
					if((thing->flags & MobjFlag::CountKill) != MobjFlag{} || thing->player)
					{
						P_SetTarget(&tmthing->special1.m, thing);
					}
					if(P_Random(RandomClass::Hexen) < 96)
					{
						damage = 12;
						if(thing->player || (thing->flags2 & MobjFlag2::Boss) != MobjFlag2{})
						{
							damage = 3;
							// ghost burns out faster when attacking players/bosses
							tmthing->health -= 6;
						}
						P_DamageMobj(thing, tmthing, tmthing->target, damage);
						if(P_Random(RandomClass::Hexen) < 128)
						{
							P_SpawnMobj(tmthing->x, tmthing->y, tmthing->z,
								MobjType::HexenHolyPuff);
							S_StartMobjSound(tmthing, SfxId::HexenSpiritAttack);
							if((thing->flags & MobjFlag::CountKill) != MobjFlag{} && P_Random(RandomClass::Hexen) < 128
								&& !S_GetSoundPlayingInfo(thing, SfxId::HexenPuppybeat))
							{
								if((thing->type == MobjType::HexenCentaur) ||
									(thing->type == MobjType::HexenCentaurleader) ||
									(thing->type == MobjType::HexenEttin))
								{
									S_StartMobjSound(thing, SfxId::HexenPuppybeat);
								}
							}
						}
					}
					if(thing->health <= 0)
					{
						tmthing->special1.i = 0;
						P_SetTarget(&tmthing->special1.m, nullptr);
					}
				}
				return true;
			}
		}

		damage = ((P_Random(RandomClass::Skullfly) % 8) + 1) * tmthing->info->damage;

		P_DamageMobj(thing, tmthing, tmthing, damage);

		tmthing->flags -= MobjFlag::SkullFly;
		tmthing->momx = tmthing->momy = tmthing->momz = 0;

		if(raven)
			new_state = tmthing->info->seestate;
		else
			new_state = tmthing->info->spawnstate;

		P_SetMobjState(tmthing, static_cast<StateId>(new_state));

		return false; // stop moving
	}

	// Check for blasted thing running into another
	if((tmthing->flags2 & MobjFlag2::Blasted) != MobjFlag2{} && (thing->flags & MobjFlag::Shootable) != MobjFlag{})
	{
		if((thing->flags2 & MobjFlag2::Boss) == MobjFlag2{} && (thing->flags & MobjFlag::CountKill) != MobjFlag{})
		{
			thing->momx += tmthing->momx;
			thing->momy += tmthing->momy;
			if((thing->momx + thing->momy) > 3 * FRACUNIT)
			{
				damage = (tmthing->info->mass / 100) + 1;
				P_DamageMobj(thing, tmthing, tmthing, damage);
				damage = (thing->info->mass / 100) + 1;
				P_DamageMobj(tmthing, thing, thing, damage >> 2);
			}
			return (false);
		}
	}

	// missiles can hit other things
	// killough 8/10/98: bouncing non-solid things can hit other things too

	if((tmthing->flags & MobjFlag::Missile) != MobjFlag{} ||
		((tmthing->flags & MobjFlag::Bounces) != MobjFlag{} && (tmthing->flags & MobjFlag::Solid) == MobjFlag{}))
	{
		// Check for a non-shootable mobj
		if((thing->flags2 & MobjFlag2::NonShootable) != MobjFlag2{})
		{
			return true;
		}

		// Check for passing through a ghost
		if((thing->flags & MobjFlag::Shadow) != MobjFlag{} && (tmthing->flags2 & MobjFlag2::ThruGhost) != MobjFlag2{})
		{
			return (true);
		}

		// see if it went over / under

		if(tmthing->z > thing->z + thing->height)
			return true; // overhead

		if(tmthing->z + tmthing->height < thing->z)
			return true; // underneath

		if(hexen)
		{
			if((tmthing->flags2 & MobjFlag2::FloorBounce) != MobjFlag2{})
			{
				if(tmthing->target == thing || (thing->flags & MobjFlag::Solid) == MobjFlag{})
				{
					return true;
				}
				else
				{
					return false;
				}
			}

			if(tmthing->type == MobjType::HexenLightningFloor
				|| tmthing->type == MobjType::HexenLightningCeiling)
			{
				if((thing->flags & MobjFlag::Shootable) != MobjFlag{} && thing != tmthing->target)
				{
					if(thing->info->mass != INT_MAX)
					{
						thing->momx += tmthing->momx >> 4;
						thing->momy += tmthing->momy >> 4;
					}
					if((!thing->player && (thing->flags2 & MobjFlag2::Boss) == MobjFlag2{})
						|| !(leveltime & 1))
					{
						if(thing->type == MobjType::HexenCentaur
							|| thing->type == MobjType::HexenCentaurleader)
						{
							// Lightning does more damage to centaurs
							P_DamageMobj(thing, tmthing, tmthing->target, 9);
						}
						else
						{
							P_DamageMobj(thing, tmthing, tmthing->target, 3);
						}
						if(!(S_GetSoundPlayingInfo(tmthing,
							SfxId::HexenMageLightningZap)))
						{
							S_StartMobjSound(tmthing, SfxId::HexenMageLightningZap);
						}
						if((thing->flags & MobjFlag::CountKill) != MobjFlag{} && P_Random(RandomClass::Hexen) < 64
							&& !S_GetSoundPlayingInfo(thing, SfxId::HexenPuppybeat))
						{
							if((thing->type == MobjType::HexenCentaur) ||
								(thing->type == MobjType::HexenCentaurleader) ||
								(thing->type == MobjType::HexenEttin))
							{
								S_StartMobjSound(thing, SfxId::HexenPuppybeat);
							}
						}
					}
					tmthing->health--;
					if(tmthing->health <= 0 || thing->health <= 0)
					{
						return false;
					}
					if(tmthing->type == MobjType::HexenLightningFloor)
					{
						if(tmthing->special2.m
							&& !tmthing->special2.m->special1.m)
						{
							P_SetTarget(&tmthing->special2.m->special1.m, thing);
						}
					}
					else if(!tmthing->special1.m)
					{
						P_SetTarget(&tmthing->special1.m, thing);
					}
				}
				return true; // lightning zaps through all sprites
			}
			else if(tmthing->type == MobjType::HexenLightningZap)
			{
				mobj_t* lmo;

				if((thing->flags & MobjFlag::Shootable) != MobjFlag{} && thing != tmthing->target)
				{
					lmo = tmthing->special2.m;
					if(lmo)
					{
						if(lmo->type == MobjType::HexenLightningFloor)
						{
							if(lmo->special2.m
								&& !lmo->special2.m->special1.m)
							{
								P_SetTarget(&lmo->special2.m->special1.m, thing);
							}
						}
						else if(!lmo->special1.m)
						{
							P_SetTarget(&lmo->special1.m, thing);
						}
						if(!(leveltime & 3))
						{
							lmo->health--;
						}
					}
				}
			}
			else if(tmthing->type == MobjType::HexenMstaffFx2 && thing != tmthing->target)
			{
				if(!thing->player && (thing->flags2 & MobjFlag2::Boss) == MobjFlag2{})
				{
					switch(thing->type)
					{
						case MobjType::HexenFighterBoss: // these not flagged boss
						case MobjType::HexenClericBoss:  // so they can be blasted
						case MobjType::HexenMageBoss:
							break;
						default:
							P_DamageMobj(thing, tmthing, tmthing->target, 10);
							return true;
							break;
					}
				}
			}
		}

		if(tmthing->target && P_ProjectileImmune(thing, tmthing->target))
		{
			if(thing == tmthing->target)
				return true; // Don't hit self.
			else
				// e6y: Dehacked support - monsters infight
				if(thing->type != g_mt_player && !monsters_infight) // Explode, but do no damage.
					return false;                                   // Let players missile other players.
		}

		// killough 8/10/98: if moving thing is not a missile, no damage
		// is inflicted, and momentum is reduced if object hit is solid.

		if((tmthing->flags & MobjFlag::Missile) == MobjFlag{})
		{
			if((thing->flags & MobjFlag::Solid) == MobjFlag{})
			{
				return true;
			}
			else
			{
				tmthing->momx = -tmthing->momx;
				tmthing->momy = -tmthing->momy;
				if((tmthing->flags & MobjFlag::NoGravity) == MobjFlag{})
				{
					tmthing->momx >>= 2;
					tmthing->momy >>= 2;
				}
				return false;
			}
		}

		if((thing->flags & MobjFlag::Shootable) == MobjFlag{})
			return (thing->flags & MobjFlag::Solid) == MobjFlag{}; // didn't do any damage

		if((tmthing->flags2 & MobjFlag2::Rip) != MobjFlag2{})
		{
			if(raven)
			{
				if((thing->flags & MobjFlag::NoBlood) == MobjFlag{} &&
					(thing->flags2 & MobjFlag2::Reflective) == MobjFlag2{} &&
					(thing->flags2 & MobjFlag2::Invulnerable) == MobjFlag2{})
				{
					// Ok to spawn some blood
					P_RipperBlood(tmthing, thing);
				}
				if(heretic) S_StartMobjSound(tmthing, SfxId::HereticRipslop);
				damage = ((P_Random(RandomClass::Heretic) & 3) + 2) * tmthing->damage;
			}
			else
			{
				damage = ((P_Random(RandomClass::Mbf21) & 3) + 2) * tmthing->info->damage;
				if((thing->flags & MobjFlag::NoBlood) == MobjFlag{})
					P_SpawnBlood(tmthing->x, tmthing->y, tmthing->z, damage, thing);
				if(tmthing->info->ripsound != SfxId::None)
					S_StartMobjSound(tmthing, tmthing->info->ripsound);
			}

			P_DamageMobj(thing, tmthing, tmthing->target, damage);
			if((thing->flags2 & MobjFlag2::Pushable) != MobjFlag2{} && (tmthing->flags2 & MobjFlag2::CannotPush) == MobjFlag2{})
			{
				// Push thing
				thing->momx += tmthing->momx >> 2;
				thing->momy += tmthing->momy >> 2;
			}
			numspechit = 0;
			return (true);
		}

		// damage / explode

		damage = raven ? tmthing->damage : tmthing->info->damage;
		damage = ((P_Random(RandomClass::Damage) % 8) + 1) * damage;
		if(
			raven &&
			damage &&
			(thing->flags & MobjFlag::NoBlood) == MobjFlag{} &&
			(thing->flags2 & MobjFlag2::Reflective) == MobjFlag2{} &&
			(thing->flags2 & MobjFlag2::Invulnerable) == MobjFlag2{} &&
			!(tmthing->type == MobjType::HexenTelotherFx1) &&
			!(tmthing->type == MobjType::HexenTelotherFx2) &&
			!(tmthing->type == MobjType::HexenTelotherFx3) &&
			!(tmthing->type == MobjType::HexenTelotherFx4) &&
			!(tmthing->type == MobjType::HexenTelotherFx5) &&
			P_Random(RandomClass::Heretic) < 192
		)
		{
			P_BloodSplatter(tmthing->x, tmthing->y, tmthing->z, thing);
		}
		if(!raven || damage)
			P_DamageMobj(thing, tmthing, tmthing->target, damage);

		// don't traverse any more
		return false;
	}

	if((thing->flags2 & MobjFlag2::Pushable) != MobjFlag2{} && (tmthing->flags2 & MobjFlag2::CannotPush) == MobjFlag2{})
	{
		// Push thing
		thing->momx += tmthing->momx >> 2;
		thing->momy += tmthing->momy >> 2;
	}

	// check for special pickup

	if((thing->flags & MobjFlag::Special) != MobjFlag{})
	{
		MobjFlag solid = thing->flags & MobjFlag::Solid;
		if((tmthing->flags & MobjFlag::Pickup) != MobjFlag{})           // hexen_note: can probably use tmflags here?
			P_TouchSpecialThing(thing, tmthing); // can remove thing
		return solid == MobjFlag{};
	}

	// RjY
	// comperr_hangsolid, an attempt to handle blocking hanging bodies
	// A solid hanging body will allow sufficiently small things underneath it.
	if(comperr(CompError::HangSolid) &&
		(thing->flags & (MobjFlag::Solid | MobjFlag::SpawnCeiling)) == (MobjFlag::Solid | MobjFlag::SpawnCeiling) // solid and hanging
		// both bits should be set
		&& tmthing->z + tmthing->height <= thing->z)      // head height <= base
	// top of thing trying to move under the body <= bottom of body
	{
		tmceilingz = thing->z; // pretend ceiling height is at body's base
		return true;
	}

	// killough 3/16/98: Allow non-solid moving objects to move through solid
	// ones, by allowing the moving thing (tmthing) to move if it's non-solid,
	// despite another solid thing being in the way.
	// killough 4/11/98: Treat no-clipping things as not blocking
	// ...but not in demo_compatibility mode

	// e6y
	// Correction of wrong return value with demo_compatibility.
	// There is no more synch on http://www.doomworld.com/sda/dwdemo/w303-115.zip
	// (with correction in setMobjInfoValue)
	if(demo_compatibility && !prboom_comp[std::to_underlying(PrboomComp::TreatNoClippingThingsAsNotBlocking)].state)
		return (thing->flags & MobjFlag::Solid) == MobjFlag{};
	else
		return !(((thing->flags & MobjFlag::Solid) != MobjFlag{} && (thing->flags & MobjFlag::NoClip) == MobjFlag{})
			&& ((tmthing->flags & MobjFlag::Solid) != MobjFlag{} || demo_compatibility));

	// return !(thing->flags & MF_SOLID);   // old code -- killough
}

// This routine checks for Lost Souls trying to be spawned      // phares
// across 1-sided lines, impassible lines, or "monsters can't   //   |
// cross" lines. Draw an imaginary line between the PE          //   V
// and the new Lost Soul spawn spot. If that line crosses
// a 'blocking' line, then disallow the spawn. Only search
// lines in the blocks of the blockmap where the bounding box
// of the trajectory line resides. Then check bounding box
// of the trajectory vs. the bounding box of each blocking
// line to see if the trajectory and the blocking line cross.
// Then check the PE and LS to see if they're on different
// sides of the blocking line. If so, return true, otherwise
// false.

dboolean Check_Sides(mobj_t* actor, int x, int y)
{
	int bx, by, xl, xh, yl, yh;

	pe_x = actor->x;
	pe_y = actor->y;
	ls_x = x;
	ls_y = y;

	// Here is the bounding box of the trajectory

	tmbbox[std::to_underlying(BoxEdge::Left)] = pe_x < x ? pe_x : x;
	tmbbox[std::to_underlying(BoxEdge::Right)] = pe_x > x ? pe_x : x;
	tmbbox[std::to_underlying(BoxEdge::Top)] = pe_y > y ? pe_y : y;
	tmbbox[std::to_underlying(BoxEdge::Bottom)] = pe_y < y ? pe_y : y;

	// Determine which blocks to look in for blocking lines

	xl = P_GetSafeBlockX(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Left)], bmaporgx));
	xh = P_GetSafeBlockX(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Right)], bmaporgx));
	yl = P_GetSafeBlockY(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Bottom)], bmaporgy));
	yh = P_GetSafeBlockY(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Top)], bmaporgy));

	// xl->xh, yl->yh determine the mapblock set to search

	validcount++; // prevents checking same line twice
	for(bx = xl; bx <= xh; bx++)
		for(by = yl; by <= yh; by++)
			if(!P_BlockLinesIterator(bx, by, PIT_CrossLine))
				return true; //   ^
	return (false);          //   |
}                            // phares

//
// MOVEMENT CLIPPING
//

//
// P_CheckPosition
// This is purely informative, nothing is modified
// (except things picked up).
//
// in:
//  a mobj_t (can be valid or invalid)
//  a position to be checked
//   (doesn't need to be related to the mobj_t->x,y)
//
// during:
//  special things are touched if MF_PICKUP
//  early out on solid lines?
//
// out:
//  newsubsec
//  floorz
//  ceilingz
//  tmdropoffz
//   the lowest point contacted
//   (monsters won't move to a dropoff)
//  speciallines[]
//  numspeciallines
//

dboolean P_CheckPosition(mobj_t* thing, fixed_t x, fixed_t y)
{
	int xl;
	int xh;
	int yl;
	int yh;
	int bx;
	int by;
	sector_t* newsec;

	tmthing = thing;
	tmflags = thing->flags;

	tmx = x;
	tmy = y;

	tmbbox[std::to_underlying(BoxEdge::Top)] = WrappingAdd(y, tmthing->radius);
	tmbbox[std::to_underlying(BoxEdge::Bottom)] = WrappingSub(y, tmthing->radius);
	tmbbox[std::to_underlying(BoxEdge::Right)] = WrappingAdd(x, tmthing->radius);
	tmbbox[std::to_underlying(BoxEdge::Left)] = WrappingSub(x, tmthing->radius);

	newsec = R_PointInSector(x, y);
	floorline = blockline = ceilingline = nullptr; // killough 8/1/98

	// Whether object can get out of a sticky situation:
	tmunstuck = thing->player &&      /* only players */
		thing->player->mo == thing && /* not voodoo dolls */
		mbf_features;                 /* not under old demos */

	// The base floor / ceiling is from the sector
	// that contains the point.
	// Any contacted lines the step closer together
	// will adjust them.

	tmfloorz = tmdropoffz = newsec->floorheight;
	tmceilingz = newsec->ceilingheight;
	tmfloorpic = newsec->floorpic;
	validcount++;
	numspechit = 0;

	if((tmflags & MobjFlag::NoClip) != MobjFlag{} && (!hexen || (tmflags & MobjFlag::SkullFly) == MobjFlag{}))
		return true;

	// Check things first, possibly picking things up.
	// The bounding box is extended by MaxRadius
	// because mobj_ts are grouped into mapblocks
	// based on their origin point, and can overlap
	// into adjacent blocks by up to MaxRadius units.

	xl = P_GetSafeBlockX(WrappingSub(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Left)], bmaporgx), MaxRadius));
	xh = P_GetSafeBlockX(WrappingAdd(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Right)], bmaporgx), MaxRadius));
	yl = P_GetSafeBlockY(WrappingSub(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Bottom)], bmaporgy), MaxRadius));
	yh = P_GetSafeBlockY(WrappingAdd(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Top)], bmaporgy), MaxRadius));

	BlockingMobj = nullptr;

	for(bx = xl; bx <= xh; bx++)
		for(by = yl; by <= yh; by++)
			if(!P_BlockThingsIterator(bx, by, PIT_CheckThing))
				return false;

	if(hexen && (tmflags & MobjFlag::NoClip) != MobjFlag{})
	{
		return true;
	}

	BlockingMobj = nullptr;

	// check lines

	xl = P_GetSafeBlockX(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Left)], bmaporgx));
	xh = P_GetSafeBlockX(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Right)], bmaporgx));
	yl = P_GetSafeBlockY(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Bottom)], bmaporgy));
	yh = P_GetSafeBlockY(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Top)], bmaporgy));

	// Fixes a vanilla bug where this is incremented in the wrong place
	// Prevents edge cases where lines aren't checked when they should be
	if(mbf21)
	{
		validcount++;
	}

	for(bx = xl; bx <= xh; bx++)
		for(by = yl; by <= yh; by++)
			if(!P_BlockLinesIterator(bx, by, PIT_CheckLine))
				return false; // doesn't fit

	return true;
}

void P_AdjustZLimits(mobj_t* thing)
{
	int xl, xh;
	int yl, yh;
	int bx, by;
	fixed_t bbox[4];

	bbox[std::to_underlying(BoxEdge::Top)] = WrappingAdd(thing->y, thing->radius);
	bbox[std::to_underlying(BoxEdge::Bottom)] = WrappingSub(thing->y, thing->radius);
	bbox[std::to_underlying(BoxEdge::Right)] = WrappingAdd(thing->x, thing->radius);
	bbox[std::to_underlying(BoxEdge::Left)] = WrappingSub(thing->x, thing->radius);

	validcount++;

	xl = P_GetSafeBlockX(WrappingSub(bbox[std::to_underlying(BoxEdge::Left)], bmaporgx));
	xh = P_GetSafeBlockX(WrappingSub(bbox[std::to_underlying(BoxEdge::Right)], bmaporgx));
	yl = P_GetSafeBlockY(WrappingSub(bbox[std::to_underlying(BoxEdge::Bottom)], bmaporgy));
	yh = P_GetSafeBlockY(WrappingSub(bbox[std::to_underlying(BoxEdge::Top)], bmaporgy));

	for(bx = xl; bx <= xh; ++bx)
		for(by = yl; by <= yh; ++by)
		{
			int offset;
			const int* list;

			if(bx < 0 || by < 0 || bx >= bmapwidth || by >= bmapheight)
				continue;

			offset = by * bmapwidth + bx;
			offset = *(blockmap + offset);
			list = blockmaplump + offset;

			if(skipblstart)
				list++;

			for(; *list != -1; list++)
			{
				line_t* ld;

				ld = &lines[*list];
				if(ld->validcount == validcount)
					continue; // line has already been checked
				ld->validcount = validcount;

				if(bbox[std::to_underlying(BoxEdge::Right)] <= ld->bbox[std::to_underlying(BoxEdge::Left)]
					|| bbox[std::to_underlying(BoxEdge::Left)] >= ld->bbox[std::to_underlying(BoxEdge::Right)]
					|| bbox[std::to_underlying(BoxEdge::Top)] <= ld->bbox[std::to_underlying(BoxEdge::Bottom)]
					|| bbox[std::to_underlying(BoxEdge::Bottom)] >= ld->bbox[std::to_underlying(BoxEdge::Top)])
					continue; // didn't hit it

				if(P_BoxOnLineSide(bbox, ld) != -1)
					continue; // didn't hit it

				if(!ld->backsector || !ld->frontsector || (ld->flags & LineFlag::MidTex3D) == LineFlag{})
					continue; // not relevant

				P_LineOpening(ld, thing);

				if(line_opening.bottom > thing->floorz)
					thing->floorz = line_opening.bottom;

				if(line_opening.top < thing->ceilingz)
					thing->ceilingz = line_opening.top;
			}
		}
}

//
// P_TryMove
// Attempt to move to a new position,
// crossing special lines unless MF_TELEPORT is set.
//

static dboolean Hexen_P_TryMove(mobj_t* thing, fixed_t x, fixed_t y);

void P_CheckCompatibleImpact(mobj_t* thing)
{
	// nothing in doom
}

void P_CheckHereticImpact(mobj_t* thing)
{
	int i;

	if(!numspechit || (thing->flags & MobjFlag::Missile) == MobjFlag{} || !thing->target || !thing->target->player)
	{
		return;
	}

	for(i = numspechit - 1; i >= 0; i--)
	{
		map_format.shoot_special_line(thing->target, spechit[i]);
	}
}

void P_CheckZDoomImpact(mobj_t* thing)
{
	if((thing->flags & (MobjFlag::Teleport | MobjFlag::NoClip)) == MobjFlag{})
	{
		int i, side;
		line_t* ld;

		if((tmthing->flags2 & MobjFlag2::Blasted) != MobjFlag2{})
		{
			P_DamageMobj(tmthing, nullptr, nullptr, tmthing->info->mass >> 5);
		}

		for(i = numspechit - 1; i >= 0; i--)
		{
			// see if the line was crossed
			ld = spechit[i];
			side = P_PointOnLineSide(thing->x, thing->y, ld);
			CheckForPushSpecial(ld, side, thing);
			CheckForDamageSpecial(ld, tmthing);
		}
	}
}

void P_IterateCompatibleSpecHit(mobj_t* thing, fixed_t oldx, fixed_t oldy)
{
	while(numspechit--)
		if(spechit[numspechit]->special) // see if the line was crossed
		{
			int oldside = P_PointOnLineSide(oldx, oldy, spechit[numspechit]);
			if(oldside != P_PointOnLineSide(thing->x, thing->y, spechit[numspechit]))
				map_format.cross_special_line(spechit[numspechit], oldside, thing, false);
		}

	// There are checks elsewhere for numspechit == 0, so we don't want to
	// leave numspechit == -1.
	numspechit = 0;
}

void P_IterateZDoomSpecHit(mobj_t* thing, fixed_t oldx, fixed_t oldy)
{
	// In hexen format, crossing a special line can trigger a missile spawn,
	//   which will trigger a check that resets numspechit.
	// We must store the index separately in order to check everything
	int tempnumspechit = numspechit;

	while(tempnumspechit--)
		if(spechit[tempnumspechit]->special) // see if the line was crossed
		{
			int oldside = P_PointOnLineSide(oldx, oldy, spechit[tempnumspechit]);
			if(oldside != P_PointOnLineSide(thing->x, thing->y, spechit[tempnumspechit]))
				map_format.cross_special_line(spechit[tempnumspechit], oldside, thing, false);
		}
}

dboolean P_TryMove(mobj_t* thing, fixed_t x, fixed_t y,
	dboolean dropoff) // killough 3/15/98: allow dropoff as option
{
	fixed_t oldx;
	fixed_t oldy;

	if(map_trail_mode == MapTrailMode::IncludeCollisions &&
		thing->player && thing->player->mo == thing)
	{
		AM_updatePlayerTrail(x, y);
	}

	if(hexen) return Hexen_P_TryMove(thing, x, y);

	felldown = floatok = false; // killough 11/98

	if(!P_CheckPosition(thing, x, y))
	{
		// Solid wall or thing
		if(heretic || !BlockingMobj || BlockingMobj->player || !thing->player)
			map_format.check_impact(thing);
		return false;
	}

	if((thing->flags & MobjFlag::NoClip) == MobjFlag{})
	{
		if((thing->flags & MobjFlag::Fly) != MobjFlag{})
		{
			// When flying, slide up or down blocking lines until the actor
			// is not blocked.
			if(thing->z + thing->height > tmceilingz)
			{
				thing->momz = -8 * FRACUNIT;
				return false;
			}
			else if(thing->z < tmfloorz && tmfloorz - tmdropoffz > 24 * FRACUNIT)
			{
				thing->momz = 8 * FRACUNIT;
				return false;
			}
		}
		// killough 7/26/98: reformatted slightly
		// killough 8/1/98: Possibly allow escape if otherwise stuck

		if(
			tmceilingz - tmfloorz < thing->height || // doesn't fit
			// mobj must lower to fit
			(
				floatok = true,
				(thing->flags & MobjFlag::Teleport) == MobjFlag{} &&
				tmceilingz - thing->z < thing->height &&
				(thing->flags & MobjFlag::Fly) == MobjFlag{} &&
				(thing->flags2 & MobjFlag2::Fly) == MobjFlag2{}
			)
		)
		{
			map_format.check_impact(thing);
			return tmunstuck
				&& !(ceilingline && untouched(ceilingline))
				&& !(floorline && untouched(floorline));
		}

		if((thing->flags2 & MobjFlag2::Fly) != MobjFlag2{})
		{
			if(thing->z + thing->height > tmceilingz)
			{
				thing->momz = -8 * FRACUNIT;
				map_format.check_impact(thing);
				return false;
			}
			else if(thing->z < tmfloorz
				&& tmfloorz - tmdropoffz > 24 * FRACUNIT)
			{
				thing->momz = 8 * FRACUNIT;
				map_format.check_impact(thing);
				return false;
			}
		}

		if(
			(thing->flags & MobjFlag::Teleport) == MobjFlag{} &&
			(!heretic || thing->type != MobjType::HereticMntrfx2) &&
			tmfloorz - thing->z > 24 * FRACUNIT
		)
		{
			dsda_WatchLedgeImpact(thing, tmfloorz);

			map_format.check_impact(thing);
			return tmunstuck
				&& !(ceilingline && untouched(ceilingline))
				&& !(floorline && untouched(floorline));
		}

		if(heretic && tmfloorz > thing->z)
		{
			map_format.check_impact(thing);
		}

		/* killough 3/15/98: Allow certain objects to drop off
		* killough 7/24/98, 8/1/98:
		* Prevent monsters from getting stuck hanging off ledges
		* killough 10/98: Allow dropoffs in controlled circumstances
		* killough 11/98: Improve symmetry of clipping on stairs
		*/
		if((thing->flags & (MobjFlag::DropOff | MobjFlag::Float)) == MobjFlag{})
		{
			dboolean ledgeblock = comp[std::to_underlying(CompOption::LedgeBlock)] &&
				!(mbf21 && (thing->intflags & MobjIntFlag::Scrolling) != MobjIntFlag{});

			if(comp[std::to_underlying(CompOption::DropOff)] || ledgeblock)
			{
				// e6y
				// Fix demosync bug in mbf compatibility mode
				// There is no more desync on v2-2822.lmp/vrack2.wad
				// -force_no_dropoff command-line switch is for mbf_compatibility demos
				// recorded with prboom 2.2.2 - 2.4.7
				// Links:
				// http://competn.doom2.net/pub/sda/t-z/v2-2822.zip
				// http://www.doomworld.com/idgames/index.php?id=11138
				if(
					(
						ledgeblock ||
						!dropoff ||
						(
							!prboom_comp[std::to_underlying(PrboomComp::NoDropoff)].state &&
							mbf_features &&
							compatibility_level <= CompLevel::Prboom2
						)
					) &&
					(tmfloorz - tmdropoffz > 24 * FRACUNIT)
				)
					return false; // don't stand over a dropoff
			}
			else if(!dropoff || (dropoff == 2 && // large jump down (e.g. dogs)
				(tmfloorz - tmdropoffz > 128 * FRACUNIT ||
					!thing->target || thing->target->z > tmdropoffz)))
			{
				if(!monkeys || !mbf_features
					? tmfloorz - tmdropoffz > 24 * FRACUNIT
					: thing->floorz - tmfloorz > 24 * FRACUNIT ||
					thing->dropoffz - tmdropoffz > 24 * FRACUNIT)
					return false;
			}
			else
			{
				/* dropoff allowed -- check for whether it fell more than 24 */
				felldown = (thing->flags & MobjFlag::NoGravity) == MobjFlag{} && thing->z - tmfloorz > 24 * FRACUNIT;
			}
		}

		if((thing->flags & MobjFlag::Bounces) != MobjFlag{} && // killough 8/13/98
			(thing->flags & (MobjFlag::Missile | MobjFlag::NoGravity)) == MobjFlag{} &&
			!sentient(thing) && tmfloorz - thing->z > 16 * FRACUNIT)
			return false; // too big a step up for bouncers under gravity

		// killough 11/98: prevent falling objects from going up too many steps
		if((thing->intflags & MobjIntFlag::Falling) != MobjIntFlag{} && tmfloorz - thing->z >
			FixedMul(thing->momx, thing->momx) + FixedMul(thing->momy, thing->momy))
			return false;
	}

	// the move is ok,
	// so unlink from the old position and link into the new position

	P_UnsetThingPosition(thing);

	oldx = thing->x;
	oldy = thing->y;
	thing->floorz = tmfloorz;
	thing->ceilingz = tmceilingz;
	thing->dropoffz = tmdropoffz; // killough 11/98: keep track of dropoffs
	thing->x = x;
	thing->y = y;

	P_SetThingPosition(thing);

	if((thing->flags2 & MobjFlag2::FootClip) != MobjFlag2{}
		&& P_GetThingFloorType(thing) != FloorType::Solid)
	{
		thing->flags2 |= MobjFlag2::FeetAreClipped;
	}
	else if((thing->flags2 & MobjFlag2::FeetAreClipped) != MobjFlag2{})
	{
		thing->flags2 -= MobjFlag2::FeetAreClipped;
	}

	if(map_trail_mode == MapTrailMode::IgnoreCollisions &&
		thing->player && thing->player->mo == thing)
	{
		AM_updatePlayerTrail(x, y);
	}

	// if any special lines were hit, do the effect

	if((thing->flags & (MobjFlag::Teleport | MobjFlag::NoClip)) == MobjFlag{})
	{
		map_format.iterate_spechit(thing, oldx, oldy);
	}

	return true;
}

/*
 * killough 9/12/98:
 *
 * Apply "torque" to objects hanging off of ledges, so that they
 * fall off. It's not really torque, since Doom has no concept of
 * rotation, but it's a convincing effect which avoids anomalies
 * such as lifeless objects hanging more than halfway off of ledges,
 * and allows objects to roll off of the edges of moving lifts, or
 * to slide up and then back down stairs, or to fall into a ditch.
 * If more than one linedef is contacted, the effects are cumulative,
 * so balancing is possible.
 */

static dboolean PIT_ApplyTorque(line_t* ld)
{
	if(ld->backsector &&      // If thing touches two-sided pivot linedef
		(ld->dx || ld->dy) && // Torque is undefined if the line has no length
		tmbbox[std::to_underlying(BoxEdge::Right)] > ld->bbox[std::to_underlying(BoxEdge::Left)] &&
		tmbbox[std::to_underlying(BoxEdge::Left)] < ld->bbox[std::to_underlying(BoxEdge::Right)] &&
		tmbbox[std::to_underlying(BoxEdge::Top)] > ld->bbox[std::to_underlying(BoxEdge::Bottom)] &&
		tmbbox[std::to_underlying(BoxEdge::Bottom)] < ld->bbox[std::to_underlying(BoxEdge::Top)] &&
		P_BoxOnLineSide(tmbbox, ld) == -1)
	{
		mobj_t* mo = tmthing;

		fixed_t dist = // lever arm
			+(ld->dx >> FRACBITS) * (mo->y >> FRACBITS)
			- (ld->dy >> FRACBITS) * (mo->x >> FRACBITS)
			- (ld->dx >> FRACBITS) * (ld->v1->y >> FRACBITS)
			+ (ld->dy >> FRACBITS) * (ld->v1->x >> FRACBITS);

		if(dist < 0
			? // dropoff direction
			ld->frontsector->floorheight < mo->z &&
			ld->backsector->floorheight >= mo->z
			: ld->backsector->floorheight < mo->z &&
			ld->frontsector->floorheight >= mo->z)
		{
			/* At this point, we know that the object straddles a two-sided
			* linedef, and that the object's center of mass is above-ground.
			*/

			fixed_t x = D_abs(ld->dx), y = D_abs(ld->dy);

			if(y > x)
			{
				fixed_t t = x;
				x = y;
				y = t;
			}

			y = finesine[(tantoangle[FixedDiv(y, x) >> DBits] + Angle90) >> AngleToFineShift];

			/* Momentum is proportional to distance between the
			* object's center of mass and the pivot linedef.
			*
			* It is scaled by 2^(Overdrive - gear). When gear is
			* increased, the momentum gradually decreases to 0 for
			* the same amount of pseudotorque, so that oscillations
			* are prevented, yet it has a chance to reach equilibrium.
			*/
			dist = FixedDiv(FixedMul(dist, (mo->gear < Overdrive) ? y << -(mo->gear - Overdrive) : y >> +(mo->gear - Overdrive)), x);

			/* Apply momentum away from the pivot linedef. */

			x = FixedMul(ld->dy, dist);
			y = FixedMul(ld->dx, dist);

			/* Avoid moving too fast all of a sudden (step into "overdrive") */

			dist = FixedMul(x, x) + FixedMul(y, y);

			while(dist > FRACUNIT * 4 && mo->gear < MaxGear)
				++mo->gear, x >>= 1, y >>= 1, dist >>= 1;

			mo->momx -= x;
			mo->momy += y;
		}
	}
	return true;
}

/*
 * killough 9/12/98
 *
 * Applies "torque" to objects, based on all contacted linedefs
 */

void P_ApplyTorque(mobj_t* mo)
{
	int xl = P_GetSafeBlockX(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Left)] =
		WrappingSub(mo->x, mo->radius), bmaporgx));
	int xh = P_GetSafeBlockX(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Right)] =
		WrappingAdd(mo->x, mo->radius), bmaporgx));
	int yl = P_GetSafeBlockY(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Bottom)] =
		WrappingSub(mo->y, mo->radius), bmaporgy));
	int yh = P_GetSafeBlockY(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Top)] =
		WrappingAdd(mo->y, mo->radius), bmaporgy));
	int bx, by;
	const MobjIntFlag flags = mo->intflags; //Remember the current state, for gear-change

	tmthing = mo;
	validcount++; /* prevents checking same line twice */

	for(bx = xl; bx <= xh; bx++)
		for(by = yl; by <= yh; by++)
			P_BlockLinesIterator(bx, by, PIT_ApplyTorque);

	/* If any momentum, mark object as 'falling' using engine-internal flags */
	if(mo->momx | mo->momy)
		mo->intflags |= MobjIntFlag::Falling;
	else // Clear the engine-internal flag indicating falling object.
		mo->intflags -= MobjIntFlag::Falling;

	/* If the object has been moving, step up the gear.
	* This helps reach equilibrium and avoid oscillations.
	*
	* Doom has no concept of potential energy, much less
	* of rotation, so we have to creatively simulate these
	* systems somehow :)
	*/

	if(((mo->intflags | flags) & MobjIntFlag::Falling) == MobjIntFlag{}) // If not falling for a while,
		mo->gear = 0;                           // Reset it to full strength
	else if(mo->gear < MaxGear)                 // Else if not at max gear,
		mo->gear++;                             // move up a gear
}

//
// P_ThingHeightClip
// Takes a valid thing and adjusts the thing->floorz,
// thing->ceilingz, and possibly thing->z.
// This is called for all nearby monsters
// whenever a sector changes height.
// If the thing doesn't fit,
// the z will be set to the lowest value
// and false will be returned.
//

static dboolean P_ThingHeightClip(mobj_t* thing)
{
	dboolean onfloor;

	P_MobjInterpolation(thing);

	onfloor = (thing->z == thing->floorz);

	P_CheckPosition(thing, thing->x, thing->y);

	/* what about stranding a monster partially off an edge?
	* killough 11/98: Answer: see below (upset balance if hanging off ledge)
	*/

	thing->floorz = tmfloorz;
	thing->ceilingz = tmceilingz;
	thing->dropoffz = tmdropoffz; /* killough 11/98: remember dropoffs */
	thing->floorpic = tmfloorpic;

	if(onfloor)
	{
		// walking monsters rise and fall with the floor
		if(
			!hexen ||
			(thing->z - thing->floorz < 9 * FRACUNIT) ||
			(thing->flags & MobjFlag::NoGravity) != MobjFlag{}
		)
			thing->z = thing->floorz;

		/* killough 11/98: Possibly upset balance of objects hanging off ledges */
		if((thing->intflags & MobjIntFlag::Falling) != MobjIntFlag{} && thing->gear >= MaxGear)
			thing->gear = 0;
	}
	else
	{
		// don't adjust a floating monster unless forced to

		if(thing->z + thing->height > thing->ceilingz)
			thing->z = thing->ceilingz - thing->height;
	}

	return thing->ceilingz - thing->floorz >= thing->height;
}


//
// SLIDE MOVE
// Allows the player to slide along any angled walls.
//

/* killough 8/2/98: make variables static */
static fixed_t bestslidefrac;
static line_t* bestslideline;
static mobj_t* slidemo;
static fixed_t tmxmove;
static fixed_t tmymove;

//
// P_HitSlideLine
// Adjusts the xmove / ymove
// so that the next move will slide along the wall.
// If the floor is icy, then you can bounce off a wall.             // phares
//

static void P_HitSlideLine(line_t* ld)
{
	int side;
	angle_t lineangle;
	angle_t moveangle;
	angle_t deltaangle;
	fixed_t movelen;
	fixed_t newlen;
	dboolean icyfloor; // is floor icy?                               // phares
	//   |
	// Under icy conditions, if the angle of approach to the wall     //   V
	// is more than 45 degrees, then you'll bounce and lose half
	// your momentum. If less than 45 degrees, you'll slide along
	// the wall. 45 is arbitrary and is believable.

	// Check for the special cases of horz or vert walls.

	/* killough 10/98: only bounce if hit hard (prevents wobbling)
	* cph - DEMOSYNC - should only affect players in Boom demos? */

	//e6y
	if(mbf_features || prboom_comp[std::to_underlying(PrboomComp::PrboomFriction)].state)
	{
		icyfloor =
			P_AproxDistance(tmxmove, tmymove) > 4 * FRACUNIT &&
			variable_friction && // killough 8/28/98: calc friction on demand
			slidemo->z <= slidemo->floorz &&
			P_GetFriction(slidemo, nullptr) > OriginalFriction;
	}
	else
	{
		icyfloor = !compatibility &&
			variable_friction &&
			slidemo->player &&
			onground &&
			slidemo->friction > OriginalFriction;
	}

	if(ld->slopetype == SlopeType::Horizontal)
	{
		if(icyfloor && (D_abs(tmymove) > D_abs(tmxmove)))
		{
			tmxmove /= 2; // absorb half the momentum
			tmymove = -tmymove / 2;
			S_StartMobjSound(slidemo, SfxId::Oof); // oooff!
		}
		else
			tmymove = 0; // no more movement in the Y direction
		return;
	}

	if(ld->slopetype == SlopeType::Vertical)
	{
		if(icyfloor && (D_abs(tmxmove) > D_abs(tmymove)))
		{
			tmxmove = -tmxmove / 2; // absorb half the momentum
			tmymove /= 2;
			S_StartMobjSound(slidemo, SfxId::Oof); // oooff!                      //   ^
		}                                       //   |
		else                                    // phares
			tmxmove = 0;                        // no more movement in the X direction
		return;
	}

	// The wall is angled. Bounce if the angle of approach is         // phares
	// less than 45 degrees.                                          // phares

	side = P_PointOnLineSide(slidemo->x, slidemo->y, ld);

	lineangle = R_PointToAngle2(0, 0, ld->dx, ld->dy);
	if(side == 1)
		lineangle += Angle180;
	moveangle = R_PointToAngle2(0, 0, tmxmove, tmymove);

	// killough 3/2/98:
	// The moveangle+=10 breaks v1.9 demo compatibility in
	// some demos, so it needs demo_compatibility switch.

	if(!demo_compatibility)
		moveangle += 10;                // prevents sudden path reversal due to        // phares
	// rounding error                              //   |
	deltaangle = moveangle - lineangle; //   V
	movelen = P_AproxDistance(tmxmove, tmymove);
	if(icyfloor && (deltaangle > Angle45) && (deltaangle < Angle90 + Angle45))
	{
		moveangle = lineangle - deltaangle;
		movelen /= 2;                       // absorb
		S_StartMobjSound(slidemo, SfxId::Oof); // oooff!
		moveangle >>= AngleToFineShift;
		tmxmove = FixedMul(movelen, finecosine[moveangle]);
		tmymove = FixedMul(movelen, finesine[moveangle]);
	}    //   ^
	else //   |
	{
		// phares
		if(deltaangle > Angle180)
			deltaangle += Angle180;

		lineangle >>= AngleToFineShift;
		deltaangle >>= AngleToFineShift;
		newlen = FixedMul(movelen, finecosine[deltaangle]);
		tmxmove = FixedMul(newlen, finecosine[lineangle]);
		tmymove = FixedMul(newlen, finesine[lineangle]);
	} // phares
}


//
// PTR_SlideTraverse
//

static dboolean PTR_SlideTraverse(intercept_t* in)
{
	line_t* li;

	if(!in->isaline)
		Log::Fatal("PTR_SlideTraverse: not a line?");

	li = in->d.line;

	if((li->flags & LineFlag::TwoSided) == LineFlag{})
	{
		if(P_PointOnLineSide(slidemo->x, slidemo->y, li))
			return true; // don't hit the back side
		goto isblocking;
	}

	// defines a 'window' from one sector to another across a line

	P_LineOpening(li, slidemo);

	if(line_opening.range < slidemo->height)
		goto isblocking; // doesn't fit

	if(line_opening.top - slidemo->z < slidemo->height)
		goto isblocking; // mobj is too high

	if(line_opening.bottom - slidemo->z > 24 * FRACUNIT)
		goto isblocking; // too big a step up

	// this line doesn't block movement

	return true;

	// the line does block movement,
	// see if it is closer than best so far

isblocking:

	if(in->frac < bestslidefrac)
	{
		bestslidefrac = in->frac;
		bestslideline = li;
	}

	return false; // stop
}


//
// P_SlideMove
// The momx / momy move is bad, so try to slide
// along a wall.
// Find the first line hit, move flush to it,
// and slide along it
//
// This is a kludgy mess.
//
// killough 11/98: reformatted

void P_SlideMove(mobj_t* mo)
{
	int hitcount = 3;

	slidemo = mo; // the object that's sliding

	do
	{
		fixed_t leadx, leady, trailx, traily;

		if(!--hitcount)
			goto stairstep; // don't loop forever

		// trace along the three leading corners

		if(mo->momx > 0)
			leadx = WrappingAdd(mo->x, mo->radius), trailx = WrappingSub(mo->x, mo->radius);
		else
			leadx = WrappingSub(mo->x, mo->radius), trailx = WrappingAdd(mo->x, mo->radius);

		if(mo->momy > 0)
			leady = WrappingAdd(mo->y, mo->radius), traily = WrappingSub(mo->y, mo->radius);
		else
			leady = WrappingSub(mo->y, mo->radius), traily = WrappingAdd(mo->y, mo->radius);

		bestslidefrac = FRACUNIT + 1;

		P_PathTraverse(leadx, leady, WrappingAdd(leadx, mo->momx), WrappingAdd(leady, mo->momy),
			PathTraverseFlag::AddLines, PTR_SlideTraverse);
		P_PathTraverse(trailx, leady, WrappingAdd(trailx, mo->momx), WrappingAdd(leady, mo->momy),
			PathTraverseFlag::AddLines, PTR_SlideTraverse);
		P_PathTraverse(leadx, traily, WrappingAdd(leadx, mo->momx), WrappingAdd(traily, mo->momy),
			PathTraverseFlag::AddLines, PTR_SlideTraverse);

		// move up to the wall

		if(bestslidefrac == FRACUNIT + 1)
		{
			// the move must have hit the middle, so stairstep

		stairstep:

			/* killough 3/15/98: Allow objects to drop off ledges
			*
			* phares 5/4/98: kill momentum if you can't move at all
			* This eliminates player bobbing if pressed against a wall
			* while on ice.
			*
			* killough 10/98: keep buggy code around for old Boom demos
			*
			* cph 2000/09//23: buggy code was only in Boom v2.01
			*/

			if(!P_TryMove(mo, mo->x, mo->y + mo->momy, true))
				if(!P_TryMove(mo, mo->x + mo->momx, mo->y, true))
					if(compatibility_level == CompLevel::Boom201)
						mo->momx = mo->momy = 0;

			break;
		}

		// fudge a bit to make sure it doesn't hit

		if((bestslidefrac -= 0x800) > 0)
		{
			fixed_t newx = FixedMul(mo->momx, bestslidefrac);
			fixed_t newy = FixedMul(mo->momy, bestslidefrac);

			// killough 3/15/98: Allow objects to drop off ledges

			if(!P_TryMove(mo, mo->x + newx, mo->y + newy, true))
				goto stairstep;
		}

		// Now continue along the wall.
		// First calculate remainder.

		bestslidefrac = FRACUNIT - (bestslidefrac + 0x800);

		if(bestslidefrac > FRACUNIT)
			bestslidefrac = FRACUNIT;

		if(bestslidefrac <= 0)
			break;

		tmxmove = FixedMul(mo->momx, bestslidefrac);
		tmymove = FixedMul(mo->momy, bestslidefrac);

		P_HitSlideLine(bestslideline); // clip the moves

		mo->momx = tmxmove;
		mo->momy = tmymove;

		/* killough 10/98: affect the bobbing the same way (but not voodoo dolls)
		* cph - DEMOSYNC? */
		if(!raven && mo->player && mo->player->mo == mo)
		{
			if(D_abs(mo->player->momx) > D_abs(tmxmove))
				mo->player->momx = tmxmove;
			if(D_abs(mo->player->momy) > D_abs(tmymove))
				mo->player->momy = tmymove;
		}
	} // killough 3/15/98: Allow objects to drop off ledges:
	while(!P_TryMove(mo, mo->x + tmxmove, mo->y + tmymove, true));
}

//
// P_LineAttack
//
mobj_t* linetarget; // who got hit (or nullptr)
mobj_t* crosshair_target;
static mobj_t* shootthing;

/* killough 8/2/98: for more intelligent autoaiming */
static MobjFlag aim_flags_mask;

// Height if not aiming up or down
static fixed_t shootz;

static int la_damage;
fixed_t attackrange;

static fixed_t aimslope;

// slopes to top and bottom of target
// killough 4/20/98: make static instead of using ones in p_sight.c

static fixed_t topslope;
static fixed_t bottomslope;


//
// PTR_AimTraverse
// Sets linetaget and aimslope when a target is aimed at.
//
static dboolean PTR_AimTraverse(intercept_t* in)
{
	line_t* li;
	mobj_t* th;
	fixed_t slope;
	fixed_t thingtopslope;
	fixed_t thingbottomslope;
	fixed_t dist;

	if(in->isaline)
	{
		li = in->d.line;

		if((li->flags & (LineFlag::TwoSided | LineFlag::BlockEverything)) == LineFlag{})
			return false; // stop

		// Crosses a two sided line.
		// A two sided line will restrict
		// the possible target ranges.

		P_LineOpening(li, nullptr);

		if(line_opening.bottom >= line_opening.top)
			return false; // stop

		dist = FixedMul(attackrange, in->frac);

		// e6y: emulation of missed back side on two-sided lines.
		// backsector can be NULL if overrun_missedbackside_emulate is 1
		if(!li->backsector || li->frontsector->floorheight != li->backsector->floorheight)
		{
			slope = FixedDiv(line_opening.bottom - shootz, dist);
			if(slope > bottomslope)
				bottomslope = slope;
		}

		// e6y: emulation of missed back side on two-sided lines.
		if(!li->backsector || li->frontsector->ceilingheight != li->backsector->ceilingheight)
		{
			slope = FixedDiv(line_opening.top - shootz, dist);
			if(slope < topslope)
				topslope = slope;
		}

		if(topslope <= bottomslope)
			return false; // stop

		return true; // shot continues
	}

	// shoot a thing

	th = in->d.thing;
	if(th == shootthing)
		return true; // can't shoot self

	if((th->flags & MobjFlag::Shootable) == MobjFlag{})
		return true; // corpse or something

	if(heretic && th->type == MobjType::HereticPod)
		return true; // Can't auto-aim at pods

	if(hexen && th->player && netgame && !deathmatch)
	{
		// don't aim at fellow co-op players
		return true;
	}

	/* killough 7/19/98, 8/2/98:
	* friends don't aim at friends (except players), at least not first
	*/
	if((th->flags & shootthing->flags & aim_flags_mask) != MobjFlag{} && !th->player)
		return true;

	// check angles to see if the thing can be aimed at

	dist = FixedMul(attackrange, in->frac);
	thingtopslope = FixedDiv(th->z + th->height - shootz, dist);

	if(thingtopslope < bottomslope)
		return true; // shot over the thing

	thingbottomslope = FixedDiv(th->z - shootz, dist);

	if(thingbottomslope > topslope)
		return true; // shot under the thing

	// this thing can be hit!

	if(thingtopslope > topslope)
		thingtopslope = topslope;

	if(thingbottomslope < bottomslope)
		thingbottomslope = bottomslope;

	aimslope = (thingtopslope + thingbottomslope) / 2;
	linetarget = th;

	return false; // don't go any farther
}

//
// PTR_ShootTraverse
//
static dboolean PTR_ShootTraverse(intercept_t* in)
{
	fixed_t x;
	fixed_t y;
	fixed_t z;
	fixed_t frac;

	mobj_t* th;

	fixed_t slope;
	fixed_t dist;
	fixed_t thingtopslope;
	fixed_t thingbottomslope;

	if(in->isaline)
	{
		line_t* li = in->d.line;

		if(li->special)
			map_format.shoot_special_line(shootthing, li);

		if(map_format.zdoom && li->special == std::to_underlying(ZDoomLineSpecial::LineHorizon))
			return false;

		if((li->flags & LineFlag::TwoSided) != LineFlag{} &&
			(li->flags & (LineFlag::BlockEverything | LineFlag::BlockHitscan)) == LineFlag{})
		{
			// crosses a two sided (really 2s) line
			P_LineOpening(li, nullptr);
			dist = FixedMul(attackrange, in->frac);

			// killough 11/98: simplify

			// e6y: emulation of missed back side on two-sided lines.
			// backsector can be NULL if overrun_missedbackside_emulate is 1
			if(!li->backsector)
			{
				if((slope = FixedDiv(line_opening.bottom - shootz, dist)) <= aimslope &&
					(slope = FixedDiv(line_opening.top - shootz, dist)) >= aimslope)
					return true; // shot continues
			}
			else if((li->frontsector->floorheight == li->backsector->floorheight ||
					(slope = FixedDiv(line_opening.bottom - shootz, dist)) <= aimslope) &&
				(li->frontsector->ceilingheight == li->backsector->ceilingheight ||
					(slope = FixedDiv(line_opening.top - shootz, dist)) >= aimslope))
				return true; // shot continues
		}

		// hit line
		// position a bit closer

		if(dsda_FreeAim())
		{
			int64_t real_z;
			int side = P_PointOnLineSide(trace.x, trace.y, li);
			sector_t* sec = side ? li->backsector : li->frontsector;

			real_z = (int64_t)shootz + FixedMul64(aimslope, FixedMul(in->frac, attackrange));
			z = real_z > INT_MAX ? INT_MAX : real_z < INT_MIN ? INT_MIN : real_z;

			if(sec && sec->floorheight > z)
			{
				fixed_t dist;

				if(sec->floorpic == skyflatnum)
					return false;

				z = sec->floorheight;
				dist = FixedDiv(z - shootz, aimslope);
				frac = FixedDiv(dist, attackrange);
			}
			else if(sec && sec->ceilingheight < z)
			{
				fixed_t dist;

				if(sec->ceilingpic == skyflatnum)
					return false;

				// puff spawn height is +/- (255 << 10)
				z = sec->ceilingheight - mobjinfo[std::to_underlying(MobjType::Puff)].height - (255 << 10);
				dist = FixedDiv(z - shootz, aimslope);
				frac = FixedDiv(dist, attackrange);
			}
			else
			{
				frac = in->frac - FixedDiv(4 * FRACUNIT, attackrange);
				z = shootz + FixedMul(aimslope, FixedMul(frac, attackrange));
			}
		}
		else
		{
			frac = in->frac - FixedDiv(4 * FRACUNIT, attackrange);
			z = shootz + FixedMul(aimslope, FixedMul(frac, attackrange));

			if(li->frontsector->ceilingpic == skyflatnum)
			{
				// don't shoot the sky!

				if(z > li->frontsector->ceilingheight)
					return false;

				// it's a sky hack wall

				if(li->backsector && li->backsector->ceilingpic == skyflatnum)

					// fix bullet-eaters -- killough:
					// WARNING: Almost all demos will lose sync without this
					// demo_compatibility flag check!!! killough 1/18/98
					if(demo_compatibility || li->backsector->ceilingheight < z)
						return false;
			}
		}

		x = trace.x + FixedMul(trace.dx, frac);
		y = trace.y + FixedMul(trace.dy, frac);

		if(li->health)
		{
			dsda_DamageLinedef(li, shootthing, la_damage);
		}

		// Spawn bullet puffs.

		P_SpawnPuff(x, y, z);

		// don't go any farther

		return false;
	}

	// shoot a thing

	th = in->d.thing;
	if(th == shootthing)
		return true; // can't shoot self

	if((th->flags & MobjFlag::Shootable) == MobjFlag{})
		return true; // corpse or something

	if(heretic && (th->flags & MobjFlag::Shadow) != MobjFlag{} && shootthing->player->readyweapon == WeaponType::Staff)
		return true;

	// check angles to see if the thing can be aimed at

	dist = FixedMul(attackrange, in->frac);
	thingtopslope = FixedDiv(th->z + th->height - shootz, dist);

	if(thingtopslope < aimslope)
		return true; // shot over the thing

	thingbottomslope = FixedDiv(th->z - shootz, dist);

	if(thingbottomslope > aimslope)
		return true; // shot under the thing

	// hit thing
	// position a bit closer

	frac = in->frac - FixedDiv(10 * FRACUNIT, attackrange);

	x = trace.x + FixedMul(trace.dx, frac);
	y = trace.y + FixedMul(trace.dy, frac);
	z = shootz + FixedMul(aimslope, FixedMul(frac, attackrange));

	// Spawn bullet puffs or blod spots,
	// depending on target type.
	if(heretic && PuffType == MobjType::HereticBlasterpuff1)
	{
		// Make blaster big puff
		mobj_t* mo;
		mo = P_SpawnMobj(x, y, z, MobjType::HereticBlasterpuff2);
		S_StartMobjSound(mo, SfxId::HereticBlshit);
	}
	else
	{
		if(raven || (in->d.thing->flags & MobjFlag::NoBlood) != MobjFlag{})
			P_SpawnPuff(x, y, z);
		else
			P_SpawnBlood(x, y, z, la_damage, th);
	}

	if(la_damage)
	{
		if(
			raven &&
			(in->d.thing->flags & MobjFlag::NoBlood) == MobjFlag{} &&
			(in->d.thing->flags2 & MobjFlag2::Invulnerable) == MobjFlag2{}
		)
		{
			if(PuffType == MobjType::HexenAxepuff || PuffType == MobjType::HexenAxepuffGlow)
			{
				P_BloodSplatter2(x, y, z, in->d.thing);
			}
			if(P_Random(RandomClass::Heretic) < 192)
			{
				P_BloodSplatter(x, y, z, in->d.thing);
			}
		}

		if(hexen && PuffType == MobjType::HexenFlamepuff2)
		{
			// Cleric FlameStrike does fire damage
			P_DamageMobj(th, &LavaInflictor, shootthing, la_damage);
		}
		else
		{
			P_DamageMobj(th, shootthing, shootthing, la_damage);
		}
	}

	// don't go any farther
	return false;
}


//
// P_AimLineAttack
//
fixed_t P_AimLineAttack(mobj_t* t1, angle_t angle, fixed_t distance, MobjFlag mask)
{
	fixed_t x2;
	fixed_t y2;

	t1 = P_SubstNullMobj(t1);

	angle >>= AngleToFineShift;
	shootthing = t1;

	x2 = t1->x + (distance >> FRACBITS) * finecosine[angle];
	y2 = t1->y + (distance >> FRACBITS) * finesine[angle];
	shootz = t1->z + (t1->height >> 1) + 8 * FRACUNIT;

	// can't shoot outside view angles

	topslope = 100 * FRACUNIT / 160;
	bottomslope = -100 * FRACUNIT / 160;

	attackrange = distance;
	linetarget = nullptr;

	/* killough 8/2/98: prevent friends from aiming at friends */
	aim_flags_mask = mask;

	P_PathTraverse(t1->x, t1->y, x2, y2,PathTraverseFlag::AddLines | PathTraverseFlag::AddThings, PTR_AimTraverse);

	if(linetarget)
		return aimslope;

	return 0;
}


//
// P_LineAttack
// If damage == 0, it is just a test trace
// that will leave linetarget set.
//

void P_LineAttack(mobj_t* t1, angle_t angle, fixed_t distance, fixed_t slope,
	int damage)
{
	fixed_t x2;
	fixed_t y2;

	angle >>= AngleToFineShift;
	shootthing = t1;
	la_damage = damage;
	x2 = t1->x + (distance >> FRACBITS) * finecosine[angle];
	y2 = t1->y + (distance >> FRACBITS) * finesine[angle];
	shootz = t1->z + (t1->height >> 1) + 8 * FRACUNIT;
	if(hexen)
	{
		shootz -= t1->floorclip;
	}
	else if((t1->flags2 & MobjFlag2::FeetAreClipped) != MobjFlag2{})
	{
		shootz -= FootClipSize;
	}
	attackrange = distance;
	aimslope = slope;

	if(P_PathTraverse(t1->x, t1->y, x2, y2,PathTraverseFlag::AddLines | PathTraverseFlag::AddThings, PTR_ShootTraverse))
	{
		if(hexen)
		{
			switch(PuffType)
			{
				case MobjType::HexenPunchpuff:
					S_StartMobjSound(t1, SfxId::HexenFighterPunchMiss);
					break;
				case MobjType::HexenHammerpuff:
				case MobjType::HexenAxepuff:
				case MobjType::HexenAxepuffGlow:
					S_StartMobjSound(t1, SfxId::HexenFighterHammerMiss);
					break;
				case MobjType::HexenFlamepuff:
					P_SpawnPuff(x2, y2, shootz + FixedMul(slope, distance));
					break;
				default:
					break;
			}
		}
	}
}


//
// USE LINES
//

static mobj_t* usething;

static dboolean PTR_UseTraverse(intercept_t* in)
{
	int side;

	if(!in->d.line->special)
	{
		SfxId sound;

		if((in->d.line->flags & (LineFlag::BlockEverything | LineFlag::BlockUse)) != LineFlag{})
		{
			line_opening.range = 0;
		}
		else
		{
			P_LineOpening(in->d.line, nullptr);
		}

		if(line_opening.range <= 0)
		{
			if(hexen && usething->player)
			{
				switch(usething->player->pclass)
				{
					case PClass::Fighter:
						sound = SfxId::HexenPlayerFighterFailedUse;
						break;
					case PClass::Cleric:
						sound = SfxId::HexenPlayerClericFailedUse;
						break;
					case PClass::Mage:
						sound = SfxId::HexenPlayerMageFailedUse;
						break;
					case PClass::Pig:
						sound = SfxId::HexenPigActive1;
						break;
					default:
						sound = SfxId::None;
						break;
				}
				S_StartMobjSound(usething, sound);
			}
			else if(!heretic)
			{
				S_StartSound(usething, SfxId::Noway);
			}

			// can't use through a wall
			return false;
		}

		if(hexen && usething->player)
		{
			fixed_t pheight = usething->z + (usething->height / 2);
			if((line_opening.top < pheight) || (line_opening.bottom > pheight))
			{
				switch(usething->player->pclass)
				{
					case PClass::Fighter:
						sound = SfxId::HexenPlayerFighterFailedUse;
						break;
					case PClass::Cleric:
						sound = SfxId::HexenPlayerClericFailedUse;
						break;
					case PClass::Mage:
						sound = SfxId::HexenPlayerMageFailedUse;
						break;
					case PClass::Pig:
						sound = SfxId::HexenPigActive1;
						break;
					default:
						sound = SfxId::None;
						break;
				}
				S_StartMobjSound(usething, sound);
			}
		}

		// not a special line, but keep checking

		return true;
	}

	side = 0;
	if(P_PointOnLineSide(usething->x, usething->y, in->d.line) == 1)
		side = 1;

	//  return false;   // don't use back side

	P_UseSpecialLine(usething, in->d.line, side, false);

	//WAS can't use for than one special line in a row
	//jff 3/21/98 NOW multiple use allowed with enabling line flag

	return (!demo_compatibility && ((in->d.line->flags & LineFlag::PassUse) != LineFlag{} || comperr(CompError::PassUse)))
		? //e6y
		true
		: false;
}

// Returns false if a "oof" sound should be made because of a blocking
// linedef. Makes 2s middles which are impassable, as well as 2s uppers
// and lowers which block the player, cause the sound effect when the
// player tries to activate them. Specials are excluded, although it is
// assumed that all special linedefs within reach have been considered
// and rejected already (see P_UseLines).
//
// by Lee Killough
//

static dboolean PTR_NoWayTraverse(intercept_t* in)
{
	line_t* ld = in->d.line;
	// This linedef
	return ld->special || !(                                     // Ignore specials
		(ld->flags & LineFlag::Blocking) != LineFlag{} || (                             // Always blocking
			P_LineOpening(ld, nullptr),                             // Find openings
			line_opening.range <= 0 ||                           // No opening
			line_opening.bottom > usething->z + 24 * FRACUNIT || // Too high it blocks
			line_opening.top < usething->z + usething->height    // Too low it blocks
		)
	);
}

//
// P_UseLines
// Looks for special lines in front of the player to activate.
//
void P_UseLines(player_t* player)
{
	int angle;
	fixed_t x1;
	fixed_t y1;
	fixed_t x2;
	fixed_t y2;

	usething = player->mo;

	angle = player->mo->angle >> AngleToFineShift;

	x1 = player->mo->x;
	y1 = player->mo->y;
	x2 = x1 + (UseRange >> FRACBITS) * finecosine[angle];
	y2 = y1 + (UseRange >> FRACBITS) * finesine[angle];

	// old code:
	//
	// P_PathTraverse ( x1, y1, x2, y2, PathTraverseFlag::AddLines, PTR_UseTraverse );
	//
	// This added test makes the "oof" sound work on 2s lines -- killough:

	if(P_PathTraverse(x1, y1, x2, y2, PathTraverseFlag::AddLines, PTR_UseTraverse))
		if(!comp[std::to_underlying(CompOption::Sound)] && !P_PathTraverse(x1, y1, x2, y2, PathTraverseFlag::AddLines, PTR_NoWayTraverse))
			S_StartSound(usething, SfxId::Noway);
}


//
// RADIUS ATTACK
//

bomb_t bomb;

//
// PIT_RadiusAttack
// "bomb.source" is the creature
// that caused the explosion at "bomb.spot".
//

static dboolean P_SplashImmune(mobj_t* target, mobj_t* spot)
{
	return // not default behaviour and same group
		mobjinfo[std::to_underlying(target->type)].splash_group != std::to_underlying(SplashGroup::Default) &&
		mobjinfo[std::to_underlying(target->type)].splash_group == mobjinfo[std::to_underlying(spot->type)].splash_group;
}

int P_SplashDamage(fixed_t dist)
{
	int damage;

	// [XA] independent damage/distance calculation.
	//      same formula as eternity; thanks Quas :P
	if(!hexen && bomb.damage == bomb.distance)
		damage = bomb.damage - dist;
	else
		damage = (bomb.damage * (bomb.distance - dist) / bomb.distance) + 1;

	return damage;
}

static dboolean PIT_RadiusAttack(mobj_t* thing)
{
	fixed_t dx;
	fixed_t dy;
	fixed_t dist;
	int damage;

	/* killough 8/20/98: allow bouncers to take damage
	* (missile bouncers are already excluded with MF_NOBLOCKMAP)
	*/

	if((thing->flags & (MobjFlag::Shootable | MobjFlag::Bounces)) == MobjFlag{})
		return true;

	if(P_SplashImmune(thing, bomb.spot))
		return true;

	if(hexen)
	{
		if((bomb.flags & BombFlag::DamageSource) == BombFlag{} && thing == bomb.source)
		{
			// don't damage the source of the explosion
			return true;
		}
		if(D_abs((thing->z - bomb.spot->z) >> FRACBITS) > 2 * bomb.distance)
		{
			// too high/low
			return true;
		}
	}
	else
	{
		// Boss spider and cyborg
		// take no damage from concussion.

		// killough 8/10/98: allow grenades to hurt anyone, unless
		// fired by Cyberdemons, in which case it won't hurt Cybers.

		if((bomb.spot->flags & MobjFlag::Bounces) != MobjFlag{}
			? thing->type == MobjType::Cyborg && bomb.source->type == MobjType::Cyborg
			: (thing->flags2 & (MobjFlag2::NoRadiusDmg | MobjFlag2::Boss)) != MobjFlag2{} &&
			(bomb.spot->flags2 & MobjFlag2::ForceRadiusDmg) == MobjFlag2{})
			return true;
	}

	dx = D_abs(thing->x - bomb.spot->x);
	dy = D_abs(thing->y - bomb.spot->y);

	dist = dx > dy ? dx : dy;

	// TODO: possible "3d explosion" mapinfo flag
	if(map_format.zdoom &&
		(bomb.spot->z < thing->z || bomb.spot->z >= thing->z + thing->height))
	{
		fixed_t dz;

		if(bomb.spot->z > thing->z)
		{
			dz = bomb.spot->z - thing->z - thing->height;
		}
		else
		{
			dz = thing->z - bomb.spot->z;
		}

		if(dist <= thing->radius)
		{
			dist = dz;
		}
		else
		{
			dist -= thing->radius;
			dist = P_AproxDistance(dist, dz);
		}
	}
	else
	{
		dist -= thing->radius;

		if(dist < 0)
			dist = 0;
	}

	dist >>= FRACBITS;

	if(dist >= bomb.distance)
		return true; // out of range

	if(P_CheckSight(thing, bomb.spot))
	{
		// must be in direct path

		damage = P_SplashDamage(dist);

		if(hexen && thing->player)
		{
			damage >>= 2;
		}

		P_DamageMobj(thing, bomb.spot, bomb.source, damage);

		// TODO: possible "vertical explosion thrust" mapinfo flag
		if(map_format.zdoom && (bomb.flags & BombFlag::Horizontal) == BombFlag{})
		{
			fixed_t thrust;
			fixed_t dxy, dz;
			angle_t an;

			dxy = P_AproxDistance(dx, dy);
			dz = thing->z + thing->height / 2 - bomb.spot->z;
			an = R_PointToAngle2(0, 0, dxy, dz);

			thrust = WrappingMul(WrappingMul(damage, FRACUNIT >> 3), g_thrust_factor) / thing->info->mass;

			thing->momz += FixedMul(thrust, finesine[an >> AngleToFineShift]);
		}
	}

	return true;
}

//
// P_RadiusAttack
// Source is the creature that caused the explosion at spot.
//
void P_RadiusAttack(mobj_t* spot, mobj_t* source, int damage, int distance, const BombFlag flags)
{
	int x;
	int y;

	int xl;
	int xh;
	int yl;
	int yh;

	fixed_t dist;

	dist = (distance + MaxRadius) << FRACBITS;
	yh = P_GetSafeBlockY(WrappingSub(WrappingAdd(spot->y, dist), bmaporgy));
	yl = P_GetSafeBlockY(WrappingSub(WrappingSub(spot->y, dist), bmaporgy));
	xh = P_GetSafeBlockX(WrappingSub(WrappingAdd(spot->x, dist), bmaporgx));
	xl = P_GetSafeBlockX(WrappingSub(WrappingSub(spot->x, dist), bmaporgx));

	bomb.spot = spot;
	if(heretic && spot->type == MobjType::HereticPod && spot->target)
	{
		bomb.source = spot->target;
	}
	else
	{
		bomb.source = source;
	}
	bomb.damage = damage;
	bomb.distance = distance;
	bomb.flags = flags;

	for(y = yl; y <= yh; y++)
		for(x = xl; x <= xh; x++)
			P_BlockThingsIterator(x, y, PIT_RadiusAttack);

	if(map_format.zdoom)
	{
		dsda_RadiusAttackDestructibles(xl, xh, yl, yh);
	}
}


//
// PIT_ChangeSector
//

static dboolean PIT_ChangeSector(mobj_t* thing)
{
	mobj_t* mo;

	if(P_ThingHeightClip(thing))
		return true; // keep checking

	// crunch bodies to giblets

	if(thing->health <= 0)
	{
		if(hexen)
		{
			if((thing->flags & MobjFlag::Corpse) != MobjFlag{})
			{
				if((thing->flags & MobjFlag::NoBlood) != MobjFlag{})
				{
					P_RemoveMobj(thing);
				}
				else
				{
					if(thing->state != &states[std::to_underlying(StateId::HexenGibs1)])
					{
						P_SetMobjState(thing, StateId::HexenGibs1);
						thing->height = 0;
						thing->radius = 0;
						S_StartMobjSound(thing, SfxId::HexenPlayerFallingSplat);
					}
				}
				return true; // keep checking
			}
		}
		else
		{
			if(!heretic) P_SetMobjState(thing, StateId::Gibs);

			if(compatibility_level != CompLevel::Doom12)
			{
				thing->flags -= MobjFlag::Solid;
			}
			thing->height = 0;
			thing->radius = 0;
			thing->color = thing->info->bloodcolor;
			return true; // keep checking
		}
	}

	// crunch dropped items

	if((thing->flags & MobjFlag::Dropped) != MobjFlag{})
	{
		P_RemoveMobj(thing);

		// keep checking
		return true;
	}

	/* killough 11/98: kill touchy things immediately */
	if((thing->flags & MobjFlag::Touchy) != MobjFlag{} &&
		((thing->intflags & MobjIntFlag::Armed) != MobjIntFlag{} || sentient(thing)))
	{
		P_DamageMobj(thing, nullptr, nullptr, thing->health); // kill object
		return true;                                    // keep checking
	}

	if((thing->flags & MobjFlag::Shootable) == MobjFlag{})
	{
		// assume it is bloody gibs or something
		return true;
	}

	nofit = true;

	if(crushchange > 0 && !(leveltime & 3))
	{
		int t;

		P_DamageMobj(thing, nullptr, nullptr, crushchange);
		dsda_WatchCrush(thing, crushchange);

		if(
			!hexen ||
			(
				(thing->flags & MobjFlag::NoBlood) == MobjFlag{} &&
				(thing->flags2 & MobjFlag2::Invulnerable) == MobjFlag2{}
			)
		)
		{
			// spray blood in a random direction
			mo = P_SpawnMobj(thing->x,
				thing->y,
				thing->z + thing->height / 2, static_cast<MobjType>(g_mt_blood));
			mo->color = thing->info->bloodcolor;

			/* killough 8/10/98: remove dependence on order of evaluation */
			t = P_Random(RandomClass::Crush);
			mo->momx = (t - P_Random(RandomClass::Crush)) << 12;
			t = P_Random(RandomClass::Crush);
			mo->momy = (t - P_Random(RandomClass::Crush)) << 12;
		}
	}

	// keep checking (crush other things)
	return true;
}


//
// P_ChangeSector
//
dboolean P_ChangeSector(sector_t* sector, int crunch)
{
	int x;
	int y;

	nofit = false;
	crushchange = crunch;

	if(crushchange == StairsUninitializedCrushFieldValue)
		crushchange = DoomCrush;

	// ARRGGHHH!!!!
	// This is horrendously slow!!!
	// killough 3/14/98

	// re-check heights for all things near the moving sector

	for(x = sector->blockbox[std::to_underlying(BoxEdge::Left)]; x <= sector->blockbox[std::to_underlying(BoxEdge::Right)]; x++)
		for(y = sector->blockbox[std::to_underlying(BoxEdge::Bottom)]; y <= sector->blockbox[std::to_underlying(BoxEdge::Top)]; y++)
			P_BlockThingsIterator(x, y, PIT_ChangeSector);

	return nofit;
}

void P_InitSectorSearch(mobj_in_sector_t* data, sector_t* sector)
{
	data->sector = sector;

	for(data->node = data->sector->touching_thinglist;
		data->node;
		data->node = data->node->m_snext)
		data->node->visited = false;

	data->node = data->sector->touching_thinglist;
}

mobj_t* P_FindMobjInSector(mobj_in_sector_t* data)
{
	while(data->node && data->node->visited)
		data->node = data->node->m_snext;

	if(!data->node)
		return nullptr;

	data->node->visited = true;

	return data->node->m_thing;
}

//
// P_CheckSector
// jff 3/19/98 added to just check monsters on the periphery
// of a moving sector instead of all in bounding box of the
// sector. Both more accurate and faster.
//

dboolean P_CheckSector(sector_t* sector, int crunch)
{
	msecnode_t* n;

	if(comp[std::to_underlying(CompOption::Floors)]) /* use the old routine for old demos though */
		return P_ChangeSector(sector, crunch);

	nofit = false;
	crushchange = crunch;

	if(crushchange == StairsUninitializedCrushFieldValue)
		crushchange = DoomCrush;

	// killough 4/4/98: scan list front-to-back until empty or exhausted,
	// restarting from beginning after each thing is processed. Avoids
	// crashes, and is sure to examine all things in the sector, and only
	// the things which are in the sector, until a steady-state is reached.
	// Things can arbitrarily be inserted and removed and it won't mess up.
	//
	// killough 4/7/98: simplified to avoid using complicated counter

	// Mark all things invalid

	for(n = sector->touching_thinglist; n; n = n->m_snext)
		n->visited = false;

	do
		for(n = sector->touching_thinglist; n; n = n->m_snext) // go through list
			if(!n->visited)                                    // unprocessed thing found
			{
				n->visited = true;                       // mark thing as processed
				if((n->m_thing->flags & MobjFlag::NoBlockmap) == MobjFlag{}) //jff 4/7/98 don't do these
					PIT_ChangeSector(n->m_thing);        // process it
				break;                                   // exit and start over
			}
	while(n); // repeat from scratch until all things left are marked valid

	return nofit;
}


// Sector nodes come from pools in level memory: Z_FreeLevel frees the pools with the level, so P_FreeSecNodeList
// only forgets them. A node is taken from the first pool with a free one; a new pool is added at the end of the
// list, and a pool whose last node comes back is freed. A reused node keeps its old contents.

static constexpr size_t SecnodesPerPool = 256;

// Whether a node of a pool is in use. Zero (a pool's memory comes zero-filled) is Unused.
enum struct SecnodeState : uint8_t
{
	Unused = 0,
	Used = 1
};

// A pool is used straight from Z_CallocLevel's memory, so it only holds trivial types.
struct SecnodePool
{
	SecnodePool* next;
	std::array<SecnodeState, SecnodesPerPool> used;
	std::array<msecnode_t, SecnodesPerPool> nodes;
};

static SecnodePool* secnode_pools;

void P_FreeSecNodeList()
{
	secnode_pools = nullptr;
}

msecnode_t* P_GetSecnode()
{
	SecnodePool** pool = &secnode_pools;
	for(; *pool != nullptr; pool = &(*pool)->next)
	{
		const auto unused = std::ranges::find((*pool)->used, SecnodeState::Unused);
		if(unused != (*pool)->used.end())
		{
			*unused = SecnodeState::Used;
			return &(*pool)->nodes[unused - (*pool)->used.begin()];
		}
	}

	// Every pool is full: add one at the end of the list and take its first node.
	*pool = static_cast<SecnodePool*>(Z_CallocLevel(sizeof(SecnodePool), 1));
	(*pool)->next = nullptr;
	(*pool)->used[0] = SecnodeState::Used;
	return &(*pool)->nodes[0];
}

// P_PutSecnode() returns a node to its pool.
static void P_PutSecnode(msecnode_t* node)
{
	const std::less<const msecnode_t*> before; // a total order, also for pointers into different pools
	for(SecnodePool** pool = &secnode_pools; *pool != nullptr; pool = &(*pool)->next)
	{
		const msecnode_t* const first = (*pool)->nodes.data();
		if(before(node, first) || !before(node, first + SecnodesPerPool))
			continue;

		(*pool)->used[node - first] = SecnodeState::Unused;
		if(std::ranges::find((*pool)->used, SecnodeState::Used) == (*pool)->used.end())
		{
			SecnodePool* const empty = *pool;
			*pool = empty->next;
			Z_Free(empty);
		}
		return;
	}

	Log::Fatal("P_PutSecnode: node {} is not from a pool\n", static_cast<const void*>(node));
}

// phares 3/16/98
//
// P_AddSecnode() searches the current list to see if this sector is
// already there. If not, it adds a sector node at the head of the list of
// sectors this object appears in. This is called when creating a list of
// nodes that will get linked in later. Returns a pointer to the new node.

static msecnode_t* P_AddSecnode(sector_t* s, mobj_t* thing, msecnode_t* nextnode)
{
	msecnode_t* node;

	node = nextnode;
	while(node)
	{
		if(node->m_sector == s) // Already have a node for this sector?
		{
			node->m_thing = thing; // Yes. Setting m_thing says 'keep it'.
			return (nextnode);
		}
		node = node->m_tnext;
	}

	// Couldn't find an existing node for this sector. Add one at the head
	// of the list.

	node = P_GetSecnode();

	// killough 4/4/98, 4/7/98: mark new nodes unvisited.
	node->visited = 0;

	node->m_sector = s;       // sector
	node->m_thing = thing;    // mobj
	node->m_tprev = nullptr;     // prev node on Thing thread
	node->m_tnext = nextnode; // next node on Thing thread
	if(nextnode)
		nextnode->m_tprev = node; // set back link on Thing

	// Add new node at head of sector thread starting at s->touching_thinglist

	node->m_sprev = nullptr;                  // prev node on sector thread
	node->m_snext = s->touching_thinglist; // next node on sector thread
	if(s->touching_thinglist)
		node->m_snext->m_sprev = node;
	s->touching_thinglist = node;
	return (node);
}


// P_DelSecnode() deletes a sector node from the list of
// sectors this object appears in. Returns a pointer to the next node
// on the linked list, or NULL.

msecnode_t* P_DelSecnode(msecnode_t* node)
{
	msecnode_t* tp; // prev node on thing thread
	msecnode_t* tn; // next node on thing thread
	msecnode_t* sp; // prev node on sector thread
	msecnode_t* sn; // next node on sector thread

	if(node)
	{
		// Unlink from the Thing thread. The Thing thread begins at
		// sector_list and not from mobj_t->touching_sectorlist.

		tp = node->m_tprev;
		tn = node->m_tnext;
		if(tp)
			tp->m_tnext = tn;
		if(tn)
			tn->m_tprev = tp;

		// Unlink from the sector thread. This thread begins at
		// sector_t->touching_thinglist.

		sp = node->m_sprev;
		sn = node->m_snext;
		if(sp)
			sp->m_snext = sn;
		else
			node->m_sector->touching_thinglist = sn;
		if(sn)
			sn->m_sprev = sp;

		// Return this node to the freelist

		P_PutSecnode(node);
		return (tn);
	}
	return (nullptr);
} // phares 3/13/98

// Delete an entire sector list

void P_DelSeclist(msecnode_t* node)

{
	while(node)
		node = P_DelSecnode(node);
}


// phares 3/14/98
//
// PIT_GetSectors
// Locates all the sectors the object is in by looking at the lines that
// cross through it. You have already decided that the object is allowed
// at this location, so don't bother with checking impassable or
// blocking lines.

static dboolean PIT_GetSectors(line_t* ld)
{
	if(tmbbox[std::to_underlying(BoxEdge::Right)] <= ld->bbox[std::to_underlying(BoxEdge::Left)] ||
		tmbbox[std::to_underlying(BoxEdge::Left)] >= ld->bbox[std::to_underlying(BoxEdge::Right)] ||
		tmbbox[std::to_underlying(BoxEdge::Top)] <= ld->bbox[std::to_underlying(BoxEdge::Bottom)] ||
		tmbbox[std::to_underlying(BoxEdge::Bottom)] >= ld->bbox[std::to_underlying(BoxEdge::Top)])
		return true;

	if(P_BoxOnLineSide(tmbbox, ld) != -1)
		return true;

	// This line crosses through the object.

	// Collect the sector(s) from the line and add to the
	// sector_list you're examining. If the Thing ends up being
	// allowed to move to this position, then the sector_list
	// will be attached to the Thing's mobj_t at touching_sectorlist.

	sector_list = P_AddSecnode(ld->frontsector, tmthing, sector_list);

	/* Don't assume all lines are 2-sided, since some Things
	* like MT_TFOG are allowed regardless of whether their radius takes
	* them beyond an impassable linedef.
	*
	* killough 3/27/98, 4/4/98:
	* Use sidedefs instead of 2s flag to determine two-sidedness.
	* killough 8/1/98: avoid duplicate if same sector on both sides
	* cph - DEMOSYNC? */

	if(ld->backsector && ld->backsector != ld->frontsector)
		sector_list = P_AddSecnode(ld->backsector, tmthing, sector_list);

	return true;
}


// phares 3/14/98
//
// P_CreateSecNodeList alters/creates the sector_list that shows what sectors
// the object resides in.

void P_CreateSecNodeList(mobj_t* thing, fixed_t x, fixed_t y)
{
	int xl;
	int xh;
	int yl;
	int yh;
	int bx;
	int by;
	msecnode_t* node;
	mobj_t* saved_tmthing = tmthing;          /* cph - see comment at func end */
	fixed_t saved_tmx = tmx, saved_tmy = tmy; /* ditto */

	// First, clear out the existing m_thing fields. As each node is
	// added or verified as needed, m_thing will be set properly. When
	// finished, delete all nodes where m_thing is still NULL. These
	// represent the sectors the Thing has vacated.

	node = sector_list;
	while(node)
	{
		node->m_thing = nullptr;
		node = node->m_tnext;
	}

	tmthing = thing;

	tmx = x;
	tmy = y;

	tmbbox[std::to_underlying(BoxEdge::Top)] = WrappingAdd(y, tmthing->radius);
	tmbbox[std::to_underlying(BoxEdge::Bottom)] = WrappingSub(y, tmthing->radius);
	tmbbox[std::to_underlying(BoxEdge::Right)] = WrappingAdd(x, tmthing->radius);
	tmbbox[std::to_underlying(BoxEdge::Left)] = WrappingSub(x, tmthing->radius);

	validcount2++; // used to make sure we only process a line once

	xl = P_GetSafeBlockX(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Left)], bmaporgx));
	xh = P_GetSafeBlockX(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Right)], bmaporgx));
	yl = P_GetSafeBlockY(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Bottom)], bmaporgy));
	yh = P_GetSafeBlockY(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Top)], bmaporgy));

	for(bx = xl; bx <= xh; bx++)
		for(by = yl; by <= yh; by++)
			P_BlockLinesIterator2(bx, by, PIT_GetSectors);

	// Add the sector of the (x,y) point to sector_list.

	sector_list = P_AddSecnode(thing->subsector->sector, thing, sector_list);

	// Now delete any nodes that won't be used. These are the ones where
	// m_thing is still NULL.

	node = sector_list;
	while(node)
	{
		if(node->m_thing == nullptr)
		{
			if(node == sector_list)
				sector_list = node->m_tnext;
			node = P_DelSecnode(node);
		}
		else
			node = node->m_tnext;
	}

	/* cph -
	* This is the strife we get into for using global variables. tmthing
	*  is being used by several different functions calling
	*  P_BlockThingIterator, including functions that can be called *from*
	*  P_BlockThingIterator. Using a global tmthing is not reentrant.
	* OTOH for Boom/MBF demos we have to preserve the buggy behavior.
	*  Fun. We restore its previous value unless we're in a Boom/MBF demo.
	*/
	if(!prboom_comp[std::to_underlying(PrboomComp::ForceLxdoomDemoCompatibility)].state)
		if((compatibility_level < CompLevel::BoomCompatibility) ||
			(compatibility_level >= CompLevel::Prboom3))
			tmthing = saved_tmthing;
	/* And, duh, the same for tmx/y - cph 2002/09/22
	* And for tmbbox - cph 2003/08/10 */
	if((compatibility_level < CompLevel::BoomCompatibility) /* ||
      (compatibility_level >= prboom_4_compatibility) */)
	{
		tmx = saved_tmx, tmy = saved_tmy;
		if(tmthing)
		{
			tmbbox[std::to_underlying(BoxEdge::Top)] = WrappingAdd(tmy, tmthing->radius);
			tmbbox[std::to_underlying(BoxEdge::Bottom)] = WrappingSub(tmy, tmthing->radius);
			tmbbox[std::to_underlying(BoxEdge::Right)] = WrappingAdd(tmx, tmthing->radius);
			tmbbox[std::to_underlying(BoxEdge::Left)] = WrappingSub(tmx, tmthing->radius);
		}
	}
}

/* cphipps 2004/08/30 -
 * Must clear tmthing at tic end, as it might contain a pointer to a removed thinker, or the level might have ended/been ended and we clear the objects it was pointing too. Hopefully we don't need to carry this between tics for sync. */
void P_MapStart()
{
	if(tmthing) Log::Fatal("P_MapStart: tmthing set!");
}
void P_MapEnd()
{
	tmthing = nullptr;
}

// heretic

static mobj_t* onmobj; // generic global onmobj...used for landing on pods/players

dboolean P_TestMobjLocation(mobj_t* mobj)
{
	int flags; // not MobjFlag: upstream truncates to int, see below

	// Truncates on purpose, as upstream: flags is 64 bits but upstream keeps it in an int,
	// so bits 32-63 are lost when it is written back below.
	flags = static_cast<int>(std::to_underlying(mobj->flags));
	mobj->flags -= MobjFlag::Pickup;
	if(P_CheckPosition(mobj, mobj->x, mobj->y))
	{
		// XY is ok, now check Z
		// The truncated copy: the original bits 32-63 are gone, replaced by copies of bit 31
		mobj->flags = static_cast<MobjFlag>(static_cast<uint64_t>(flags));
		if((mobj->z < mobj->floorz)
			|| (mobj->z + mobj->height > mobj->ceilingz))
		{
			// Bad Z
			return (false);
		}
		return (true);
	}
	mobj->flags = static_cast<MobjFlag>(static_cast<uint64_t>(flags)); // the truncated copy
	return (false);
}

static dboolean PIT_CheckOnmobjZ(mobj_t* thing)
{
	fixed_t blockdist;

	if((thing->flags & (MobjFlag::Solid | MobjFlag::Special | MobjFlag::Shootable)) == MobjFlag{})
	{
		// Can't hit thing
		return (true);
	}
	blockdist = thing->radius + tmthing->radius;
	if(abs(thing->x - tmx) >= blockdist || abs(thing->y - tmy) >= blockdist)
	{
		// Didn't hit thing
		return (true);
	}
	if(thing == tmthing)
	{
		// Don't clip against self
		return (true);
	}
	if(tmthing->z > thing->z + thing->height)
	{
		return (true);
	}
	else if(tmthing->z + tmthing->height < thing->z)
	{
		// under thing
		return (true);
	}
	if((thing->flags & MobjFlag::Solid) != MobjFlag{})
	{
		onmobj = thing;
	}
	return ((thing->flags & MobjFlag::Solid) == MobjFlag{});
}

// Checks if the new Z position is legal
mobj_t* P_CheckOnmobj(mobj_t* thing)
{
	int xl, xh, yl, yh, bx, by;
	sector_t* newsec;
	fixed_t x;
	fixed_t y;
	mobj_t oldmo;

	x = thing->x;
	y = thing->y;
	tmthing = thing;
	tmflags = thing->flags;
	oldmo = *thing; // save the old mobj before the fake zmovement
	P_FakeZMovement(tmthing);

	tmx = x;
	tmy = y;

	tmbbox[std::to_underlying(BoxEdge::Top)] = WrappingAdd(y, tmthing->radius);
	tmbbox[std::to_underlying(BoxEdge::Bottom)] = WrappingSub(y, tmthing->radius);
	tmbbox[std::to_underlying(BoxEdge::Right)] = WrappingAdd(x, tmthing->radius);
	tmbbox[std::to_underlying(BoxEdge::Left)] = WrappingSub(x, tmthing->radius);

	newsec = R_PointInSector(x, y);
	ceilingline = nullptr;

	//
	// the base floor / ceiling is from the subsector that contains the
	// point.  Any contacted lines the step closer together will adjust them
	//
	tmfloorz = tmdropoffz = newsec->floorheight;
	tmceilingz = newsec->ceilingheight;
	tmfloorpic = newsec->floorpic;

	validcount++;
	numspechit = 0;

	if((tmflags & MobjFlag::NoClip) != MobjFlag{})
		return nullptr;

	//
	// check things first, possibly picking things up
	// the bounding box is extended by MaxRadius because mobj_ts are grouped
	// into mapblocks based on their origin point, and can overlap into adjacent
	// blocks by up to MaxRadius units
	//
	xl = (WrappingSub(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Left)], bmaporgx), MaxRadius)) >> MapBlockShift;
	xh = (WrappingAdd(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Right)], bmaporgx), MaxRadius)) >> MapBlockShift;
	yl = (WrappingSub(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Bottom)], bmaporgy), MaxRadius)) >> MapBlockShift;
	yh = (WrappingAdd(WrappingSub(tmbbox[std::to_underlying(BoxEdge::Top)], bmaporgy), MaxRadius)) >> MapBlockShift;

	for(bx = xl; bx <= xh; bx++)
		for(by = yl; by <= yh; by++)
			if(!P_BlockThingsIterator(bx, by, PIT_CheckOnmobjZ))
			{
				*tmthing = oldmo;
				return onmobj;
			}
	*tmthing = oldmo;
	return nullptr;
}

void P_FakeZMovement(mobj_t* mo)
{
	int dist;
	int delta;
	//
	// adjust height
	//
	mo->z += mo->momz;
	if((mo->flags & MobjFlag::Float) != MobjFlag{} && mo->target)
	{
		// float down towards target if too close
		if((mo->flags & MobjFlag::SkullFly) == MobjFlag{} && (mo->flags & MobjFlag::InFloat) == MobjFlag{})
		{
			dist =
				P_AproxDistance(mo->x - mo->target->x, mo->y - mo->target->y);
			delta = (mo->target->z + (mo->height >> 1)) - mo->z;
			if(delta < 0 && dist < -(delta * 3))
				mo->z -= FloatSpeed;
			else if(delta > 0 && dist < (delta * 3))
				mo->z += FloatSpeed;
		}
	}
	if(mo->player && (mo->flags2 & MobjFlag2::Fly) != MobjFlag2{} && !(mo->z <= mo->floorz)
		&& leveltime & 2)
	{
		mo->z += finesine[(FineAngles / 20 * leveltime >> 2) & FineMask];
	}

	//
	// clip movement
	//
	if(mo->z <= mo->floorz)
	{
		// Hit the floor
		mo->z = mo->floorz;
		if(mo->momz < 0)
		{
			mo->momz = 0;
		}
		if((mo->flags & MobjFlag::SkullFly) != MobjFlag{})
		{
			// The skull slammed into something
			mo->momz = -mo->momz;
		}
		if(mo->info->crashstate != StateId::Null && (mo->flags & MobjFlag::Corpse) != MobjFlag{})
		{
			return;
		}
	}
	else if((mo->flags2 & MobjFlag2::LoGrav) != MobjFlag2{})
	{
		fixed_t gravity = P_MobjGravity(mo);

		if(mo->momz == 0)
			mo->momz = -(gravity >> 3) * 2;
		else
			mo->momz -= gravity >> 3;
	}
	else if((mo->flags & MobjFlag::NoGravity) == MobjFlag{})
	{
		fixed_t gravity = P_MobjGravity(mo);

		if(mo->momz == 0)
			mo->momz = -gravity * 2;
		else
			mo->momz -= gravity;
	}

	if(mo->z + mo->height > mo->ceilingz)
	{
		// hit the ceiling
		if(mo->momz > 0)
			mo->momz = 0;
		mo->z = mo->ceilingz - mo->height;
		if((mo->flags & MobjFlag::SkullFly) != MobjFlag{})
		{
			// the skull slammed into something
			mo->momz = -mo->momz;
		}
	}
}

void P_AppendSpecHit(line_t* ld)
{
	// 1/11/98 killough: remove limit on lines hit, by array doubling
	if(numspechit >= spechit_max)
	{
		spechit_max = spechit_max ? spechit_max * 2 : 8;
		spechit = static_cast<line_t**>(Z_Realloc(spechit, sizeof *spechit * spechit_max)); // killough
	}
	spechit[numspechit++] = ld;
	// e6y: Spechits overrun emulation code
	if(numspechit > 8 && demo_compatibility)
	{
		static spechit_overrun_param_t spechit_overrun_param = {
			nullptr, // line_t *line;

			&spechit,    // line_t **spechit;
			&numspechit, // int *numspechit;

			tmbbox,      // fixed_t *tmbbox[4];
			&tmfloorz,   // fixed_t *tmfloorz;
			&tmceilingz, // fixed_t *tmceilingz;

			&crushchange, // int *crushchange;
			&nofit,       // dboolean *nofit;
		};
		spechit_overrun_param.line = ld;
		SpechitOverrun(&spechit_overrun_param);
	}
}

// hexen

static dboolean PTR_BounceTraverse(intercept_t* in)
{
	line_t* li;

	if(!in->isaline)
		Log::Fatal("PTR_BounceTraverse: not a line?");

	li = in->d.line;

	if((li->flags & LineFlag::BlockEverything) != LineFlag{})
		goto bounceblocking;

	if((li->flags & LineFlag::TwoSided) == LineFlag{})
	{
		if(P_PointOnLineSide(slidemo->x, slidemo->y, li))
			return true; // don't hit the back side
		goto bounceblocking;
	}

	P_LineOpening(li, slidemo); // set open
	if(line_opening.range < slidemo->height)
		goto bounceblocking; // doesn't fit

	if(line_opening.top - slidemo->z < slidemo->height)
		goto bounceblocking; // mobj is too high
	return true;             // this line doesn't block movement

	// the line does block movement, see if it is closer than best so far
bounceblocking:
	if(in->frac < bestslidefrac)
	{
		bestslidefrac = in->frac;
		bestslideline = li;
	}
	return false; // stop
}

void P_BounceWall(mobj_t* mo)
{
	fixed_t leadx, leady;
	int side;
	angle_t lineangle, moveangle, deltaangle;
	fixed_t movelen;

	slidemo = mo;

	//
	// trace along the three leading corners
	//
	if(mo->momx > 0)
	{
		leadx = WrappingAdd(mo->x, mo->radius);
	}
	else
	{
		leadx = WrappingSub(mo->x, mo->radius);
	}
	if(mo->momy > 0)
	{
		leady = WrappingAdd(mo->y, mo->radius);
	}
	else
	{
		leady = WrappingSub(mo->y, mo->radius);
	}
	bestslidefrac = FRACUNIT + 1;
	P_PathTraverse(leadx, leady, WrappingAdd(leadx, mo->momx), WrappingAdd(leady, mo->momy),
		PathTraverseFlag::AddLines, PTR_BounceTraverse);

	side = P_PointOnLineSide(mo->x, mo->y, bestslideline);
	lineangle = R_PointToAngle2(0, 0, bestslideline->dx, bestslideline->dy);
	if(side == 1)
		lineangle += Angle180;
	moveangle = R_PointToAngle2(0, 0, mo->momx, mo->momy);
	deltaangle = (2 * lineangle) - moveangle;

	lineangle >>= AngleToFineShift;
	deltaangle >>= AngleToFineShift;

	movelen = P_AproxDistance(mo->momx, mo->momy);
	movelen = FixedMul(movelen, 0.75 * FRACUNIT); // friction
	if(movelen < FRACUNIT)
		movelen = 2 * FRACUNIT;
	mo->momx = FixedMul(movelen, finecosine[deltaangle]);
	mo->momy = FixedMul(movelen, finesine[deltaangle]);
}

static dboolean PIT_ThrustStompThing(mobj_t* thing)
{
	fixed_t blockdist;

	if((thing->flags & MobjFlag::Shootable) == MobjFlag{})
		return true;

	blockdist = thing->radius + tsthing->radius;
	if(abs(thing->x - tsthing->x) >= blockdist ||
		abs(thing->y - tsthing->y) >= blockdist ||
		(thing->z > tsthing->z + tsthing->height))
		return true; // didn't hit it

	if(thing == tsthing)
		return true; // don't clip against self

	P_DamageMobj(thing, tsthing, tsthing, 10001);
	tsthing->special_args[1] = 1; // Mark thrust thing as bloody

	return true;
}

void PIT_ThrustSpike(mobj_t* actor)
{
	int xl, xh, yl, yh, bx, by;
	int x0, x2, y0, y2;

	tsthing = actor;

	x0 = WrappingSub(actor->x, actor->info->radius);
	x2 = WrappingAdd(actor->x, actor->info->radius);
	y0 = WrappingSub(actor->y, actor->info->radius);
	y2 = WrappingAdd(actor->y, actor->info->radius);

	xl = (WrappingSub(WrappingSub(x0, bmaporgx), MaxRadius)) >> MapBlockShift;
	xh = (WrappingAdd(WrappingSub(x2, bmaporgx), MaxRadius)) >> MapBlockShift;
	yl = (WrappingSub(WrappingSub(y0, bmaporgy), MaxRadius)) >> MapBlockShift;
	yh = (WrappingAdd(WrappingSub(y2, bmaporgy), MaxRadius)) >> MapBlockShift;

	// stomp on any things contacted
	for(bx = xl; bx <= xh; bx++)
		for(by = yl; by <= yh; by++)
			P_BlockThingsIterator(bx, by, PIT_ThrustStompThing);
}

static void CheckForPushSpecial(line_t* line, int side, mobj_t* mobj)
{
	if(line->special)
	{
		if((mobj->flags2 & MobjFlag2::PushWall) != MobjFlag2{})
		{
			P_ActivateLine(line, mobj, side, LineActivation::Push);
		}
		else if((mobj->flags2 & MobjFlag2::Impact) != MobjFlag2{})
		{
			// TODO: possible "missile activates impact lines" mapinfo flag
			// By default, hexen always has this flag
			if(hexen || (mobj->flags & MobjFlag::Missile) == MobjFlag{} ||
				!mobj->target)
			{
				P_ActivateLine(line, mobj, side, LineActivation::Impact);
			}
			else
			{
				P_ActivateLine(line, mobj->target, side, LineActivation::Impact);
			}
		}
	}
}

static dboolean Hexen_P_TryMove(mobj_t* thing, fixed_t x, fixed_t y)
{
	fixed_t oldx, oldy;
	int side, oldside;
	line_t* ld;

	floatok = false;
	if(!P_CheckPosition(thing, x, y))
	{
		// Solid wall or thing
		if(!BlockingMobj || BlockingMobj->player || !thing->player)
		{
			goto pushline;
		}
		else if(BlockingMobj->z + BlockingMobj->height - thing->z
			> 24 * FRACUNIT
			|| (BlockingMobj->subsector->sector->ceilingheight
				- (BlockingMobj->z + BlockingMobj->height) <
				thing->height)
			|| (tmceilingz - (BlockingMobj->z + BlockingMobj->height) <
				thing->height))
		{
			goto pushline;
		}
	}
	if((thing->flags & MobjFlag::NoClip) == MobjFlag{})
	{
		if(tmceilingz - tmfloorz < thing->height)
		{
			// Doesn't fit
			goto pushline;
		}
		floatok = true;
		if((thing->flags & MobjFlag::Teleport) == MobjFlag{}
			&& tmceilingz - thing->z < thing->height
			&& thing->type != MobjType::HexenLightningCeiling
			&& (thing->flags2 & MobjFlag2::Fly) == MobjFlag2{})
		{
			// mobj must lower itself to fit
			goto pushline;
		}
		if((thing->flags2 & MobjFlag2::Fly) != MobjFlag2{})
		{
			if(thing->z + thing->height > tmceilingz)
			{
				thing->momz = -8 * FRACUNIT;
				goto pushline;
			}
			else if(thing->z < tmfloorz
				&& tmfloorz - tmdropoffz > 24 * FRACUNIT)
			{
				thing->momz = 8 * FRACUNIT;
				goto pushline;
			}
		}
		if((thing->flags & MobjFlag::Teleport) == MobjFlag{}
			// The Minotaur floor fire (HEXEN_MT_MNTRFX2) can step up any amount
			&& thing->type != MobjType::HexenMntrfx2 && thing->type != MobjType::HexenLightningFloor
			&& tmfloorz - thing->z > 24 * FRACUNIT)
		{
			goto pushline;
		}
		if((thing->flags & (MobjFlag::DropOff | MobjFlag::Float)) == MobjFlag{} &&
			(tmfloorz - tmdropoffz > 24 * FRACUNIT) &&
			(thing->flags2 & MobjFlag2::Blasted) == MobjFlag2{})
		{
			// Can't move over a dropoff unless it's been blasted
			return (false);
		}
		if((thing->flags2 & MobjFlag2::CantLeaveFloorpic) != MobjFlag2{}
			&& (tmfloorpic != thing->subsector->sector->floorpic
				|| tmfloorz - thing->z != 0))
		{
			// must stay within a sector of a certain floor type
			return false;
		}
	}

	//
	// the move is ok, so link the thing into its new position
	//
	P_UnsetThingPosition(thing);

	oldx = thing->x;
	oldy = thing->y;
	thing->floorz = tmfloorz;
	thing->ceilingz = tmceilingz;
	thing->floorpic = tmfloorpic;
	thing->x = x;
	thing->y = y;

	P_SetThingPosition(thing);

	if((thing->flags2 & MobjFlag2::FootClip) != MobjFlag2{})
	{
		if(thing->z == thing->subsector->sector->floorheight
			&& P_GetThingFloorType(thing) >= FloorType::Liquid)
		{
			thing->floorclip = 10 * FRACUNIT;
		}
		else
		{
			thing->floorclip = 0;
		}
	}

	//
	// if any special lines were hit, do the effect
	//
	if((thing->flags & (MobjFlag::Teleport | MobjFlag::NoClip)) == MobjFlag{})
	{
		while(numspechit > 0)
		{
			numspechit--;
			// see if the line was crossed
			ld = spechit[numspechit];
			side = P_PointOnLineSide(thing->x, thing->y, ld);
			oldside = P_PointOnLineSide(oldx, oldy, ld);
			if(side != oldside)
			{
				if(ld->special)
				{
					map_format.cross_special_line(ld, oldside, thing, false);
				}
			}
		}
	}
	return true;

pushline:
	if((thing->flags & (MobjFlag::Teleport | MobjFlag::NoClip)) == MobjFlag{})
	{
		int numSpecHitTemp;

		if((tmthing->flags2 & MobjFlag2::Blasted) != MobjFlag2{})
		{
			P_DamageMobj(tmthing, nullptr, nullptr, tmthing->info->mass >> 5);
		}
		numSpecHitTemp = numspechit;
		while(numSpecHitTemp > 0)
		{
			numSpecHitTemp--;
			// see if the line was crossed
			ld = spechit[numSpecHitTemp];
			side = P_PointOnLineSide(thing->x, thing->y, ld);
			CheckForPushSpecial(ld, side, thing);
		}
	}
	return false;
}

// The Hexen special of a line or thing that a puzzle item can be used on (UsePuzzleItem).
static constexpr int32_t UsePuzzleItemSpecial = 129;

static mobj_t* PuzzleItemUser;
static int PuzzleItemType;
static dboolean PuzzleActivated;

#include "hexen/p_acs.hpp"

static dboolean PTR_PuzzleItemTraverse(intercept_t* in)
{
	mobj_t* mobj;
	byte args[3];
	SfxId sound;

	if(in->isaline)
	{
		// Check line
		if(in->d.line->special != UsePuzzleItemSpecial)
		{
			P_LineOpening(in->d.line, nullptr);
			if(line_opening.range <= 0)
			{
				sound = SfxId::None;
				if(PuzzleItemUser->player)
				{
					switch(PuzzleItemUser->player->pclass)
					{
						case PClass::Fighter:
							sound = SfxId::HexenPuzzleFailFighter;
							break;
						case PClass::Cleric:
							sound = SfxId::HexenPuzzleFailCleric;
							break;
						case PClass::Mage:
							sound = SfxId::HexenPuzzleFailMage;
							break;
						default:
							sound = SfxId::None;
							break;
					}
				}
				S_StartMobjSound(PuzzleItemUser, sound);
				return false; // can't use through a wall
			}
			return true; // Continue searching
		}
		if(P_PointOnLineSide(PuzzleItemUser->x, PuzzleItemUser->y,
			in->d.line) == 1)
		{
			// Don't use back sides
			return false;
		}
		if(PuzzleItemType != in->d.line->special_args[0])
		{
			// Item type doesn't match
			return false;
		}

		// Construct an args[] array that would contain the values from
		// the line that would be passed by Vanilla Hexen.
		args[0] = in->d.line->special_args[2];
		args[1] = in->d.line->special_args[3];
		args[2] = in->d.line->special_args[4];

		P_StartACS(in->d.line->special_args[1], 0, args, PuzzleItemUser, in->d.line, 0);
		in->d.line->special = 0;
		PuzzleActivated = true;
		return false; // Stop searching
	}
	// Check thing
	mobj = in->d.thing;
	if(mobj->special != UsePuzzleItemSpecial)
	{
		// Wrong special
		return true;
	}
	if(PuzzleItemType != mobj->special_args[0])
	{
		// Item type doesn't match
		return true;
	}

	args[0] = mobj->special_args[2];
	args[1] = mobj->special_args[3];
	args[2] = mobj->special_args[4];

	P_StartACS(mobj->special_args[1], 0, args, PuzzleItemUser, nullptr, 0);
	mobj->special = 0;
	PuzzleActivated = true;
	return false; // Stop searching
}

dboolean P_UsePuzzleItem(player_t* player, int itemType)
{
	int angle;
	fixed_t x1, y1, x2, y2;

	PuzzleItemType = itemType;
	PuzzleItemUser = player->mo;
	PuzzleActivated = false;
	angle = player->mo->angle >> AngleToFineShift;
	x1 = player->mo->x;
	y1 = player->mo->y;
	x2 = x1 + (UseRange >> FRACBITS) * finecosine[angle];
	y2 = y1 + (UseRange >> FRACBITS) * finesine[angle];
	P_PathTraverse(x1, y1, x2, y2, PathTraverseFlag::AddLines | PathTraverseFlag::AddThings,
		PTR_PuzzleItemTraverse);
	return PuzzleActivated;
}

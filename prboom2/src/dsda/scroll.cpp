// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Scroll

#include "m_fixed.hpp"
#include "p_tick.hpp"
#include "r_state.hpp"

#include "scroll.hpp"

static void dsda_UpdateSideScrollerPosition(scroll_t* s, fixed_t dx, fixed_t dy)
{
	side_t* side;

	if(!dx && !dy)
		return;

	side = sides + s->affectee;
	if(ScrollsWholeSide(*s))
	{
		side->textureoffset = WrappingAdd(side->textureoffset, dx);
		side->rowoffset = WrappingAdd(side->rowoffset, dy);
	}
	else
	{
		const SideScrollPart parts = SideScrollParts(*s);

		if((parts & SideScrollPart::Top) != SideScrollPart{})
		{
			side->textureoffset_top = WrappingAdd(side->textureoffset_top, dx);
			side->rowoffset_top = WrappingAdd(side->rowoffset_top, dy);
		}

		if((parts & SideScrollPart::Mid) != SideScrollPart{})
		{
			side->textureoffset_mid = WrappingAdd(side->textureoffset_mid, dx);
			side->rowoffset_mid = WrappingAdd(side->rowoffset_mid, dy);
		}

		if((parts & SideScrollPart::Bottom) != SideScrollPart{})
		{
			side->textureoffset_bottom = WrappingAdd(side->textureoffset_bottom, dx);
			side->rowoffset_bottom = WrappingAdd(side->rowoffset_bottom, dy);
		}
	}
}

static void dsda_UpdateFloorScrollerPosition(scroll_t* s, fixed_t dx, fixed_t dy)
{
	sector_t* sec;

	if(!dx && !dy)
		return;

	sec = sectors + s->affectee;
	sec->floor_xoffs = WrappingAdd(sec->floor_xoffs, dx);
	sec->floor_yoffs = WrappingAdd(sec->floor_yoffs, dy);
}

static void dsda_UpdateCeilingScrollerPosition(scroll_t* s, fixed_t dx, fixed_t dy)
{
	sector_t* sec;

	if(!dx && !dy)
		return;

	sec = sectors + s->affectee;
	sec->ceiling_xoffs = WrappingAdd(sec->ceiling_xoffs, dx);
	sec->ceiling_yoffs = WrappingAdd(sec->ceiling_yoffs, dy);
}

static void dsda_UpdateFloorCarryScrollerPosition(scroll_t* s, fixed_t dx, fixed_t dy)
{
	sector_t* sec;
	fixed_t height;
	fixed_t waterheight;
	msecnode_t* node;
	mobj_t* thing;

	if(!dx && !dy)
		return;

	// killough 3/7/98: Carry things on floor
	// killough 3/20/98: use new sector list which reflects true members
	// killough 3/27/98: fix carrier bug
	// killough 4/4/98: Underwater, carry things even w/o gravity

	sec = sectors + s->affectee;
	height = sec->floorheight;
	waterheight = sec->heightsec != -1 &&
		sectors[sec->heightsec].floorheight > height
		? sectors[sec->heightsec].floorheight
		: INT_MIN;

	for(node = sec->touching_thinglist; node; node = node->m_snext)
	{
		thing = node->m_thing;

		// Move objects only if on floor or underwater, non-floating, and clipped
		if(
			(thing->flags & MobjFlag::NoClip) == MobjFlag{} && (
				!((thing->flags & MobjFlag::NoGravity) != MobjFlag{} || thing->z > height) ||
				thing->z < waterheight
			)
		)
		{
			thing->momx += dx;
			thing->momy += dy;
			thing->intflags |= MobjIntFlag::Scrolling;
		}
	}
}

static void dsda_UpdateControlScroller(control_scroll_t* s)
{
	fixed_t dx;
	fixed_t dy;

	dx = s->scroll.dx;
	dy = s->scroll.dy;

	if(s->control != -1)
	{
		const fixed_t height = WrappingAdd(sectors[s->control].floorheight, sectors[s->control].ceilingheight);
		const fixed_t delta = WrappingSub(height, s->last_height);

		s->last_height = height;

		dx = FixedMul(dx, delta);
		dy = FixedMul(dy, delta);
	}

	if(s->accel)
	{
		s->vdx += dx;
		s->vdy += dy;
	}
	else
	{
		s->vdx = dx;
		s->vdy = dy;
	}
}

void dsda_UpdateControlSideScroller(control_scroll_t* s)
{
	dsda_UpdateControlScroller(s);
	dsda_UpdateSideScrollerPosition(&s->scroll, s->vdx, s->vdy);
}

void dsda_UpdateSideScroller(scroll_t* s)
{
	dsda_UpdateSideScrollerPosition(s, s->dx, s->dy);
}

void dsda_UpdateControlFloorScroller(control_scroll_t* s)
{
	dsda_UpdateControlScroller(s);
	dsda_UpdateFloorScrollerPosition(&s->scroll, s->vdx, s->vdy);
}

void dsda_UpdateFloorScroller(scroll_t* s)
{
	dsda_UpdateFloorScrollerPosition(s, s->dx, s->dy);
}

void dsda_UpdateControlCeilingScroller(control_scroll_t* s)
{
	dsda_UpdateControlScroller(s);
	dsda_UpdateCeilingScrollerPosition(&s->scroll, s->vdx, s->vdy);
}

void dsda_UpdateCeilingScroller(scroll_t* s)
{
	dsda_UpdateCeilingScrollerPosition(s, s->dx, s->dy);
}

void dsda_UpdateControlFloorCarryScroller(control_scroll_t* s)
{
	dsda_UpdateControlScroller(s);
	dsda_UpdateFloorCarryScrollerPosition(&s->scroll, s->vdx, s->vdy);
}

void dsda_UpdateFloorCarryScroller(scroll_t* s)
{
	dsda_UpdateFloorScrollerPosition(s, s->dx, s->dy);
}

void dsda_UpdateZDoomFloorScroller(scroll_t* s)
{
	sector_t* sec;

	if(!s->dx && !s->dy)
		return;

	sec = sectors + s->affectee;

	const ScrollFlag scroll_flags = ScrollFlags(*s);

	if((scroll_flags & ScrollFlag::Texture) != ScrollFlag{})
	{
		sec->floor_xoffs -= s->dx;
		sec->floor_yoffs += s->dy;
	}

	if((scroll_flags & ScrollFlag::Things) != ScrollFlag{})
	{
		fixed_t height;
		fixed_t waterheight;
		msecnode_t* node;
		mobj_t* thing;

		height = sec->floorheight;
		waterheight = sec->heightsec != -1 &&
			sectors[sec->heightsec].floorheight > height
			? sectors[sec->heightsec].floorheight
			: INT_MIN;

		for(node = sec->touching_thinglist; node; node = node->m_snext)
		{
			thing = node->m_thing;

			// Move objects only if on floor or underwater, non-floating, and clipped
			if(
				(thing->flags & MobjFlag::NoClip) == MobjFlag{} && (
					!((thing->flags & MobjFlag::NoGravity) != MobjFlag{} || thing->z > height) ||
					thing->z < waterheight
				)
			)
			{
				dboolean scroll_it;

				scroll_it = false;
				if(thing->type == MobjType::Skull || (thing->flags & MobjFlag::CountKill) != MobjFlag{})
				{
					if((scroll_flags & ScrollFlag::Monster) != ScrollFlag{})
						scroll_it = true;
				}
				else if(thing->player)
				{
					if((scroll_flags & ScrollFlag::Player) != ScrollFlag{})
						scroll_it = true;
				}
				else
				{
					if((scroll_flags & ScrollFlag::Static) != ScrollFlag{})
						scroll_it = true;
				}

				if(scroll_it)
				{
					thing->momx += s->dx * 3 / 32;
					thing->momy += s->dy * 3 / 32;
					thing->intflags |= MobjIntFlag::Scrolling;
				}
			}
		}
	}
}

void dsda_UpdateZDoomCeilingScroller(scroll_t* s)
{
	sector_t* sec;

	if(!s->dx && !s->dy)
		return;

	sec = sectors + s->affectee;

	const ScrollFlag scroll_flags = ScrollFlags(*s);

	if((scroll_flags & ScrollFlag::Texture) != ScrollFlag{})
	{
		sec->ceiling_xoffs -= s->dx;
		sec->ceiling_yoffs += s->dy;
	}

	if((scroll_flags & ScrollFlag::Things) != ScrollFlag{})
	{
		msecnode_t* node;
		mobj_t* thing;

		for(node = sec->touching_thinglist; node; node = node->m_snext)
		{
			thing = node->m_thing;

			if(
				(thing->flags & MobjFlag::NoClip) == MobjFlag{} &&
				(thing->flags & MobjFlag::SpawnCeiling) != MobjFlag{} &&
				(thing->flags & MobjFlag::NoGravity) != MobjFlag{} &&
				thing->z + thing->height == sec->ceilingheight
			)
			{
				dboolean scroll_it;

				scroll_it = false;
				if(thing->type == MobjType::Skull || (thing->flags & MobjFlag::CountKill) != MobjFlag{})
				{
					if((scroll_flags & ScrollFlag::Monster) != ScrollFlag{})
						scroll_it = true;
				}
				else if(thing->player)
				{
					if((scroll_flags & ScrollFlag::Player) != ScrollFlag{})
						scroll_it = true;
				}
				else
				{
					if((scroll_flags & ScrollFlag::Static) != ScrollFlag{})
						scroll_it = true;
				}

				if(scroll_it)
				{
					thing->momx = s->dx;
					thing->momy = s->dy;
					thing->intflags |= MobjIntFlag::Scrolling;
				}
			}
		}
	}
}

void dsda_UpdateThruster(scroll_t* s)
{
	sector_t* sec;
	msecnode_t* node;
	mobj_t* thing;

	if(!s->dx && !s->dy)
		return;

	sec = sectors + s->affectee;

	const ThrustFlag thrust_flags = ThrustFlags(*s);

	for(node = sec->touching_thinglist; node; node = node->m_snext)
	{
		dboolean thrust_it;

		thrust_it = false;
		thing = node->m_thing;

		if((thing->flags & MobjFlag::NoClip) != MobjFlag{})
			continue;

		if((thing->flags & MobjFlag::NoGravity) == MobjFlag{} && thing->z <= thing->floorz)
		{
			if((thrust_flags & ThrustFlag::Grounded) != ThrustFlag{})
				thrust_it = true;
		}
		else if(
			(thing->flags & MobjFlag::SpawnCeiling) != MobjFlag{} &&
			(thing->flags & MobjFlag::NoGravity) != MobjFlag{} &&
			thing->z + thing->height == sec->ceilingheight
		)
		{
			if((thrust_flags & ThrustFlag::Ceiling) != ThrustFlag{})
				thrust_it = true;
		}
		else if((thing->flags & MobjFlag::NoGravity) != MobjFlag{} || thing->z > thing->floorz)
		{
			if((thrust_flags & ThrustFlag::Airborne) != ThrustFlag{})
				thrust_it = true;
		}

		if(thrust_it)
		{
			thrust_it = false;

			if((thing->flags2 & MobjFlag2::WindThrust) != MobjFlag2{} && (thrust_flags & ThrustFlag::WindThrust) != ThrustFlag{})
				thrust_it = true;
			else if(thing->type == MobjType::Skull || (thing->flags & MobjFlag::CountKill) != MobjFlag{})
			{
				if((thrust_flags & ThrustFlag::Monster) != ThrustFlag{})
					thrust_it = true;
			}
			else if(thing->player)
			{
				if((thrust_flags & ThrustFlag::Player) != ThrustFlag{})
					thrust_it = true;
			}
			else if((thing->flags & MobjFlag::Missile) != MobjFlag{})
			{
				if((thrust_flags & ThrustFlag::Projectile) != ThrustFlag{})
					thrust_it = true;
			}
			else
			{
				if((thrust_flags & ThrustFlag::Static) != ThrustFlag{})
					thrust_it = true;
			}

			if(thrust_it)
			{
				thing->momx += s->dx;
				thing->momy += s->dy;
				thing->intflags |= MobjIntFlag::Scrolling;
			}
		}
	}
}

static void dsda_InitScroller(scroll_t* scroll, fixed_t dx, fixed_t dy, int affectee, int32_t flags)
{
	scroll->dx = dx;
	scroll->dy = dy;
	scroll->flags = flags;
	scroll->affectee = affectee;
}

static void dsda_InitControlScroller(control_scroll_t* scroll, int control, int accel)
{
	scroll->accel = accel;
	scroll->vdx = 0;
	scroll->vdy = 0;
	scroll->control = control;
	scroll->last_height = 0;

	if(scroll->control != -1)
		scroll->last_height = sectors[control].floorheight + sectors[control].ceilingheight;
}

void dsda_AddSideScroller(fixed_t dx, fixed_t dy, int affectee, int32_t flags)
{
	scroll_t* scroll;

	scroll = static_cast<scroll_t*>(Z_MallocLevel(sizeof(*scroll)));
	scroll->thinker.function = reinterpret_cast<think_t>(dsda_UpdateSideScroller);
	dsda_InitScroller(scroll, dx, dy, affectee, flags);
	P_AddThinker(&scroll->thinker);
}

void dsda_AddControlSideScroller(fixed_t dx, fixed_t dy,
	int control, int affectee, int accel, int32_t flags)
{
	control_scroll_t* scroll;

	scroll = static_cast<control_scroll_t*>(Z_MallocLevel(sizeof(*scroll)));
	scroll->scroll.thinker.function = reinterpret_cast<think_t>(dsda_UpdateControlSideScroller);
	dsda_InitScroller(&scroll->scroll, dx, dy, affectee, flags);
	dsda_InitControlScroller(scroll, control, accel);
	P_AddThinker(&scroll->scroll.thinker);
}

void dsda_AddFloorScroller(fixed_t dx, fixed_t dy, int affectee, int32_t flags)
{
	scroll_t* scroll;

	scroll = static_cast<scroll_t*>(Z_MallocLevel(sizeof(*scroll)));
	scroll->thinker.function = reinterpret_cast<think_t>(dsda_UpdateFloorScroller);
	dsda_InitScroller(scroll, dx, dy, affectee, flags);
	P_AddThinker(&scroll->thinker);
}

void dsda_AddControlFloorScroller(fixed_t dx, fixed_t dy,
	int control, int affectee, int accel, int32_t flags)
{
	control_scroll_t* scroll;

	scroll = static_cast<control_scroll_t*>(Z_MallocLevel(sizeof(*scroll)));
	scroll->scroll.thinker.function = reinterpret_cast<think_t>(dsda_UpdateControlFloorScroller);
	dsda_InitScroller(&scroll->scroll, dx, dy, affectee, flags);
	dsda_InitControlScroller(scroll, control, accel);
	P_AddThinker(&scroll->scroll.thinker);
}

void dsda_AddCeilingScroller(fixed_t dx, fixed_t dy, int affectee, int32_t flags)
{
	scroll_t* scroll;

	scroll = static_cast<scroll_t*>(Z_MallocLevel(sizeof(*scroll)));
	scroll->thinker.function = reinterpret_cast<think_t>(dsda_UpdateCeilingScroller);
	dsda_InitScroller(scroll, dx, dy, affectee, flags);
	P_AddThinker(&scroll->thinker);
}

void dsda_AddControlCeilingScroller(fixed_t dx, fixed_t dy,
	int control, int affectee, int accel, int32_t flags)
{
	control_scroll_t* scroll;

	scroll = static_cast<control_scroll_t*>(Z_MallocLevel(sizeof(*scroll)));
	scroll->scroll.thinker.function = reinterpret_cast<think_t>(dsda_UpdateControlCeilingScroller);
	dsda_InitScroller(&scroll->scroll, dx, dy, affectee, flags);
	dsda_InitControlScroller(scroll, control, accel);
	P_AddThinker(&scroll->scroll.thinker);
}

void dsda_AddFloorCarryScroller(fixed_t dx, fixed_t dy, int affectee, int32_t flags)
{
	scroll_t* scroll;

	scroll = static_cast<scroll_t*>(Z_MallocLevel(sizeof(*scroll)));
	scroll->thinker.function = reinterpret_cast<think_t>(dsda_UpdateFloorCarryScroller);
	dsda_InitScroller(scroll, dx, dy, affectee, flags);
	P_AddThinker(&scroll->thinker);
}

void dsda_AddControlFloorCarryScroller(fixed_t dx, fixed_t dy,
	int control, int affectee, int accel, int32_t flags)
{
	control_scroll_t* scroll;

	scroll = static_cast<control_scroll_t*>(Z_MallocLevel(sizeof(*scroll)));
	scroll->scroll.thinker.function = reinterpret_cast<think_t>(dsda_UpdateControlFloorCarryScroller);
	dsda_InitScroller(&scroll->scroll, dx, dy, affectee, flags);
	dsda_InitControlScroller(scroll, control, accel);
	P_AddThinker(&scroll->scroll.thinker);
}

void dsda_AddZDoomFloorScroller(fixed_t dx, fixed_t dy, int affectee, int32_t flags)
{
	scroll_t* scroll;

	scroll = static_cast<scroll_t*>(Z_MallocLevel(sizeof(*scroll)));
	scroll->thinker.function = reinterpret_cast<think_t>(dsda_UpdateZDoomFloorScroller);
	dsda_InitScroller(scroll, dx, dy, affectee, flags);
	P_AddThinker(&scroll->thinker);
}

void dsda_AddZDoomCeilingScroller(fixed_t dx, fixed_t dy, int affectee, int32_t flags)
{
	scroll_t* scroll;

	scroll = static_cast<scroll_t*>(Z_MallocLevel(sizeof(*scroll)));
	scroll->thinker.function = reinterpret_cast<think_t>(dsda_UpdateZDoomCeilingScroller);
	dsda_InitScroller(scroll, dx, dy, affectee, flags);
	P_AddThinker(&scroll->thinker);
}

void dsda_AddThruster(fixed_t dx, fixed_t dy, int affectee, int32_t flags)
{
	scroll_t* scroll;

	scroll = static_cast<scroll_t*>(Z_MallocLevel(sizeof(*scroll)));
	scroll->thinker.function = reinterpret_cast<think_t>(dsda_UpdateThruster);
	dsda_InitScroller(scroll, dx, dy, affectee, flags);
	P_AddThinker(&scroll->thinker);
}

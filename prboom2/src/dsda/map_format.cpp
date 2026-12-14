// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Map Format

#include <utility>

#include "doomstat.hpp"
#include "dsda/udmf.hpp"
#include "lprintf.hpp"
#include "p_spec.hpp"
#include "r_main.hpp"
#include "r_state.hpp"
#include "w_wad.hpp"

#include "dsda/args.hpp"

#include "map_format.hpp"

map_format_t map_format;

DoorType dsda_DoorType(int index)
{
	int special = lines[index].special;

	if(map_format.zdoom)
	{
		int lock;

		if(special == 13)
			lock = lines[index].special_args[3];
		else
			lock = lines[index].locknumber;

		switch(static_cast<ZDoomLock>(lock))
		{
			case ZDoomLock::None:
				return DoorType::None;
			case ZDoomLock::RedCard:
			case ZDoomLock::RedSkull:
			case ZDoomLock::Red:
			case ZDoomLock::Redx:
				return DoorType::Red;
			case ZDoomLock::BlueCard:
			case ZDoomLock::BlueSkull:
			case ZDoomLock::Blue:
			case ZDoomLock::Bluex:
				return DoorType::Blue;
			case ZDoomLock::YellowCard:
			case ZDoomLock::YellowSkull:
			case ZDoomLock::Yellow:
			case ZDoomLock::Yellowx:
				return DoorType::Yellow;
			default:
				return DoorType::Unknown;
		}
	}

	if(map_format.hexen)
	{
		if(special == 13 || special == 83)
			return DoorType::Unknown;

		return DoorType::None;
	}

	if(heretic && special > 34)
		return DoorType::None;

	if(GenLockedBase <= special && special < GenDoorBase)
	{
		special -= GenLockedBase;
		special = (special & GenLockedKeyMask) >> GenLockedKeyShift;
		if(!special || special == 7)
			return DoorType::Multiple;
		else
			// the generalized locked-door key bits map onto Red/Blue/Yellow
			return static_cast<DoorType>((special - 1) % 3);
	}

	switch(special)
	{
		case 26:
		case 32:
		case 99:
		case 133:
			return DoorType::Blue;
		case 27:
		case 34:
		case 136:
		case 137:
			return DoorType::Yellow;
		case 28:
		case 33:
		case 134:
		case 135:
			return DoorType::Red;
		default:
			return DoorType::None;
	}
}

dboolean dsda_IsDeathExitLine(int index)
{
	const sector_t* sec = lines[index].frontsector;

	if(raven) return false;

	if(sec->special < 32)
	{
		return (sec->special == 11);
	}
	else if(mbf21 && SectorSpecialHas(sec->special, BoomSectorFlag::Death))
	{
		const int i = BoomSectorDamageLevel(sec->special);

		return (i == 2);
	}

	return false;
}

dboolean dsda_IsDeathSecretExitLine(int index)
{
	const sector_t* sec = lines[index].frontsector;

	if(raven) return false;

	if(sec->special < 32)
	{
		return (sec->special == 11);
	}
	else if(mbf21 && SectorSpecialHas(sec->special, BoomSectorFlag::Death))
	{
		const int i = BoomSectorDamageLevel(sec->special);

		return (i == 3);
	}

	return false;
}

dboolean dsda_IsExitLine(int index)
{
	int special = lines[index].special;

	if(map_format.hexen)
		return special == 74 ||
			special == 75;

	return special == 11 ||
		special == 52 ||
		special == 197;
}

dboolean dsda_IsSecretExitLine(int index)
{
	int special = lines[index].special;

	if(map_format.hexen) return false;

	return special == 51 ||
		special == 124 ||
		special == 198;
}

dboolean dsda_IsTeleportLine(int index)
{
	int special = lines[index].special;

	if(map_format.hexen)
		return special == 70 ||
			special == 71;

	if(heretic)
		return special == 39;

	return special == 39 ||
		special == 97 ||
		special == 125 ||
		special == 126;
}

// Migrate some non-hexen data to hexen format
static void dsda_MigrateMobjInfo()
{
	int i;
	static dboolean migrated = false;

	if(hexen) return;

	if(map_format.zdoom && !migrated)
	{
		migrated = true;

		for(i = mobj_types_zero; i < num_mobj_types; ++i)
		{
			if((mobjinfo[i].flags & MobjFlag::CountKill) != MobjFlag{})
				mobjinfo[i].flags2 |= MobjFlag2::MonsterCross | MobjFlag2::PushWall | MobjFlag2::CanUseWalls;

			if((mobjinfo[i].flags & MobjFlag::Missile) != MobjFlag{})
				mobjinfo[i].flags2 |= MobjFlag2::ProjectileCross | MobjFlag2::Impact;
		}

		if(!raven)
		{
			mobjinfo[std::to_underlying(MobjType::Skull)].flags2 |= MobjFlag2::MonsterCross | MobjFlag2::PushWall | MobjFlag2::CanUseWalls;
			mobjinfo[std::to_underlying(MobjType::Player)].flags2 |= MobjFlag2::WindThrust | MobjFlag2::PushWall | MobjFlag2::CanUseWalls;
		}
	}
	else if(!map_format.zdoom && migrated)
	{
		migrated = false;

		for(i = mobj_types_zero; i < num_mobj_types; ++i)
		{
			if((mobjinfo[i].flags & MobjFlag::CountKill) != MobjFlag{})
				mobjinfo[i].flags2 -= (MobjFlag2::MonsterCross | MobjFlag2::PushWall | MobjFlag2::CanUseWalls);

			if((mobjinfo[i].flags & MobjFlag::Missile) != MobjFlag{})
				mobjinfo[i].flags2 -= (MobjFlag2::ProjectileCross | MobjFlag2::Impact);
		}

		if(!raven)
		{
			mobjinfo[std::to_underlying(MobjType::Skull)].flags2 -= (MobjFlag2::MonsterCross | MobjFlag2::PushWall | MobjFlag2::CanUseWalls);
			mobjinfo[std::to_underlying(MobjType::Player)].flags2 -= (MobjFlag2::WindThrust | MobjFlag2::PushWall | MobjFlag2::CanUseWalls);
		}
	}
}

extern "C" void P_SpawnCompatibleSectorSpecial(sector_t* sector, int i);
extern "C" void P_SpawnZDoomSectorSpecial(sector_t* sector, int i);

extern "C" void P_PlayerInCompatibleSector(player_t* player, sector_t* sector);
extern "C" void P_PlayerInZDoomSector(player_t* player, sector_t* sector);
extern "C" void P_PlayerInHereticSector(player_t* player, sector_t* sector);
extern "C" void P_PlayerInHexenSector(player_t* player, sector_t* sector);

extern "C" void P_SpawnCompatibleScroller(line_t* l, int i);
extern "C" void P_SpawnZDoomScroller(line_t* l, int i);

extern "C" void P_SpawnCompatibleFriction(line_t* l);
extern "C" void P_SpawnZDoomFriction(line_t* l);

extern "C" void P_SpawnCompatiblePusher(line_t* l);
extern "C" void P_SpawnZDoomPusher(line_t* l);

extern "C" void P_SpawnCompatibleExtra(line_t* l, int i);
extern "C" void P_SpawnZDoomExtra(line_t* l, int i);

extern "C" void P_CrossCompatibleSpecialLine(line_t* line, int side, mobj_t* thing, dboolean bossaction);
extern "C" void P_CrossZDoomSpecialLine(line_t* line, int side, mobj_t* thing, dboolean bossaction);
extern "C" void P_CrossHereticSpecialLine(line_t* line, int side, mobj_t* thing, dboolean bossaction);
extern "C" void P_CrossHexenSpecialLine(line_t* line, int side, mobj_t* thing, dboolean bossaction);

extern "C" void P_ShootCompatibleSpecialLine(mobj_t* thing, line_t* line);
extern "C" void P_ShootHexenSpecialLine(mobj_t* thing, line_t* line);

extern "C" dboolean P_TestActivateZDoomLine(line_t* line, mobj_t* mo, int side, LineActivation activationType);
extern "C" dboolean P_TestActivateHexenLine(line_t* line, mobj_t* mo, int side, LineActivation activationType);

extern "C" void P_PostProcessCompatibleLineSpecial(line_t* ld);
extern "C" void P_PostProcessHereticLineSpecial(line_t* ld);
extern "C" void P_PostProcessHexenLineSpecial(line_t* ld);
extern "C" void P_PostProcessZDoomLineSpecial(line_t* ld);

extern "C" void P_PostProcessCompatibleSidedefSpecial(side_t* sd, const char bottom[8], const char mid[8], const char top[8], sector_t* sec, int i);
extern "C" void P_PostProcessHereticSidedefSpecial(side_t* sd, const char bottom[8], const char mid[8], const char top[8], sector_t* sec, int i);
extern "C" void P_PostProcessHexenSidedefSpecial(side_t* sd, const char bottom[8], const char mid[8], const char top[8], sector_t* sec, int i);
extern "C" void P_PostProcessZDoomSidedefSpecial(side_t* sd, const char bottom[8], const char mid[8], const char top[8], sector_t* sec, int i);

extern "C" void P_AnimateCompatibleSurfaces();
extern "C" void P_AnimateHereticSurfaces();
extern "C" void P_AnimateHexenSurfaces();
extern "C" void P_AnimateZDoomSurfaces();

extern "C" void P_CheckCompatibleImpact(mobj_t*);
extern "C" void P_CheckHereticImpact(mobj_t*);
extern "C" void P_CheckZDoomImpact(mobj_t*);

extern "C" LineFlag P_TranslateHexenLineFlags(uint32_t raw_flags, LineActivation* activation);
extern "C" LineFlag P_TranslateZDoomLineFlags(uint32_t raw_flags, LineActivation* activation);
extern "C" LineFlag P_TranslateCompatibleLineFlags(uint32_t raw_flags, LineActivation* activation);

extern "C" void P_ApplyCompatibleSectorMovementSpecial(mobj_t*, int);
extern "C" void P_ApplyHereticSectorMovementSpecial(mobj_t*, int);

extern "C" dboolean P_MobjInCompatibleSector(mobj_t*);
extern "C" dboolean P_MobjInHereticSector(mobj_t*);
extern "C" dboolean P_MobjInHexenSector(mobj_t*);
extern "C" dboolean P_MobjInZDoomSector(mobj_t*);

extern "C" void P_CompatiblePlayerThrust(player_t* player, angle_t angle, fixed_t move);
extern "C" void P_HereticPlayerThrust(player_t* player, angle_t angle, fixed_t move);
extern "C" void P_HexenPlayerThrust(player_t* player, angle_t angle, fixed_t move);

extern "C" dboolean P_ExecuteZDoomLineSpecial(int special, int* args, line_t* line, int side, mobj_t* mo);
extern "C" dboolean P_ExecuteHexenLineSpecial(int special, int* args, line_t* line, int side, mobj_t* mo);

extern "C" void T_VerticalCompatibleDoor(vldoor_t* door);
extern "C" void T_VerticalHexenDoor(vldoor_t* door);

extern "C" void T_MoveCompatibleFloor(floormove_t*);
extern "C" void T_MoveHexenFloor(floormove_t*);

extern "C" void T_MoveCompatibleCeiling(ceiling_t* ceiling);
extern "C" void T_MoveHexenCeiling(ceiling_t* ceiling);

extern "C" int EV_CompatibleTeleport(short thing_id, int tag, line_t* line, int side, mobj_t* thing, TeleportFlag flags);
extern "C" int EV_HereticTeleport(short thing_id, int tag, line_t* line, int side, mobj_t* thing, TeleportFlag flags);

extern "C" void T_BuildHexenPillar(pillar_t* pillar);
extern "C" void T_BuildZDoomPillar(pillar_t* pillar);

extern "C" void T_CompatiblePlatRaise(plat_t* plat);
extern "C" void T_HexenPlatRaise(plat_t* plat);
extern "C" void T_ZDoomPlatRaise(plat_t* plat);

extern "C" void P_CreateTIDList();
extern "C" void dsda_BuildMobjThingIDList();

extern "C" void P_InsertMobjIntoTIDList(mobj_t* mobj, short tid);
extern "C" void dsda_AddMobjThingID(mobj_t* mo, short thing_id);

extern "C" void P_RemoveMobjFromTIDList(mobj_t* mobj);
extern "C" void dsda_RemoveMobjThingID(mobj_t* mo);

extern "C" void P_IterateCompatibleSpecHit(mobj_t* thing, fixed_t oldx, fixed_t oldy);
extern "C" void P_IterateZDoomSpecHit(mobj_t* thing, fixed_t oldx, fixed_t oldy);

static const map_format_t zdoom_map_format = {
	.zdoom = true,
	.hexen = true,
	.polyobjs = true,
	.acs = false,
	.thing_id = true,
	.sndseq = false,
	.animdefs = false,
	.doublesky = false,
	.map99 = false,
	.generalized_mask = ~0xff,
	.switch_activation = LineActivation::Use | LineActivation::Impact | LineActivation::Push,
	.init_sector_special = P_SpawnZDoomSectorSpecial,
	.player_in_special_sector = P_PlayerInZDoomSector,
	.mobj_in_special_sector = P_MobjInZDoomSector,
	.spawn_scroller = P_SpawnZDoomScroller,
	.spawn_friction = P_SpawnZDoomFriction,
	.spawn_pusher = P_SpawnZDoomPusher,
	.spawn_extra = P_SpawnZDoomExtra,
	.cross_special_line = P_CrossZDoomSpecialLine,
	.shoot_special_line = P_ShootHexenSpecialLine,
	.test_activate_line = P_TestActivateZDoomLine,
	.execute_line_special = P_ExecuteZDoomLineSpecial,
	.post_process_line_special = P_PostProcessZDoomLineSpecial,
	.post_process_sidedef_special = P_PostProcessZDoomSidedefSpecial,
	.animate_surfaces = P_AnimateZDoomSurfaces,
	.check_impact = P_CheckZDoomImpact,
	.translate_line_flags = P_TranslateZDoomLineFlags,
	.apply_sector_movement_special = P_ApplyHereticSectorMovementSpecial,
	.t_vertical_door = T_VerticalCompatibleDoor,
	.t_move_floor = T_MoveCompatibleFloor,
	.t_move_ceiling = T_MoveCompatibleCeiling,
	.t_build_pillar = T_BuildZDoomPillar,
	.t_plat_raise = T_ZDoomPlatRaise,
	.ev_teleport = EV_CompatibleTeleport,
	.player_thrust = P_CompatiblePlayerThrust,
	.build_mobj_thing_id_list = dsda_BuildMobjThingIDList,
	.add_mobj_thing_id = dsda_AddMobjThingID,
	.remove_mobj_thing_id = dsda_RemoveMobjThingID,
	.iterate_spechit = P_IterateZDoomSpecHit,
	.mapthing_size = sizeof(hexen_mapthing_t),
	.maplinedef_size = sizeof(hexen_maplinedef_t),
	.mt_push = MobjType::Push,
	.mt_pull = MobjType::Pull,
	.dn_polyanchor = 9300,
	.dn_polyspawn_start = 9301,
	.dn_polyspawn_hurt = 9303,
	.dn_polyspawn_end = 9303,
	.visibility = ThingVisibility::ZDoom | ThingVisibility::Doom,
};

static const map_format_t hexen_map_format = {
	.zdoom = false,
	.hexen = true,
	.polyobjs = true,
	.acs = true,
	.thing_id = true,
	.sndseq = true,
	.animdefs = true,
	.doublesky = true,
	.map99 = true,
	.generalized_mask = 0, // not used
	.switch_activation = LineActivation::Use | LineActivation::Impact,
	.init_sector_special = nullptr, // not used
	.player_in_special_sector = P_PlayerInHexenSector,
	.mobj_in_special_sector = P_MobjInHexenSector,
	.spawn_scroller = nullptr, // not used
	.spawn_friction = nullptr, // not used
	.spawn_pusher = nullptr,   // not used
	.spawn_extra = nullptr,    // not used
	.cross_special_line = P_CrossHexenSpecialLine,
	.shoot_special_line = P_ShootHexenSpecialLine,
	.test_activate_line = P_TestActivateHexenLine,
	.execute_line_special = P_ExecuteHexenLineSpecial,
	.post_process_line_special = P_PostProcessHexenLineSpecial,
	.post_process_sidedef_special = P_PostProcessHexenSidedefSpecial,
	.animate_surfaces = P_AnimateHexenSurfaces,
	.check_impact = nullptr, // not used
	.translate_line_flags = P_TranslateHexenLineFlags,
	.apply_sector_movement_special = P_ApplyHereticSectorMovementSpecial,
	.t_vertical_door = T_VerticalHexenDoor,
	.t_move_floor = T_MoveHexenFloor,
	.t_move_ceiling = T_MoveHexenCeiling,
	.t_build_pillar = T_BuildHexenPillar,
	.t_plat_raise = T_HexenPlatRaise,
	.ev_teleport = nullptr, // not used
	.player_thrust = P_HexenPlayerThrust,
	.build_mobj_thing_id_list = P_CreateTIDList,
	.add_mobj_thing_id = P_InsertMobjIntoTIDList,
	.remove_mobj_thing_id = P_RemoveMobjFromTIDList,
	.iterate_spechit = nullptr, // not used
	.mapthing_size = sizeof(hexen_mapthing_t),
	.maplinedef_size = sizeof(hexen_maplinedef_t),
	.mt_push = MobjType::Null,
	.mt_pull = MobjType::Null,
	.dn_polyanchor = 3000,
	.dn_polyspawn_start = 3001,
	.dn_polyspawn_hurt = -1,
	.dn_polyspawn_end = 3002,
	.visibility = ThingVisibility::Hexen,
};

static const map_format_t heretic_map_format = {
	.zdoom = false,
	.hexen = false,
	.polyobjs = false,
	.acs = false,
	.thing_id = false,
	.sndseq = false,
	.animdefs = false,
	.doublesky = false,
	.map99 = false,
	.generalized_mask = 0,
	.switch_activation = LineActivation::None, // not used
	.init_sector_special = P_SpawnCompatibleSectorSpecial,
	.player_in_special_sector = P_PlayerInHereticSector,
	.mobj_in_special_sector = P_MobjInHereticSector,
	.spawn_scroller = P_SpawnCompatibleScroller,
	.spawn_friction = P_SpawnCompatibleFriction,
	.spawn_pusher = P_SpawnCompatiblePusher,
	.spawn_extra = P_SpawnCompatibleExtra,
	.cross_special_line = P_CrossHereticSpecialLine,
	.shoot_special_line = P_ShootCompatibleSpecialLine,
	.test_activate_line = nullptr,   // not used
	.execute_line_special = nullptr, // not used
	.post_process_line_special = P_PostProcessHereticLineSpecial,
	.post_process_sidedef_special = P_PostProcessHereticSidedefSpecial,
	.animate_surfaces = P_AnimateHereticSurfaces,
	.check_impact = P_CheckHereticImpact,
	.translate_line_flags = P_TranslateCompatibleLineFlags,
	.apply_sector_movement_special = P_ApplyHereticSectorMovementSpecial,
	.t_vertical_door = T_VerticalCompatibleDoor,
	.t_move_floor = T_MoveCompatibleFloor,
	.t_move_ceiling = T_MoveCompatibleCeiling,
	.t_build_pillar = nullptr, // not used
	.t_plat_raise = T_CompatiblePlatRaise,
	.ev_teleport = EV_HereticTeleport,
	.player_thrust = P_HereticPlayerThrust,
	.build_mobj_thing_id_list = nullptr, // not used
	.add_mobj_thing_id = nullptr,        // not used
	.remove_mobj_thing_id = nullptr,     // not used
	.iterate_spechit = P_IterateCompatibleSpecHit,
	.mapthing_size = sizeof(doom_mapthing_t),
	.maplinedef_size = sizeof(doom_maplinedef_t),
	.mt_push = MobjType::Null,
	.mt_pull = MobjType::Null,
	.dn_polyanchor = -1,
	.dn_polyspawn_start = -1,
	.dn_polyspawn_hurt = -1,
	.dn_polyspawn_end = -1,
	.visibility = ThingVisibility::Heretic,
};

static const map_format_t doom_map_format = {
	.zdoom = false,
	.hexen = false,
	.polyobjs = false,
	.acs = false,
	.thing_id = false,
	.sndseq = false,
	.animdefs = false,
	.doublesky = false,
	.map99 = false,
	.generalized_mask = ~31,
	.switch_activation = LineActivation::None, // not used
	.init_sector_special = P_SpawnCompatibleSectorSpecial,
	.player_in_special_sector = P_PlayerInCompatibleSector,
	.mobj_in_special_sector = P_MobjInCompatibleSector,
	.spawn_scroller = P_SpawnCompatibleScroller,
	.spawn_friction = P_SpawnCompatibleFriction,
	.spawn_pusher = P_SpawnCompatiblePusher,
	.spawn_extra = P_SpawnCompatibleExtra,
	.cross_special_line = P_CrossCompatibleSpecialLine,
	.shoot_special_line = P_ShootCompatibleSpecialLine,
	.test_activate_line = nullptr,   // not used
	.execute_line_special = nullptr, // not used
	.post_process_line_special = P_PostProcessCompatibleLineSpecial,
	.post_process_sidedef_special = P_PostProcessCompatibleSidedefSpecial,
	.animate_surfaces = P_AnimateCompatibleSurfaces,
	.check_impact = P_CheckCompatibleImpact,
	.translate_line_flags = P_TranslateCompatibleLineFlags,
	.apply_sector_movement_special = P_ApplyCompatibleSectorMovementSpecial,
	.t_vertical_door = T_VerticalCompatibleDoor,
	.t_move_floor = T_MoveCompatibleFloor,
	.t_move_ceiling = T_MoveCompatibleCeiling,
	.t_build_pillar = nullptr, // not used
	.t_plat_raise = T_CompatiblePlatRaise,
	.ev_teleport = EV_CompatibleTeleport,
	.player_thrust = P_CompatiblePlayerThrust,
	.build_mobj_thing_id_list = nullptr, // not used
	.add_mobj_thing_id = nullptr,        // not used
	.remove_mobj_thing_id = nullptr,     // not used
	.iterate_spechit = P_IterateCompatibleSpecHit,
	.mapthing_size = sizeof(doom_mapthing_t),
	.maplinedef_size = sizeof(doom_maplinedef_t),
	.mt_push = MobjType::Push,
	.mt_pull = MobjType::Pull,
	.dn_polyanchor = -1,
	.dn_polyspawn_start = -1,
	.dn_polyspawn_hurt = -1,
	.dn_polyspawn_end = -1,
	.visibility = ThingVisibility::Doom,
};

static void dsda_ApplyHighPrecision()
{
	R_PointOnSide = R_ZDoomPointOnSide;
	R_PointOnSegSide = R_ZDoomPointOnSegSide;
	P_PointOnLineSide = P_ZDoomPointOnLineSide;
	P_PointOnDivlineSide = P_ZDoomPointOnDivlineSide;
}

static void dsda_ApplyLowPrecision()
{
	R_PointOnSide = R_CompatiblePointOnSide;
	R_PointOnSegSide = R_CompatiblePointOnSegSide;
	P_PointOnLineSide = P_CompatiblePointOnLineSide;
	P_PointOnDivlineSide = P_CompatiblePointOnDivlineSide;
}

void dsda_ApplyZDoomMapFormat()
{
	map_format = zdoom_map_format;

	if(!mbf21)
		Log::Fatal("You must use complevel 21 when playing doom-in-hexen format maps.");

	dsda_ApplyHighPrecision();
	dsda_MigrateMobjInfo();
}

void dsda_ApplyUDMF()
{
	if(udmf_namespace == UdmfNamespace::Doom)
	{
		map_format = doom_map_format;
	}
	else if(udmf_namespace == UdmfNamespace::Heretic)
	{
		map_format = heretic_map_format;
	}
	else if(udmf_namespace == UdmfNamespace::Hexen)
	{
		map_format = hexen_map_format;
	}
	else if(udmf_namespace == UdmfNamespace::Dsda)
	{
		map_format = zdoom_map_format;
	}

	dsda_ApplyHighPrecision();
	dsda_MigrateMobjInfo();
}

void dsda_ApplyBinaryMapFormat()
{
	if(hexen)
		map_format = hexen_map_format;
	else if(heretic)
		map_format = heretic_map_format;
	else
		map_format = doom_map_format;

	dsda_ApplyLowPrecision();
	dsda_MigrateMobjInfo();
}

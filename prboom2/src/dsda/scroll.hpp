// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Scroll

#pragma once

#include <cstdint>
#include <utility>

#include "d_think.hpp"

#include "cpp/Util.hpp"

// `scroll_t::flags` holds one of the three sets below, depending on the kind of scroller.
// The field keeps the raw number it was given (map data can set bits none of the sets know),
// because the savegame stores it as it is.

// Which parts of a sidedef a side scroller moves; no bit at all means the whole side.
enum struct SideScrollPart : uint8_t
{
	Top = Bit<uint8_t>(0u),
	Mid = Bit<uint8_t>(1u),
	Bottom = Bit<uint8_t>(2u),
};
ENUM_FLAGS_FUNC(SideScrollPart)

// What a ZDoom floor or ceiling scroller moves.
// The values are the UDMF `scrollfloormode` / `scrollceilingmode` format (see `docs/udmf.md`), which is passed in as it is.
enum struct ScrollFlag : uint8_t
{
	Texture = Bit<uint8_t>(0u),
	Static = Bit<uint8_t>(1u),
	Player = Bit<uint8_t>(2u),
	Monster = Bit<uint8_t>(3u),
	Things = Static | Player | Monster, // every kind of thing; not a UDMF value of its own
};
ENUM_FLAGS_FUNC(ScrollFlag)

// Where the location bits of `ThrustFlag` start.
inline constexpr uint8_t ThrustLocationShift = 5u;

// What a thruster pushes: the UDMF `thrustgroup` in the low bits, the UDMF `thrustlocation` above them (see `docs/udmf.md`).
enum struct ThrustFlag : uint8_t
{
	// thrustgroup
	Static = Bit<uint8_t>(0u),
	Player = Bit<uint8_t>(1u),
	Monster = Bit<uint8_t>(2u),
	Projectile = Bit<uint8_t>(3u),
	WindThrust = Bit<uint8_t>(4u),

	// thrustlocation
	Grounded = Bit<uint8_t>(ThrustLocationShift + 0u),
	Airborne = Bit<uint8_t>(ThrustLocationShift + 1u),
	Ceiling = Bit<uint8_t>(ThrustLocationShift + 2u),
};
ENUM_FLAGS_FUNC(ThrustFlag)

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct
{
	thinker_t thinker;
	fixed_t dx;
	fixed_t dy;
	int affectee;
	int32_t flags; // raw; read it through the helpers below the declarations
} scroll_t;

typedef struct
{
	scroll_t scroll;
	int control;
	fixed_t last_height;
	fixed_t vdx;
	fixed_t vdy;
	int accel;
} control_scroll_t;

void dsda_UpdateControlSideScroller(control_scroll_t* s);
void dsda_UpdateSideScroller(scroll_t* s);
void dsda_UpdateControlFloorScroller(control_scroll_t* s);
void dsda_UpdateFloorScroller(scroll_t* s);
void dsda_UpdateControlCeilingScroller(control_scroll_t* s);
void dsda_UpdateCeilingScroller(scroll_t* s);
void dsda_UpdateControlFloorCarryScroller(control_scroll_t* s);
void dsda_UpdateFloorCarryScroller(scroll_t* s);
void dsda_UpdateZDoomFloorScroller(scroll_t* s);
void dsda_UpdateZDoomCeilingScroller(scroll_t* s);
void dsda_UpdateThruster(scroll_t* s);

void dsda_AddSideScroller(fixed_t dx, fixed_t dy, int affectee, int32_t flags);
void dsda_AddControlSideScroller(fixed_t dx, fixed_t dy,
	int control, int affectee, int accel, int32_t flags);
void dsda_AddFloorScroller(fixed_t dx, fixed_t dy, int affectee, int32_t flags);
void dsda_AddControlFloorScroller(fixed_t dx, fixed_t dy,
	int control, int affectee, int accel, int32_t flags);
void dsda_AddCeilingScroller(fixed_t dx, fixed_t dy, int affectee, int32_t flags);
void dsda_AddControlCeilingScroller(fixed_t dx, fixed_t dy,
	int control, int affectee, int accel, int32_t flags);
void dsda_AddFloorCarryScroller(fixed_t dx, fixed_t dy, int affectee, int32_t flags);
void dsda_AddControlFloorCarryScroller(fixed_t dx, fixed_t dy,
	int control, int affectee, int accel, int32_t flags);
void dsda_AddZDoomFloorScroller(fixed_t dx, fixed_t dy, int affectee, int32_t flags);
void dsda_AddZDoomCeilingScroller(fixed_t dx, fixed_t dy, int affectee, int32_t flags);
void dsda_AddThruster(fixed_t dx, fixed_t dy, int affectee, int32_t flags);

#ifdef __cplusplus
}
#endif

// A side scroller with no flags at all moves the whole side.
// This looks at the whole field: a value with only unknown bits set moves no part at all, as it always has.
[[nodiscard]]
inline constexpr bool ScrollsWholeSide(const scroll_t& scroll)
{
	return scroll.flags == 0;
}

// The flags of a side scroller.
[[nodiscard]]
inline constexpr SideScrollPart SideScrollParts(const scroll_t& scroll)
{
	return static_cast<SideScrollPart>(static_cast<uint8_t>(scroll.flags));
}

// The flags of a ZDoom floor or ceiling scroller.
[[nodiscard]]
inline constexpr ScrollFlag ScrollFlags(const scroll_t& scroll)
{
	return static_cast<ScrollFlag>(static_cast<uint8_t>(scroll.flags));
}

// The flags of a thruster.
[[nodiscard]]
inline constexpr ThrustFlag ThrustFlags(const scroll_t& scroll)
{
	return static_cast<ThrustFlag>(static_cast<uint8_t>(scroll.flags));
}

// The raw thruster flags from the UDMF `thrustgroup` and `thrustlocation` fields.
// Added, not or-ed, as upstream does: a group past its bits carries into the location bits.
// Computed unsigned so that no map value can overflow; the result is the same as upstream's `int` sum.
[[nodiscard]]
inline constexpr int32_t ThrustFlagsFromUdmf(const int32_t group, const int32_t location)
{
	return static_cast<int32_t>(static_cast<uint32_t>(group) + (static_cast<uint32_t>(location) << ThrustLocationShift));
}

// The values are a map format (`docs/udmf.md`) and part of the savegame, so they must not move.
static_assert(std::to_underlying(ScrollFlag::Texture) == 0x01u && std::to_underlying(ScrollFlag::Monster) == 0x08u);
static_assert(std::to_underlying(ThrustFlag::WindThrust) == 0x10u);
static_assert(std::to_underlying(ThrustFlag::Grounded) == 0x20u && std::to_underlying(ThrustFlag::Ceiling) == 0x80u);
static_assert(ThrustFlagsFromUdmf(0x1F, 7) == 0xFF);
static_assert(ThrustFlagsFromUdmf(32, 1) == 64); // a group past its bits carries into the location bits

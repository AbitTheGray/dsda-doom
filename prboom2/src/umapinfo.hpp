// SPDX-License-Identifier: LGPL-2.0-or-later

//-----------------------------------------------------------------------------
//
// Copyright 2017 Christoph Oelckers
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see http://www.gnu.org/licenses/
//
//-----------------------------------------------------------------------------

#pragma once

#include <stdint.h>

#include <array>
#include <functional>
#include <string_view>

#include "cpp/Util.hpp"
#include "r_defs.hpp"

// How a map ends the game.
enum struct MapinfoFinale : int32_t
{
	Clear = -1, // it explicitly does not
	None,       // not set: the map's default applies
	// From here on, the map ends the game.
	Standard, // the way the game normally ends this episode
	Art,      // a picture (`endpic`)
	Cast,     // the cast call
	Scroll,   // the scrolling picture: Doom's bunny, Heretic's demon
};

enum struct UMapinfoFlags : uint32_t
{
	LabelClear = Bit<uint32_t>(0u),

	NoIntermission       = Bit<uint32_t>(1u),
	InterTextClear       = Bit<uint32_t>(2u),
	InterTextSecretClear = Bit<uint32_t>(3u),

	BossActionClear = Bit<uint32_t>(4u),

	// Keys of our own (`DSDADoom_...`).
	ExplodeIn3D             = Bit<uint32_t>(5u), // explosions reach up and down only as far as to the sides
	VerticalExplosionThrust = Bit<uint32_t>(6u), // explosions also push things up and down
};
ENUM_FLAGS_FUNC(UMapinfoFlags)

// Whether a map lets the player use a movement the original game does not have (jumping, free aim, crouching).
enum struct PlayerMovement : int32_t
{
	Unset,    // the map does not say: the player's setting applies
	Disallow, // never
	Allow,    // the player's setting applies
	Require,  // always, whatever the player's setting
};

#ifdef __cplusplus
extern "C"
{
#endif

	struct BossAction
	{
		// Given with `DSDADoom_SpecialAction`: the special is a ZDoom one, run with all its arguments.
		// Otherwise (`bossaction`) it is one of the map's own format, and only the first argument is used, as the tag.
		bool is_param;
		MobjType type;
		int32_t special;
		std::array<int32_t, LineArgCount> args;
	};

	struct MapEntry
	{
		char* lumpname;
		char* levelname;
		char* label;
		char* author;
		char* intertext;
		char* intertextsecret;
		char levelpic[9];
		char nextmap[9];
		char nextsecret[9];
		char music[9];
		char skytexture[9];
		char endpic[9];
		char endpalette[9];
		char exitpic[9];
		char enterpic[9];
		char interbackdrop[9];
		char intermusic[9];
		int partime;
		UMapinfoFlags flags;
		MapinfoFinale finale;

		int numbossactions;
		struct BossAction* bossactions;

		PlayerMovement jumping;
		PlayerMovement freeaim;
		PlayerMovement crouching;
	};

	struct MapList
	{
		unsigned int mapcount;
		struct MapEntry* maps;
	};

	extern struct MapList Maps;

	void FreeMapList();
	struct MapProperty* FindProperty(struct MapEntry* map, const char* name);

#ifdef __cplusplus
}
#endif

/// Called with the finished message of a parse error; must not return.
using umapinfo_errorfunc = std::function<void(std::string_view message)>;

int ParseUMapInfo(const unsigned char* buffer, size_t length, umapinfo_errorfunc err);

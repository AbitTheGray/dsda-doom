// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Name

#pragma once

#include <cstdint>

// What the name lookups (`dsda_ActorNameToType`, `dsda_ActionNameToNumber`) return for an unknown name.
inline constexpr int32_t NameNotFound = -1;

#ifdef __cplusplus
extern "C"
{
#endif

int dsda_ActorNameToType(const char* name);
int dsda_ActionNameToNumber(const char* name);

#ifdef __cplusplus
}
#endif

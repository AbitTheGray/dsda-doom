// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Console

#pragma once

#include "doomtype.hpp"
#include "m_menu.hpp"

// How many console scripts can be bound (`dsda_ExecuteConsoleScript` takes their index).
inline constexpr int32_t ConsoleScriptCount = 10;

#ifdef __cplusplus
extern "C"
{
#endif

extern menu_t dsda_ConsoleDef;

int dsda_ConsoleHeight();
dboolean dsda_OpenConsole();
void dsda_UpdateConsoleText(char* text);
void dsda_UpdateConsole(MenuAction action);
void dsda_ExecuteConsoleScript(int i);
void dsda_InterpretConsoleCommands(const char* str, dboolean noise, dboolean raise_errors);

#ifdef __cplusplus
}
#endif

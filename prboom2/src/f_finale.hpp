// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *   Related to f_finale.c, which is called at the end of a level
 */

#pragma once

#include "doomtype.hpp"
#include "d_event.hpp"
#include "umapinfo.hpp"

enum struct FinaleScreen : int32_t
{
	Text,
	Art,
	Cast,
	Title
};

// Which screen the finale shows (f_finale.cpp; Heretic's finale uses it too).
extern FinaleScreen finalestage;

extern int finalecount;
extern const char* finaletext;
extern const char* finaleflat;
extern const char* finalepatch;
extern const char* endpic;
extern const char* endpalette;
extern UMapinfoFlags endgameflags;
extern int midstage;

// Tics per character while a finale text is written out.
inline constexpr int32_t FinaleTextSpeed = 3;
// Tics the finished text stays before the finale goes on by itself.
inline constexpr int32_t FinaleTextWait = 250;
// Tics per character once the player has sped the text up with a key press.
inline constexpr float FinaleNewTextSpeed = 0.01f;
// Tics the finished text stays once the player has sped it up; another key press ends it sooner.
inline constexpr int32_t FinaleNewTextWait = 1000;

#ifdef __cplusplus
extern "C"
{
#endif

/* Called by main loop. */
dboolean F_Responder(event_t* ev);

/* Called by main loop. */
void F_Ticker();

/* Called by main loop. */
void F_Drawer();

dboolean F_ShowCast();

void F_StartFinale();
void F_StartCast(const char* background, const char* music, dboolean loop_music);
void F_StartScroll(const char* right, const char* left, const char* music, dboolean loop_music);
void F_StartPostFinale();

float Get_TextSpeed();
void F_TextWrite();
void F_BunnyScroll();
void F_CastDrawer();

#ifdef __cplusplus
}
#endif

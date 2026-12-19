// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:  none
 */

#pragma once

#include "v_video.hpp"  //jff 2/16/52 include color range defs
#include "dsda/font.hpp"

// The most characters in one line of HUD text, and the most lines in one text.
inline constexpr int32_t MaxHudLineLength = 80;
inline constexpr int32_t MaxHudLines = 25;

#ifdef __cplusplus
extern "C"
{
#endif

// Text Line widget
typedef struct
{
	// left-justified position of scrolling text window
	int x;
	int y;

	const patchnum_t* f; // font
	int sc;              // start character
	//const char *cr;                       //jff 2/16/52 output color range
	// Proff - Made this an int again. Needed for OpenGL
	ColorRange cm;              //jff 2/16/52 output color range

	// killough 1/23/98: Support multiple lines:
	int linelen;
	char l[MaxHudLineLength * MaxHudLines + 1]; // line of text
	int len;                                 // current line length

	// e6y: wide-res
	PatchTranslation flags;

	int line_height;
	int kerning; // Heretic/Hexen -1 kerning
	int space_width;
} hu_textline_t;

//
// textline code
//

// clear a line of text
void HUlib_clearTextLine(hu_textline_t* t);

void HUlib_initTextLine
(
	hu_textline_t* t,
	int x,
	int y,
	const dsda_font_t* f,
	ColorRange cm, //jff 2/16/98 add color range parameter
	PatchTranslation flags
);

// returns success
dboolean HUlib_addCharToTextLine(hu_textline_t* t, char ch);

// draws tline
void HUlib_drawTextLine(hu_textline_t* l, dboolean drawcursor);
void HUlib_drawOffsetTextLine(hu_textline_t* l, int offset);

//e6y
void HUlib_setTextXCenter(hu_textline_t* t);

char HUlib_Color(ColorRange cm);

#ifdef __cplusplus
}
#endif

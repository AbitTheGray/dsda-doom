// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:  heads-up text and input code
 */

#include <utility>

#include "doomdef.hpp"
#include "doomstat.hpp"
#include "v_video.hpp"
#include "hu_lib.hpp"
#include "hu_stuff.hpp"
#include "r_main.hpp"
#include "r_draw.hpp"

#include "dsda/stretch.hpp"

// In HUD text, the character after an escape (`\x1b`) that selects colour 0; the next ones select the next colours.
static constexpr int32_t HudColorBase = 0x30;

char HUlib_Color(ColorRange cm)
{
	return HudColorBase + std::to_underlying(cm);
}

////////////////////////////////////////////////////////
//
// Basic text line widget
//
////////////////////////////////////////////////////////

//
// HUlib_clearTextLine()
//
// Blank the internal text line in a hu_textline_t widget
//
// Passed a hu_textline_t, returns nothing
//
void HUlib_clearTextLine(hu_textline_t* t)
{
	t->linelen = // killough 1/23 98: support multiple lines
		t->len = 0;
	t->l[0] = 0;
}

//
// HUlib_initTextLine()
//
// Initialize a hu_textline_t widget. Set the position, font, start char
// of the font, and color range to be used.
//
// Passed a hu_textline_t, and the values used to initialize
// Returns nothing
//
void HUlib_initTextLine(hu_textline_t* t, int x, int y,
	const dsda_font_t* f, ColorRange cm, PatchTranslation flags)
//jff 2/16/98 add color range parameter
{
	t->x = x;
	t->y = y;
	t->f = f->font;
	t->sc = f->start;
	t->cm = cm;
	t->flags = flags;
	t->line_height = f->line_height;
	t->space_width = f->space_width;
	t->kerning = f->kerning;
	HUlib_clearTextLine(t);
}

//
// HUlib_addCharToTextLine()
//
// Adds a character at the end of the text line in a hu_textline_t widget
//
// Passed the hu_textline_t and the char to add
// Returns false if already at length limit, true if the character added
//
dboolean HUlib_addCharToTextLine
(hu_textline_t* t,
	char ch)
{
	// killough 1/23/98 -- support multiple lines
	if(t->linelen == MaxHudLineLength)
		return false;
	else
	{
		t->linelen++;
		if(ch == '\n')
			t->linelen = 0;

		t->l[t->len++] = ch;
		t->l[t->len] = 0;
		return true;
	}
}

//
// HUlib_drawTextLine()
//
// Draws a hu_textline_t widget
//
// Passed the hu_textline_t and flag whether to draw a cursor
// Returns nothing
//
void HUlib_drawTextLine
(hu_textline_t* l,
	dboolean drawcursor)
{
	int i;
	int w;
	int x;
	unsigned char c;
	const ColorRange oc = l->cm; //jff 2/17/98 remember default color
	int y;          // killough 1/18/98 -- support multiple lines

	// draw the new stuff

	x = l->x;
	y = l->y;
	for(i = 0; i < l->len; i++)
	{
		c = toupper(l->l[i]); //jff insure were not getting a cheap toupper conv.

		if(c == '\n') // killough 1/18/98 -- support multiple lines
		{
			x = l->x;
			y += l->line_height;
		}
		else if(c == '\t') // killough 1/23/98 -- support tab stops
			x = x - x % 80 + 80;
		else if(c == '\x1b') //jff 2/17/98 escape code for color change
		{
			//jff 3/26/98 changed to actual escape char
			if(++i < l->len)
			{
				if(l->l[i] >= HudColorBase && l->l[i] < HudColorBase + std::to_underlying(ColorRange::HudLimit))
					l->cm = static_cast<ColorRange>(l->l[i] - HudColorBase);
				else if(l->l[i] < HudColorBase)
					x += l->l[i];
			}
		}
		else if(c != ' ' && c >= l->sc && c <= 127)
		{
			w = l->f[c - l->sc].width + l->kerning;
			if(x + w - l->f[c - l->sc].leftoffset > BaseWidth)
				break;
			// killough 1/18/98 -- support multiple lines:
			// CPhipps - patch drawing updated
			V_DrawNumPatch(x, y, ForegroundScreen, l->f[c - l->sc].lumpnum, l->cm, static_cast<PatchTranslation>(PatchTranslation::Trans | l->flags));
			x += w;
		}
		else
		{
			x += l->space_width;
			if(x >= BaseWidth)
				break;
		}
	}
	l->cm = oc; //jff 2/17/98 restore original color

	// draw the cursor if requested
	if(drawcursor && x + l->f['_' - l->sc].width + l->kerning <= BaseWidth)
	{
		// killough 1/18/98 -- support multiple lines
		// CPhipps - patch drawing updated
		V_DrawNumPatch(x, y, ForegroundScreen, l->f['_' - l->sc].lumpnum, ColorRange::Default, static_cast<PatchTranslation>(PatchTranslation::None | l->flags));
	}
}

void HUlib_drawOffsetTextLine(hu_textline_t* l, int offset)
{
	int old_y;

	old_y = l->y;
	l->y += offset;
	HUlib_drawTextLine(l, false);
	l->y = old_y;
}

//
// HUlib_setTextXCenter()
//
// Centering a hu_textline_t
//
// Passed the hu_textline_t
// Returns nothing
//
void HUlib_setTextXCenter(hu_textline_t* t)
{
	char* s = t->l;
	t->x = 320;
	while(*s)
	{
		int c = toupper(*(s++)) - HU_FONTSTART;
		t->x -= (c < 0 || c > HU_FONTSIZE ? t->space_width : t->f[c].width + t->kerning);
	}
	if(t->x < 0)
		t->x = 0;

	t->x >>= 1;
}

// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *      The status bar widget code.
 */

#include <utility>

#include "doomdef.hpp"
#include "doomstat.hpp"
#include "v_video.hpp"
#include "w_wad.hpp"
#include "st_stuff.hpp"
#include "st_lib.hpp"
#include "r_main.hpp"
#include "lprintf.hpp"

int sts_colored_numbers; //jff 2/18/98 control to enable status color changes
int sts_pct_always_gray; // killough 2/21/98: always gray %'s? bug or feature?

//
// STlib_init()
//
void STlib_init()
{
	// cph - no longer hold STMINUS pointer
}

//
// STlib_initNum()
//
// Initializes an st_number_t widget
//
// Passed the widget, its position, the patches for the digits, a pointer
// to the value displayed, a pointer to the on/off control, and the width
// Returns nothing
//
void STlib_initNum
(st_number_t* n,
	int x,
	int y,
	const patchnum_t* pl,
	int* num,
	dboolean* on,
	int width)
{
	n->x = x;
	n->y = y;
	n->oldnum = 0;
	n->width = width;
	n->num = num;
	n->on = on;
	n->p = pl;
}

/*
 * STlib_drawNum()
 *
 * A fairly efficient way to draw a number based on differences from the
 * old number.
 *
 * Passed a st_number_t widget, a color range for output, and a flag
 * indicating whether refresh is needed.
 * Returns nothing
 *
 * jff 2/16/98 add color translation to digit output
 * cphipps 10/99 - const pointer to colour trans table, made function static
 */
static void STlib_drawNum
(st_number_t* n,
	ColorRange cm,
	dboolean refresh)
{
	int numdigits = n->width;
	int num = *n->num;

	int w = n->p[0].width;
	int h = n->p[0].height;
	int x = n->x;
	int clear_x, clear_y;

	int neg;

	// leban 1/20/99:
	// strange that somebody went through all the work to draw only the
	// differences, and then went and constantly redrew all the numbers.
	// return without drawing if the number didn't change and the bar
	// isn't refreshing.
	if(n->oldnum == num && !refresh)
		return;

	// CPhipps - compact some code, use num instead of *n->num
	if((neg = (n->oldnum = num) < 0))
	{
		if(numdigits == 2 && num < -9)
			num = -9;
		else if(numdigits == 3 && num < -99)
			num = -99;

		num = -num;
	}

	// clear the area
	clear_x = n->x - LittleShort(n->p[0].leftoffset) - numdigits * w;
	clear_y = n->y - LittleShort(n->p[0].topoffset);

	V_CopyRect(BackgroundScreen, ForegroundScreen, clear_x, clear_y, w * numdigits, h, PatchTranslation::Stretch | PatchTranslation::AlignBottom);

	// if non-number, do not draw it
	if(num == 1994)
		return;

	//jff 2/16/98 add color translation to digit output
	// in the special case of 0, you draw 0
	if(!num)
		// CPhipps - patch drawing updated, reformatted
		V_DrawNumPatch(x - w, n->y, ForegroundScreen, n->p[0].lumpnum, cm,
		static_cast<PatchTranslation>((((cm!=ColorRange::Default) && sts_colored_numbers) ? PatchTranslation::Trans : PatchTranslation::None) | PatchTranslation::AlignBottom));

	// draw the new number
	//jff 2/16/98 add color translation to digit output
	while(num && numdigits--)
	{
		// CPhipps - patch drawing updated, reformatted
		x -= w;
		V_DrawNumPatch(x, n->y, ForegroundScreen, n->p[num % 10].lumpnum, cm,
			static_cast<PatchTranslation>((((cm!=ColorRange::Default) && sts_colored_numbers) ? PatchTranslation::Trans : PatchTranslation::None) | PatchTranslation::AlignBottom));
		num /= 10;
	}

	// draw a minus sign if necessary
	//jff 2/16/98 add color translation to digit output
	// cph - patch drawing updated, load by name instead of acquiring pointer earlier
	if(neg)
		V_DrawNamePatch(x - w, n->y, ForegroundScreen, "STTMINUS", cm,
		static_cast<PatchTranslation>((((cm!=ColorRange::Default) && sts_colored_numbers) ? PatchTranslation::Trans : PatchTranslation::None) | PatchTranslation::AlignBottom));
}

/*
 * STlib_updateNum()
 *
 * Draws a number conditionally based on the widget's enable
 *
 * Passed a number widget, the output color range, and a refresh flag
 * Returns nothing
 *
 * jff 2/16/98 add color translation to digit output
 * cphipps 10/99 - make that pointer const
 */
void STlib_updateNum
(st_number_t* n,
	ColorRange cm,
	dboolean refresh)
{
	if(*n->on) STlib_drawNum(n, cm, refresh);
}

//
// STlib_initPercent()
//
// Initialize a st_percent_t number with percent sign widget
//
// Passed a st_percent_t widget, the position, the digit patches, a pointer
// to the number to display, a pointer to the enable flag, and patch
// for the percent sign.
// Returns nothing.
//
void STlib_initPercent
(st_percent_t* p,
	int x,
	int y,
	const patchnum_t* pl,
	int* num,
	dboolean* on,
	const patchnum_t* percent)
{
	STlib_initNum(&p->n, x, y, pl, num, on, 3);
	p->p = percent;
}

/*
 * STlib_updatePercent()
 *
 * Draws a number/percent conditionally based on the widget's enable
 *
 * Passed a precent widget, the output color range, and a refresh flag
 * Returns nothing
 *
 * jff 2/16/98 add color translation to digit output
 * cphipps - const for pointer to the colour translation table
 */

void STlib_updatePercent
(st_percent_t* per,
	ColorRange cm,
	int refresh)
{
	if(*per->n.on && (refresh || (per->n.oldnum != *per->n.num)))
	{
		// killough 2/21/98: fix percents not updated;
		/* CPhipps - make %'s only be updated if number changed */
		// CPhipps - patch drawing updated
		V_DrawNumPatch(per->n.x, per->n.y, ForegroundScreen, per->p->lumpnum,
			sts_pct_always_gray ? ColorRange::Gray : cm,
			static_cast<PatchTranslation>((sts_colored_numbers || sts_pct_always_gray ? PatchTranslation::Trans : PatchTranslation::None) | PatchTranslation::AlignBottom));
	}

	STlib_updateNum(&per->n, cm, refresh);
}

//
// STlib_initMultIcon()
//
// Initialize a st_multicon_t widget, used for a multigraphic display
// like the status bar's keys.
//
// Passed a st_multicon_t widget, the position, the graphic patches, a pointer
// to the numbers representing what to display, and pointer to the enable flag
// Returns nothing.
//
void STlib_initMultIcon
(st_multicon_t* i,
	int x,
	int y,
	const patchnum_t* il,
	int* inum,
	dboolean* on)
{
	i->x = x;
	i->y = y;
	i->oldinum = -1;
	i->inum = inum;
	i->on = on;
	i->p = il;
}

//
// STlib_updateMultIcon()
//
// Draw a st_multicon_t widget, used for a multigraphic display
// like the status bar's keys. Displays each when the control
// numbers change or refresh is true
//
// Passed a st_multicon_t widget, and a refresh flag
// Returns nothing.
//
void STlib_updateMultIcon
(st_multicon_t* mi,
	dboolean refresh)
{
	int w;
	int h;
	int x;
	int y;

	if(*mi->on && (mi->oldinum != *mi->inum || refresh))
	{
		if(mi->oldinum != -1)
		{
			x = mi->x - mi->p[mi->oldinum].leftoffset;
			y = mi->y - mi->p[mi->oldinum].topoffset;
			w = mi->p[mi->oldinum].width;
			h = mi->p[mi->oldinum].height;

#ifdef RANGECHECK
			if(y - StatusBarY < 0)
				Log::Fatal("STlib_updateMultIcon: y - ST_Y < 0");
#endif

			V_CopyRect(BackgroundScreen, ForegroundScreen, x, y, w, h, PatchTranslation::Stretch | PatchTranslation::AlignBottom);
		}
		if(*mi->inum != -1) // killough 2/16/98: redraw only if != -1
			V_DrawNumPatch(mi->x, mi->y, ForegroundScreen, mi->p[*mi->inum].lumpnum, ColorRange::Default, PatchTranslation::AlignBottom);
		mi->oldinum = *mi->inum;
	}
}

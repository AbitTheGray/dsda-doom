// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *   the automap code
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <inplace_vector>
#include <iterator>
#include <numbers>
#include <utility>

#include <math.h>
#include <float.h>

#include "gl_opengl.hpp"
#include "doomstat.hpp"
#include "st_stuff.hpp"
#include "r_main.hpp"
#include "p_setup.hpp"
#include "p_maputl.hpp"
#include "w_wad.hpp"
#include "v_video.hpp"
#include "p_spec.hpp"
#include "am_map.hpp"
#include "d_deh.hpp"    // Ty 03/27/98 - externalizations
#include "lprintf.hpp"  // jff 08/03/98 - declaration of lprintf
#include "g_game.hpp"
#include "r_fps.hpp"
#include "smooth.hpp"
#include "m_misc.hpp"
#include "m_bbox.hpp"
#include "d_main.hpp"
#include "m_menu.hpp"
#include "dsda/hud_components/minimap.hpp"

#include "dsda/id_list.hpp"
#include "dsda/input.hpp"
#include "dsda/map_format.hpp"
#include "dsda/messenger.hpp"
#include "dsda/settings.hpp"
#include "dsda/stretch.hpp"
#include "dsda/utility.hpp"

mapcolor_t mapcolor = {
	.plyr = {112, 96, 64, 176},
};

static mapcolor_t mapcolor_heretic = {
	.back = 0,
	.grid = 5 * 8,
	.wall = 104,
	.fchg = 88,
	.cchg = 10 * 8,
	// .clsd
	.rkey = 220,
	.bkey = 197,
	.ykey = 144,
	.rdor = 220,
	.bdor = 197,
	.ydor = 144,
	.tele = 88,
	.secr = 88,
	.revsecr = 88,
	// .exit
	.unsn = 5 * 8 + 3,
	// .flat
	.sprt = 224,
	.item = 144,
	.frnd = 224,
	.enemy = 160,
	.hair = 5 * 8,
	.sngl = 4 * 8,
	.plyr = {220, 144, 150, 197},
	.trail_1 = 33,
	.trail_2 = 15,
};

static mapcolor_t mapcolor_hexen = {
	.back = 0,
	.grid = 5 * 8,
	.wall = 12 * 8,
	.fchg = 14 * 8,
	.cchg = 10 * 8,
	// .clsd
	// .rkey
	// .bkey
	// .ykey
	.rdor = 198,
	.bdor = 198,
	.ydor = 198,
	.tele = 157,
	// .secr
	// .revsecr
	.exit = 177,
	.unsn = 5 * 8 + 3,
	// .flat
	.sprt = 216,
	.item = 230,
	.frnd = 216,
	.enemy = 176,
	.hair = 5 * 8,
	.sngl = 4 * 8,
	.plyr = {157, 177, 137, 198, 215, 32, 106, 234},
	.trail_1 = 33,
	.trail_2 = 15,
};

static mapcolor_t* mapcolor_p;

static void AM_SetColors()
{
	mapcolor_p = hexen ? &mapcolor_hexen : heretic ? &mapcolor_heretic : &mapcolor;
}

typedef struct
{
	mpoint_t a, b;
} mline_t;

typedef struct
{
	int tag;
	fixed_t x, y;
	sector_t* sec;
	line_t* line;
	mline_t* connections;
	int connection_count;
	int connection_max;
} highlight_t;

static highlight_t highlight;

static int map_blinking_locks;
static int map_secret_after;
static int map_grid_size;
static int map_pan_speed;
static int map_scroll_speed;
static int map_wheel_zoom;
static int map_textured;
int map_use_multisampling;

static MapThingsAppearance map_things_appearance;

// drawing stuff
static constexpr int32_t FrameBuffer = 0;

// scale on entry
static constexpr fixed_t InitialScaleMapToFrame = static_cast<fixed_t>(.2 * FRACUNIT);
static_assert(InitialScaleMapToFrame == 13107);

// whether the automap moves at the faster speed (the speed key, or always run)
[[nodiscard]]
static bool AutomapFast()
{
	return dsda_InputActive(InputId::Speed) ? !dsda_AutoRun() : dsda_AutoRun();
}

// how much the automap moves window per tic in frame-buffer coordinates
// moves 140 pixels in 1 second
[[nodiscard]]
static int32_t PanIncrement()
{
	return AutomapFast() ? map_pan_speed * 2 : map_pan_speed;
}

[[nodiscard]]
static int32_t ZoomIncrement()
{
	return AutomapFast() ? map_scroll_speed * 2 : map_scroll_speed;
}

// how much zoom-in per tic
// goes to 2x in 1 second
[[nodiscard]]
static int32_t ZoomInMultiplier()
{
	return static_cast<int32_t>(static_cast<float>(FRACUNIT) * (1.00f + ZoomIncrement() / 200.0f));
}

// how much zoom-out per tic
// pulls out to 0.5x in 1 second
[[nodiscard]]
static int32_t ZoomOutMultiplier()
{
	return static_cast<int32_t>(static_cast<float>(FRACUNIT) / (1.00f + ZoomIncrement() / 200.0f));
}

static constexpr int32_t PlayerRadius = 16 * (1 << MAPBITS); // e6y

// The vector graphics below are drawn in units of a radius:
// PlayerArrowRadius for the player arrows, SymbolRadius for the key and thing symbols.
static constexpr int32_t PlayerArrowRadius = (8 * PlayerRadius) / 7;
static constexpr int32_t SymbolRadius = FRACUNIT;

static mline_t hexen_player_arrow[] = {
	{{-PlayerArrowRadius + PlayerArrowRadius / 4, 0}, {0, 0}},     // center line.
	{{-PlayerArrowRadius + PlayerArrowRadius / 4, PlayerArrowRadius / 8}, {PlayerArrowRadius, 0}}, // blade
	{{-PlayerArrowRadius + PlayerArrowRadius / 4, -PlayerArrowRadius / 8}, {PlayerArrowRadius, 0}},
	{{-PlayerArrowRadius + PlayerArrowRadius / 4, -PlayerArrowRadius / 4}, {-PlayerArrowRadius + PlayerArrowRadius / 4, PlayerArrowRadius / 4}}, // crosspiece
	{{-PlayerArrowRadius + PlayerArrowRadius / 8, -PlayerArrowRadius / 4}, {-PlayerArrowRadius + PlayerArrowRadius / 8, PlayerArrowRadius / 4}},
	{{-PlayerArrowRadius + PlayerArrowRadius / 8, -PlayerArrowRadius / 4}, {-PlayerArrowRadius + PlayerArrowRadius / 4, -PlayerArrowRadius / 4}}, //crosspiece connectors
	{{-PlayerArrowRadius + PlayerArrowRadius / 8, PlayerArrowRadius / 4}, {-PlayerArrowRadius + PlayerArrowRadius / 4, PlayerArrowRadius / 4}},
	{{-PlayerArrowRadius - PlayerArrowRadius / 4, PlayerArrowRadius / 8}, {-PlayerArrowRadius - PlayerArrowRadius / 4, -PlayerArrowRadius / 8}}, //pommel
	{{-PlayerArrowRadius - PlayerArrowRadius / 4, PlayerArrowRadius / 8}, {-PlayerArrowRadius + PlayerArrowRadius / 8, PlayerArrowRadius / 8}},
	{{-PlayerArrowRadius - PlayerArrowRadius / 4, -PlayerArrowRadius / 8}, {-PlayerArrowRadius + PlayerArrowRadius / 8, -PlayerArrowRadius / 8}}
};

//
// The vector graphics for the automap.
//  A line drawing of the player pointing right,
//   starting from the middle.
//
static mline_t doom_player_arrow[] =
{
	{{-PlayerArrowRadius + PlayerArrowRadius / 8, 0}, {PlayerArrowRadius, 0}},    // -----
	{{PlayerArrowRadius, 0}, {PlayerArrowRadius - PlayerArrowRadius / 2, PlayerArrowRadius / 4}}, // ----->
	{{PlayerArrowRadius, 0}, {PlayerArrowRadius - PlayerArrowRadius / 2, -PlayerArrowRadius / 4}},
	{{-PlayerArrowRadius + PlayerArrowRadius / 8, 0}, {-PlayerArrowRadius - PlayerArrowRadius / 8, PlayerArrowRadius / 4}}, // >---->
	{{-PlayerArrowRadius + PlayerArrowRadius / 8, 0}, {-PlayerArrowRadius - PlayerArrowRadius / 8, -PlayerArrowRadius / 4}},
	{{-PlayerArrowRadius + 3 * PlayerArrowRadius / 8, 0}, {-PlayerArrowRadius + PlayerArrowRadius / 8, PlayerArrowRadius / 4}}, // >>--->
	{{-PlayerArrowRadius + 3 * PlayerArrowRadius / 8, 0}, {-PlayerArrowRadius + PlayerArrowRadius / 8, -PlayerArrowRadius / 4}}
};

static int numplyrlines;
static mline_t* player_arrow;

static mline_t cheat_player_arrow[] =
{
	// killough 3/22/98: He's alive, Jim :)
	{{-PlayerArrowRadius + PlayerArrowRadius / 8, 0}, {PlayerArrowRadius, 0}},    // -----
	{{PlayerArrowRadius, 0}, {PlayerArrowRadius - PlayerArrowRadius / 2, PlayerArrowRadius / 4}}, // ----->
	{{PlayerArrowRadius, 0}, {PlayerArrowRadius - PlayerArrowRadius / 2, -PlayerArrowRadius / 4}},
	{{-PlayerArrowRadius + PlayerArrowRadius / 8, 0}, {-PlayerArrowRadius - PlayerArrowRadius / 8, PlayerArrowRadius / 4}}, // >---->
	{{-PlayerArrowRadius + PlayerArrowRadius / 8, 0}, {-PlayerArrowRadius - PlayerArrowRadius / 8, -PlayerArrowRadius / 4}},
	{{-PlayerArrowRadius + 3 * PlayerArrowRadius / 8, 0}, {-PlayerArrowRadius + PlayerArrowRadius / 8, PlayerArrowRadius / 4}}, // >>--->
	{{-PlayerArrowRadius + 3 * PlayerArrowRadius / 8, 0}, {-PlayerArrowRadius + PlayerArrowRadius / 8, -PlayerArrowRadius / 4}},
	{{-PlayerArrowRadius / 10 - PlayerArrowRadius / 6, PlayerArrowRadius / 4}, {-PlayerArrowRadius / 10 - PlayerArrowRadius / 6, -PlayerArrowRadius / 4}}, // J
	{{-PlayerArrowRadius / 10 - PlayerArrowRadius / 6, -PlayerArrowRadius / 4}, {-PlayerArrowRadius / 10 - PlayerArrowRadius / 6 - PlayerArrowRadius / 8, -PlayerArrowRadius / 4}},
	{{-PlayerArrowRadius / 10 - PlayerArrowRadius / 6 - PlayerArrowRadius / 8, -PlayerArrowRadius / 4}, {-PlayerArrowRadius / 10 - PlayerArrowRadius / 6 - PlayerArrowRadius / 8, -PlayerArrowRadius / 8}},
	{{-PlayerArrowRadius / 10, PlayerArrowRadius / 4}, {-PlayerArrowRadius / 10, -PlayerArrowRadius / 4}}, // F
	{{-PlayerArrowRadius / 10, PlayerArrowRadius / 4}, {-PlayerArrowRadius / 10 + PlayerArrowRadius / 8, PlayerArrowRadius / 4}},
	{{-PlayerArrowRadius / 10 + PlayerArrowRadius / 4, PlayerArrowRadius / 4}, {-PlayerArrowRadius / 10 + PlayerArrowRadius / 4, -PlayerArrowRadius / 4}}, // F
	{{-PlayerArrowRadius / 10 + PlayerArrowRadius / 4, PlayerArrowRadius / 4}, {-PlayerArrowRadius / 10 + PlayerArrowRadius / 4 + PlayerArrowRadius / 8, PlayerArrowRadius / 4}},
};

//jff 1/5/98 new symbol for keys on automap
static mline_t cross_mark[] =
{
	{{-SymbolRadius, 0}, {SymbolRadius, 0}},
	{{0, -SymbolRadius}, {0, SymbolRadius}},
};
//jff 1/5/98 end of new symbol

static mline_t thintriangle_guy[] =
{
	{{(fixed_t)(-.5 * SymbolRadius), (fixed_t)(-.7 * SymbolRadius)}, {(fixed_t)(SymbolRadius), (fixed_t)(0)}},
	{{(fixed_t)(SymbolRadius), (fixed_t)(0)}, {(fixed_t)(-.5 * SymbolRadius), (fixed_t)(.7 * SymbolRadius)}},
	{{(fixed_t)(-.5 * SymbolRadius), (fixed_t)(.7 * SymbolRadius)}, {(fixed_t)(-.5 * SymbolRadius), (fixed_t)(-.7 * SymbolRadius)}}
};

static mline_t thingbox_guy[] =
{
	{{(fixed_t)(-SymbolRadius), (fixed_t)(-SymbolRadius)}, {(fixed_t)(SymbolRadius), (fixed_t)(-SymbolRadius)}},
	{{(fixed_t)(SymbolRadius), (fixed_t)(-SymbolRadius)}, {(fixed_t)(SymbolRadius), (fixed_t)(SymbolRadius)}},
	{{(fixed_t)(SymbolRadius), (fixed_t)(SymbolRadius)}, {(fixed_t)(-SymbolRadius), (fixed_t)(SymbolRadius)}},
	{{(fixed_t)(-SymbolRadius), (fixed_t)(SymbolRadius)}, {(fixed_t)(-SymbolRadius), (fixed_t)(-SymbolRadius)}}
};

int automap_full;
int automap_overlay;
int automap_rotate;
int automap_follow;
int automap_grid;

// location of window on screen
static int f_x;
static int f_y;

// size of window on screen
static int f_w;
static int f_h;

static mpoint_t m_paninc;    // how far the window pans each tic (map coords)
static fixed_t mtof_zoommul; // how far the window zooms each tic (map coords)
static fixed_t ftom_zoommul; // how far the window zooms each tic (fb coords)
static fixed_t curr_mtof_zoommul;

static fixed_t m_x, m_y;   // LL x,y window location on the map (map coords)
static fixed_t m_x2, m_y2; // UR x,y window location on the map (map coords)

static fixed_t prev_m_x, prev_m_y;

//
// width/height of window on map (map coords)
//
static fixed_t m_w;
static fixed_t m_h;

// based on level size
static fixed_t min_x;
static fixed_t min_y;
static fixed_t max_x;
static fixed_t max_y;

static fixed_t max_w; // max_x-min_x,
static fixed_t max_h; // max_y-min_y

static fixed_t min_scale_mtof; // used to tell when to stop zooming out
static fixed_t max_scale_mtof; // used to tell when to stop zooming in

// old stuff for recovery later
static fixed_t old_m_w, old_m_h;
static fixed_t old_m_x, old_m_y;

// used by MapToFrame to scale from map-to-frame-buffer coords
static fixed_t scale_mtof = InitialScaleMapToFrame;
// used by FrameToMap to scale from frame-buffer-to-map coords (=1/scale_mtof)
static fixed_t scale_ftom;
static fixed_t prev_scale_mtof = InitialScaleMapToFrame;

// translates between frame-buffer and map distances
[[nodiscard]]
static fixed_t FrameToMap(const int32_t x)
{
	return FixedMul(x << 16, scale_ftom);
}

// e6y: int64 version to avoid overflows
[[nodiscard]]
static fixed_t MapToFrame(const fixed_t x)
{
	return static_cast<fixed_t>(((static_cast<int64_t>(x) * scale_mtof) >> FRACBITS) >> FRACBITS);
}

// translates between frame-buffer and map coordinates
[[nodiscard]]
static int32_t MapToFrameX(const fixed_t x)
{
	return f_x + MapToFrame(x - m_x);
}

[[nodiscard]]
static int32_t MapToFrameY(const fixed_t y)
{
	return f_y + (f_h - MapToFrame(y - m_y));
}

// precise versions; they keep the argument's own type (fixed_t or float), so `x - m_x` is computed as before
template<typename T>
[[nodiscard]]
static float PreciseMapToFrame(const T x)
{
	return (static_cast<float>(x) * scale_mtof) / static_cast<float>(FRACUNIT) / static_cast<float>(FRACUNIT);
}

template<typename T>
[[nodiscard]]
static float PreciseMapToFrameX(const T x)
{
	return static_cast<float>(f_x) + PreciseMapToFrame(x - m_x);
}

template<typename T>
[[nodiscard]]
static float PreciseMapToFrameY(const T y)
{
	return static_cast<float>(f_y) + (f_h - PreciseMapToFrame(y - m_y));
}

static player_t* plr; // the player represented by an arrow

// killough 2/22/98: Remove limit on automap marks,
// and make variables external for use in savegames.

markpoint_t* markpoints = nullptr; // where the points are
int markpointnum = 0;           // next point to be assigned (also number of points now)
int markpointnum_max = 0;       // killough 2/22/98

typedef struct
{
	fixed_t x;
	fixed_t y;
} trailpoint_t;

static constexpr int32_t TrailSize = 350; // ten seconds
static trailpoint_t player_trail[TrailSize];
static int trail_index;
static int trail_size;
static MapTrailMode trail_collisions;
static int trail_size_max;

MapTrailMode map_trail_mode;

am_frame_t am_frame;

array_t map_lines;

static void AM_rotate(fixed_t* x, fixed_t* y, angle_t a);

static void AM_SetMPointFloatValue(mpoint_t* p)
{
	if(am_frame.precise)
	{
		p->fx = (float)p->x;
		p->fy = (float)p->y;
	}
}

static void AM_SetFPointFloatValue(fpoint_t* p)
{
	p->fx = (float)p->x;
	p->fy = (float)p->y;
}

static dboolean stop_zooming;
static int zoom_leveltime;

static void AM_StopZooming()
{
	mtof_zoommul = FRACUNIT;
	ftom_zoommul = FRACUNIT;
	stop_zooming = false;
}

//
// AM_activateNewScale()
//
// Changes the map scale after zooming or translating
//
// Passed nothing, returns nothing
//
static void AM_activateNewScale()
{
	m_x += m_w / 2;
	m_y += m_h / 2;
	m_w = FrameToMap(f_w);
	m_h = FrameToMap(f_h);
	m_x -= m_w / 2;
	m_y -= m_h / 2;
	m_x2 = m_x + m_w;
	m_y2 = m_y + m_h;
}

//
// AM_saveScaleAndLoc()
//
// Saves the current center and zoom
// Affects the variables that remember old scale and loc
//
// Passed nothing, returns nothing
//
static void AM_saveScaleAndLoc()
{
	old_m_x = m_x;
	old_m_y = m_y;
	old_m_w = m_w;
	old_m_h = m_h;
}

//
// AM_restoreScaleAndLoc()
//
// restores the center and zoom from locally saved values
// Affects global variables for location and scale
//
// Passed nothing, returns nothing
//
static void AM_restoreScaleAndLoc()
{
	m_w = old_m_w;
	m_h = old_m_h;
	if(!automap_follow)
	{
		m_x = old_m_x;
		m_y = old_m_y;
	}
	else
	{
		m_x = (viewx >> FRACTOMAPBITS) - m_w / 2; //e6y
		m_y = (viewy >> FRACTOMAPBITS) - m_h / 2; //e6y
	}
	m_x2 = m_x + m_w;
	m_y2 = m_y + m_h;

	// Change the scaling multipliers
	scale_mtof = FixedDiv(f_w << FRACBITS, m_w);
	scale_ftom = FixedDiv(FRACUNIT, scale_mtof);
}

void AM_setMarkParams(int num)
{
	int i, namelen;
	char namebuf[16];

	snprintf(namebuf, sizeof(namebuf), "%s", !raven ? "AMMNUM0" : "SMALLIN0");
	namelen = !raven ? 6 : 7;

	markpoints[num].w = 0;
	markpoints[num].h = 0;

	snprintf(markpoints[num].label, sizeof(markpoints[num].label), "%d", num);
	for(i = 0; i < (int)strlen(markpoints[num].label); i++)
	{
		namebuf[namelen] = markpoints[num].label[i];
		markpoints[num].widths[i] = V_NamePatchWidth(namebuf);
		markpoints[num].w += markpoints[num].widths[i] + 1;
		markpoints[num].h = MAX(markpoints[num].h, V_NamePatchHeight(namebuf));
	}
}

//
// AM_addMark()
//
// Adds a marker at the current location
// Affects global variables for marked points
//
// Passed nothing, returns nothing
//
static void AM_addMark()
{
	// killough 2/22/98:
	// remove limit on automap marks

	if(markpointnum >= markpointnum_max)
		markpoints = static_cast<markpoint_t *>(Z_Realloc(markpoints,
			(markpointnum_max = markpointnum_max ? markpointnum_max * 2 : 16) * sizeof(*markpoints)));

	markpoints[markpointnum].x = m_x + m_w / 2;
	markpoints[markpointnum].y = m_y + m_h / 2;
	AM_setMarkParams(markpointnum);
	markpointnum++;
}

//
// AM_findMinMaxBoundaries()
//
// Determines bounding box of all vertices,
// sets global variables controlling zoom range.
//
// Passed nothing, returns nothing
//
static void AM_findMinMaxBoundaries()
{
	int i;

	min_x = min_y = INT_MAX;
	max_x = max_y = -INT_MAX;

	for(i = 0; i < numvertexes; i++)
	{
		if(vertexes[i].x < min_x)
			min_x = vertexes[i].x;
		else if(vertexes[i].x > max_x)
			max_x = vertexes[i].x;

		if(vertexes[i].y < min_y)
			min_y = vertexes[i].y;
		else if(vertexes[i].y > max_y)
			max_y = vertexes[i].y;
	}

	max_w = (max_x >>= FRACTOMAPBITS) - (min_x >>= FRACTOMAPBITS); //e6y
	max_h = (max_y >>= FRACTOMAPBITS) - (min_y >>= FRACTOMAPBITS); //e6y
}

void AM_SetMapCenter(fixed_t x, fixed_t y)
{
	m_x = (x >> FRACTOMAPBITS) - m_w / 2;
	m_y = (y >> FRACTOMAPBITS) - m_h / 2;
	m_x2 = m_x + m_w;
	m_y2 = m_y + m_h;
}

//
// AM_changeWindowLoc()
//
// Moves the map window by the global variables m_paninc.x, m_paninc.y
//
// Passed nothing, returns nothing
//
static void AM_changeWindowLoc()
{
	fixed_t incx, incy;

	if(m_paninc.x || m_paninc.y)
	{
		dsda_UpdateIntConfig(ConfigId::AutomapFollow, false, true);
	}

	if(movement_smooth)
	{
		incx = FixedMul(m_paninc.x, tic_vars.frac);
		incy = FixedMul(m_paninc.y, tic_vars.frac);
	}
	else
	{
		incx = m_paninc.x;
		incy = m_paninc.y;
	}

	if(automap_rotate)
	{
		AM_rotate(&incx, &incy, viewangle - Angle90);
	}

	m_x = prev_m_x + incx;
	m_y = prev_m_y + incy;

	if(!automap_rotate)
	{
		if(m_x + m_w / 2 > max_x)
			m_x = max_x - m_w / 2;
		else if(m_x + m_w / 2 < min_x)
			m_x = min_x - m_w / 2;

		if(m_y + m_h / 2 > max_y)
			m_y = max_y - m_h / 2;
		else if(m_y + m_h / 2 < min_y)
			m_y = min_y - m_h / 2;
	}

	m_x2 = m_x + m_w;
	m_y2 = m_y + m_h;
}

//
// AM_SetScale
//
enum struct AutomapScale : int32_t
{
	Reset,
	Keep
};

static void AM_SetScale(AutomapScale scale)
{
	fixed_t a, b;
	fixed_t scale_w, scale_h;
	fixed_t old_m_w = m_w;

	scale_w = SCREENWIDTH << FRACBITS;
	scale_h = (SCREENHEIGHT - ST_SCALED_HEIGHT) << FRACBITS;

	a = FixedDiv(scale_w, max_w);
	b = FixedDiv(scale_h, max_h);
	min_scale_mtof = a < b ? a : b;
	max_scale_mtof = FixedDiv(scale_h, 2 * PlayerRadius);

	if(scale == AutomapScale::Keep)
	{
		// Keep current zoom when changing resolution / renderer
		if(automap_full && old_m_w > 0)
		{
			scale_mtof = FixedDiv(f_w << FRACBITS, old_m_w);
			scale_mtof = BETWEEN(min_scale_mtof, max_scale_mtof, scale_mtof);
			scale_ftom = FixedDiv(FRACUNIT, scale_mtof);
		}
	}
	else
	{
		scale_mtof = FixedDiv(min_scale_mtof, (int)(0.7 * FRACUNIT));
		if(scale_mtof > max_scale_mtof)
			scale_mtof = min_scale_mtof;
		scale_ftom = FixedDiv(FRACUNIT, scale_mtof);
	}
}

//
// AM_SetPosition
//
static void AM_SetPosition()
{
	if(automap_full)
	{
		f_x = f_y = 0;
		f_w = SCREENWIDTH;

		if(automap_overlay > 0)
		{
			f_h = viewheight;
		}
		else
		{
			f_h = SCREENHEIGHT - ST_SCALED_HEIGHT;
		}
	}
}

void AM_initPlayerTrail()
{
	trail_index = -1;
	trail_size = 0;
	trail_size_max = dsda_IntConfig(ConfigId::MapTrailSize);
	trail_collisions = dsda_IntConfig(ConfigId::MapTrailCollisions) ? MapTrailMode::IncludeCollisions : MapTrailMode::IgnoreCollisions;
	map_trail_mode = dsda_IntConfig(ConfigId::MapTrail) ? trail_collisions : MapTrailMode::Off;
}

//
// AM_initVariables()
//
// Initialize the variables for the automap
//
// Affects the automap global variables
// Status bar is notified that the automap has been entered
// Passed nothing, returns nothing
//
static void AM_initVariables()
{
	int pnum;

	AM_initPlayerTrail();

	if(hexen)
	{
		numplyrlines = std::size(hexen_player_arrow);
		player_arrow = hexen_player_arrow;
	}
	else
	{
		numplyrlines = std::size(doom_player_arrow);
		player_arrow = doom_player_arrow;
	}

	m_paninc.x = m_paninc.y = 0;
	ftom_zoommul = FRACUNIT;
	mtof_zoommul = FRACUNIT;

	m_w = FrameToMap(f_w);
	m_h = FrameToMap(f_h);

	// find player to center on initially
	if(!playeringame[pnum = consoleplayer])
		for(pnum = 0; pnum < g_maxplayers; pnum++)
			if(playeringame[pnum])
				break;

	plr = &players[pnum];
	m_x = (plr->mo->x >> FRACTOMAPBITS) - m_w / 2; //e6y
	m_y = (plr->mo->y >> FRACTOMAPBITS) - m_h / 2; //e6y
	AM_Ticker();
	AM_changeWindowLoc();

	AM_SetColors();

	// for saving & restoring
	old_m_x = m_x;
	old_m_y = m_y;
	old_m_w = m_w;
	old_m_h = m_h;

	// inform the status bar of the change
	ST_Refresh();
}

void AM_SetResolution()
{
	AM_SetPosition();
	AM_SetScale(AutomapScale::Keep);
	AM_activateNewScale();
}

static void AM_ResetTagHighlight()
{
	Z_Free(highlight.connections);
	ZERO_DATA(highlight);
	highlight.x = INT_MIN;
	highlight.y = INT_MIN;
}

static void AM_UpdateMinimapCoordinates()
{
	if(dsda_ShowMinimap())
	{

		dsda_CopyMinimapCoordinates(&f_x, &f_y, &f_w, &f_h);
	}
}

static void AM_SetMinimapScale()
{

	min_scale_mtof =
		max_scale_mtof =
		scale_mtof = FixedDiv(f_w << FRACBITS, dsda_MinimapScale() << MAPBITS);
	scale_ftom = FixedDiv(FRACUNIT, scale_mtof);
}

void AM_RefreshMinimap()
{
	if(!dsda_ShowMinimap() || automap_full)
		return;

	// Refresh Minimap Coordinates / scale / center
	AM_UpdateMinimapCoordinates();
	AM_SetMinimapScale();
	AM_initVariables();
}

//
// AM_clearMarks()
//
// Sets the number of marks to 0, thereby clearing them from the display
//
// Affects the global variable markpointnum
// Passed nothing, returns nothing
//
void AM_clearMarks()
{
	AM_initPlayerTrail();
	AM_ResetTagHighlight();

	markpointnum = 0;
}

// [Alaux] Clear just the last mark
static void AM_clearLastMark()
{
	AM_initPlayerTrail();
	AM_ResetTagHighlight();

	if(markpointnum)
		markpointnum--;
}

void AM_InitParams()
{
	map_blinking_locks = dsda_IntConfig(ConfigId::MapBlinkingLocks);
	map_secret_after = dsda_IntConfig(ConfigId::MapSecretAfter);
	map_pan_speed = dsda_IntConfig(ConfigId::MapPanSpeed);
	map_scroll_speed = dsda_IntConfig(ConfigId::MapScrollSpeed);
	map_grid_size = dsda_IntConfig(ConfigId::MapGridSize);
	map_wheel_zoom = dsda_IntConfig(ConfigId::MapWheelZoom);
	map_things_appearance = static_cast<MapThingsAppearance>(dsda_IntConfig(ConfigId::MapThingsAppearance));
}

static void AM_ExchangeScales(int full_automap, int* last_full_automap)
{
	static int full_min_scale_mtof;
	static int full_max_scale_mtof;
	static int full_scale_mtof;
	static int full_scale_ftom;

	if(*last_full_automap && !full_automap)
	{
		full_min_scale_mtof = min_scale_mtof;
		full_max_scale_mtof = max_scale_mtof;
		full_scale_mtof = scale_mtof;
		full_scale_ftom = scale_ftom;
	}
	else if(!*last_full_automap && full_automap)
	{
		min_scale_mtof = full_min_scale_mtof;
		max_scale_mtof = full_max_scale_mtof;
		scale_mtof = full_scale_mtof;
		scale_ftom = full_scale_ftom;
	}

	*last_full_automap = full_automap;
}

//
// AM_Stop()
//
// Cease automap operations, unload patches, notify status bar
//
// Passed nothing, returns nothing
//
void AM_Stop(dboolean minimap)
{
	automap_full = false;

	if(minimap && dsda_ShowMinimap())
		AM_Start(AutomapStart::Minimap);
}

//
// AM_Start()
//
// Start up automap operations,
//  if a new level, or game start, (re)initialize level variables
//  init map variables
//  load mark patches
//
// Passed nothing, returns nothing
//
void AM_Start(AutomapStart open_full_automap)
{
	static int lastlevel = -1, lastepisode = -1;
	static int last_full_automap;

	AM_InitParams();

	automap_full = (open_full_automap == AutomapStart::FullAutomap);

	AM_SetPosition();

	if(lastlevel != gamemap || lastepisode != gameepisode)
	{
		AM_findMinMaxBoundaries();
		AM_SetScale(AutomapScale::Reset);
		lastlevel = gamemap;
		lastepisode = gameepisode;
		last_full_automap = true;
	}

	AM_ExchangeScales(open_full_automap == AutomapStart::FullAutomap, &last_full_automap);

	if(dsda_ShowMinimap() && open_full_automap != AutomapStart::FullAutomap)
		AM_RefreshMinimap();

	AM_initVariables();
}

//
// AM_minOutWindowScale()
//
// Set the window scale to the maximum size
//
// Passed nothing, returns nothing
//
static void AM_minOutWindowScale()
{
	scale_mtof = min_scale_mtof;
	scale_ftom = FixedDiv(FRACUNIT, scale_mtof);
	AM_activateNewScale();
}

//
// AM_maxOutWindowScale()
//
// Set the window scale to the minimum size
//
// Passed nothing, returns nothing
//
static void AM_maxOutWindowScale()
{
	scale_mtof = max_scale_mtof;
	scale_ftom = FixedDiv(FRACUNIT, scale_mtof);
	AM_activateNewScale();
}

static line_t* AM_ClosestLine(fixed_t x, fixed_t y, sector_t* sec)
{
	int i;
	line_t* closest_line = nullptr;
	double closest_distance = DBL_MAX;

	for(i = 0; i < sec->linecount; ++i)
	{
		line_t* line;
		double dist;

		line = sec->lines[i];
		dist = dsda_DistancePointToLine(
			line->v1->x >> FRACTOMAPBITS, line->v1->y >> FRACTOMAPBITS,
			line->v2->x >> FRACTOMAPBITS, line->v2->y >> FRACTOMAPBITS,
			x, y
		);

		if(dist < closest_distance)
		{
			closest_line = line;
			closest_distance = dist;
		}
	}

	return closest_line;
}

static void AM_AddHighlightConnection(mpoint_t a, mpoint_t b)
{
	if(!highlight.connection_max)
	{
		highlight.connection_max = 4;
		highlight.connections =
			static_cast<mline_t *>(Z_Realloc(highlight.connections,
				highlight.connection_max * sizeof(*highlight.connections)));
	}

	if(highlight.connection_count == highlight.connection_max)
	{
		highlight.connection_max *= 2;
		highlight.connections =
			static_cast<mline_t *>(Z_Realloc(highlight.connections,
				highlight.connection_max * sizeof(*highlight.connections)));
	}

	highlight.connections[highlight.connection_count].a = a;
	highlight.connections[highlight.connection_count].b = b;
	++highlight.connection_count;
}

static void AM_HighlightByTag()
{
	fixed_t x, y;
	sector_t* sec;
	line_t* line;
	dboolean repeat;

	x = m_x + m_w / 2;
	y = m_y + m_h / 2;

	repeat = (x == highlight.x && y == highlight.y);
	highlight.x = x;
	highlight.y = y;

	sec = R_PointInSector(x << FRACTOMAPBITS, y << FRACTOMAPBITS);
	line = AM_ClosestLine(x, y, sec);

	if(!repeat || (!highlight.sec && !highlight.line))
	{
		highlight.sec = sec;
		highlight.line = nullptr;
		highlight.tag = sec->tag;

		Message::Add("Highlight sector {}, tag {}\n", highlight.sec->iSectorID, sec->tag);
	}
	else if(highlight.sec)
	{
		highlight.sec = nullptr;
		highlight.line = line;
		highlight.tag = line->special_args[0];

		Message::Add("Highlight line {}, tag {}\n", highlight.line->iLineID, line->special_args[0]);
	}
	else
	{
		highlight.line = nullptr;
		highlight.tag = 0;

		Message::Add("Highlight nothing\n");
	}

	Z_Free(highlight.connections);
	highlight.connections = nullptr;
	highlight.connection_count = 0;
	highlight.connection_max = 0;

	if(highlight.tag)
	{
		const int* id_p;
		mpoint_t origin;
		mpoint_t destination;

		if(highlight.line)
		{
			sector_t* sec;

			R_LineCenter(&origin.x, &origin.y, highlight.line);
			origin.x >>= FRACTOMAPBITS;
			origin.y >>= FRACTOMAPBITS;

			FIND_SECTORS(id_p, highlight.tag)
			{
				sec = &sectors[*id_p];

				R_SectorCenter(&destination.x, &destination.y, sec);
				destination.x >>= FRACTOMAPBITS;
				destination.y >>= FRACTOMAPBITS;

				AM_AddHighlightConnection(origin, destination);
			}
		}
		else
		{
			line_t* line;

			R_SectorCenter(&origin.x, &origin.y, highlight.sec);
			origin.x >>= FRACTOMAPBITS;
			origin.y >>= FRACTOMAPBITS;

			FIND_LINES(id_p, highlight.tag)
			{
				line = &lines[*id_p];

				R_LineCenter(&destination.x, &destination.y, line);
				destination.x >>= FRACTOMAPBITS;
				destination.y >>= FRACTOMAPBITS;

				AM_AddHighlightConnection(origin, destination);
			}
		}
	}
}

//
// AM_Responder()
//
// Handle events (user inputs) in automap mode
//
// Passed an input event, returns true if its handled
//
dboolean AM_Responder
(event_t* ev)
{
	static int bigstate = 0;
	const KeyCode key = static_cast<KeyCode>(ev->data1.i); // only a key for key events

	if(dsda_InputActivated(InputId::MapOverlay) && (automap_input || dsda_ShowMinimap()))
	{
		dsda_CycleConfig(ConfigId::AutomapOverlay, true);
		dsda_AddMessage(automap_overlay == 0 ? current_game_text[GameTextId::AutomapStringOverlayOff] : automap_overlay == 1 ? current_game_text[GameTextId::AutomapStringOverlayOn] : "Overlay Mode Dark");
		AM_SetPosition();
		AM_activateNewScale();

		return true;
	}

	if(!automap_input)
	{
		if(dsda_InputActivated(InputId::Map))
		{
			AM_Start(AutomapStart::FullAutomap);
			return true;
		}
	}
	else if(dsda_InputActivated(InputId::Map))
	{
		bigstate = 0;
		AM_Stop(true);

		return true;
	}
	else if(dsda_InputActivated(InputId::MapRight))
	{
		if(!automap_follow)
		{
			m_paninc.x = FrameToMap(PanIncrement());
			return true;
		}
	}
	else if(dsda_InputActivated(InputId::MapLeft))
	{
		if(!automap_follow)
		{
			m_paninc.x = -FrameToMap(PanIncrement());
			return true;
		}
	}
	else if(dsda_InputDeactivated(InputId::MapRight))
	{
		if(!automap_follow)
			m_paninc.x = 0;
	}
	else if(dsda_InputDeactivated(InputId::MapLeft))
	{
		if(!automap_follow)
			m_paninc.x = 0;
	}
	else if(dsda_InputActivated(InputId::MapUp))
	{
		if(!automap_follow)
		{
			m_paninc.y = FrameToMap(PanIncrement());
			return true;
		}
	}
	else if(dsda_InputActivated(InputId::MapDown))
	{
		if(!automap_follow)
		{
			m_paninc.y = -FrameToMap(PanIncrement());
			return true;
		}
	}
	else if(dsda_InputDeactivated(InputId::MapUp))
	{
		if(!automap_follow)
			m_paninc.y = 0;
	}
	else if(dsda_InputDeactivated(InputId::MapDown))
	{
		if(!automap_follow)
			m_paninc.y = 0;
	}
	else if(
		dsda_InputActivated(InputId::MapZoomout) ||
		(map_wheel_zoom && ev->type == EventType::KeyDown && key == KeyCode::MouseWheelDown)
	)
	{
		mtof_zoommul = ZoomOutMultiplier();
		ftom_zoommul = ZoomInMultiplier();
		curr_mtof_zoommul = mtof_zoommul;
		zoom_leveltime = leveltime;

		return true;
	}
	else if(
		dsda_InputActivated(InputId::MapZoomin) ||
		(map_wheel_zoom && ev->type == EventType::KeyDown && key == KeyCode::MouseWheelUp)
	)
	{
		mtof_zoommul = ZoomInMultiplier();
		ftom_zoommul = ZoomOutMultiplier();
		curr_mtof_zoommul = mtof_zoommul;
		zoom_leveltime = leveltime;

		return true;
	}
	else if(dsda_InputActivated(InputId::MapGobig))
	{
		bigstate = !bigstate;
		if(bigstate)
		{
			AM_saveScaleAndLoc();
			AM_minOutWindowScale();
		}
		else
			AM_restoreScaleAndLoc();

		return true;
	}
	else if(dsda_InputActivated(InputId::MapFollow))
	{
		dsda_ToggleConfig(ConfigId::AutomapFollow, true);
		dsda_AddMessage(automap_follow ? current_game_text[GameTextId::AutomapStringFollowOn] : current_game_text[GameTextId::AutomapStringFollowOff]);

		return true;
	}
	else if(dsda_InputActivated(InputId::MapGrid))
	{
		dsda_ToggleConfig(ConfigId::AutomapGrid, true);
		dsda_AddMessage(automap_grid ? current_game_text[GameTextId::AutomapStringGridOn] : current_game_text[GameTextId::AutomapStringGridOff]);

		return true;
	}
	else if(dsda_InputActivated(InputId::MapMark))
	{
		/* Ty 03/27/98 - *not* externalized
		* cph 2001/11/20 - use doom_printf (now Message::Add) so we don't have our own buffer */
		Message::Add("{} {}", current_game_text[GameTextId::AutomapStringMarkedSpot], markpointnum);
		AM_addMark();

		return true;
	}
	else if(dsda_InputActivated(InputId::MapClear))
	{
		// [Alaux] Clear just the last mark
		if(markpointnum)
			AM_clearLastMark();

		if(markpointnum)
			Message::Add("Cleared spot {}", markpointnum);
		else
			dsda_AddMessage(current_game_text[GameTextId::AutomapStringMarksCleared]);

		return true;
	}
	else if(dsda_InputActivated(InputId::MapRotate))
	{
		dsda_ToggleConfig(ConfigId::AutomapRotate, true);
		dsda_AddMessage(automap_rotate ? current_game_text[GameTextId::AutomapStringRotateOn] : current_game_text[GameTextId::AutomapStringRotateOff]);

		return true;
	}
	else if(dsda_InputActivated(InputId::MapTextured))
	{
		dsda_ToggleConfig(ConfigId::MapTextured, true);
		dsda_AddMessage(map_textured ? current_game_text[GameTextId::AutomapStringTexturedOn] : current_game_text[GameTextId::AutomapStringTexturedOff]);

		return true;
	}
	else if(
		dsda_InputDeactivated(InputId::MapZoomout) ||
		dsda_InputDeactivated(InputId::MapZoomin) ||
		(
			map_wheel_zoom && ev->type == EventType::KeyUp &&
			(key == KeyCode::MouseWheelDown || key == KeyCode::MouseWheelUp)
		)
	)
	{
		stop_zooming = true;

		if(leveltime != zoom_leveltime)
			AM_StopZooming();
	}
	else if(dsda_InputActivated(InputId::MapHighlightByTag))
	{
		if(!dsda_RevealAutomap())
			Message::Add("Highlight requires iddt");
		else
			AM_HighlightByTag();

		return true;
	}

	return false;
}

//
// AM_rotate()
//
// Rotation in 2D.
// Used to rotate player arrow line character.
//
// Passed the coordinates of a point, and an angle
// Returns the coordinates rotated by the angle
//
// CPhipps - made static & enhanced for automap rotation

static void AM_rotate(fixed_t* x, fixed_t* y, angle_t a)
{
	fixed_t tmpx;

	tmpx = FixedMul(*x, finecosine[a >> AngleToFineShift]) -
		FixedMul(*y, finesine[a >> AngleToFineShift]);

	*y = FixedMul(*x, finesine[a >> AngleToFineShift]) +
		FixedMul(*y, finecosine[a >> AngleToFineShift]);

	*x = tmpx;
}

static void AM_rotatePoint(mpoint_t* p)
{
	fixed_t tmpx;

	if(am_frame.precise)
	{
		float f;

		p->fx = (float)p->x - am_frame.centerx_f;
		p->fy = (float)p->y - am_frame.centery_f;

		f = (p->fx * am_frame.cos_f) - (p->fy * am_frame.sin_f) + am_frame.centerx_f;
		p->fy = (p->fx * am_frame.sin_f) + (p->fy * am_frame.cos_f) + am_frame.centery_f;
		p->fx = f;
	}

	p->x -= am_frame.centerx;
	p->y -= am_frame.centery;

	tmpx = FixedMul(p->x, am_frame.cos) - FixedMul(p->y, am_frame.sin) + am_frame.centerx;
	p->y = FixedMul(p->x, am_frame.sin) + FixedMul(p->y, am_frame.cos) + am_frame.centery;
	p->x = tmpx;
}

//
// AM_changeWindowScale()
//
// Automap zooming
//
// Passed nothing, returns nothing
//
static void AM_changeWindowScale()
{
	if(movement_smooth)
	{
		float f_zoominc = (float)ZoomIncrement() / (float)FRACUNIT * (float)tic_vars.frac;

		if(f_zoominc < 0.01f)
			f_zoominc = 0.01f;

		scale_mtof = prev_scale_mtof;
		if(curr_mtof_zoommul == ZoomInMultiplier())
		{
			mtof_zoommul = ((int)((float)FRACUNIT * (1.00f + f_zoominc / 200.0f)));
			ftom_zoommul = ((int)((float)FRACUNIT / (1.00f + f_zoominc / 200.0f)));
		}
		if(curr_mtof_zoommul == ZoomOutMultiplier())
		{
			mtof_zoommul = ((int)((float)FRACUNIT / (1.00f + f_zoominc / 200.0f)));
			ftom_zoommul = ((int)((float)FRACUNIT * (1.00f + f_zoominc / 200.0f)));
		}
	}

	scale_mtof = FixedMul(scale_mtof, mtof_zoommul);
	scale_ftom = FixedDiv(FRACUNIT, scale_mtof);

	if(scale_mtof < min_scale_mtof)
		AM_minOutWindowScale();
	else if(scale_mtof > max_scale_mtof)
		AM_maxOutWindowScale();
	else
		AM_activateNewScale();
}

//
// AM_doFollowPlayer()
//
// Turn on follow mode - the map scrolls opposite to player motion
//
// Passed nothing, returns nothing
//
static void AM_doFollowPlayer()
{
	AM_SetMapCenter(viewx, viewy);
}

//
// AM_Ticker()
//
// Updates on gametic - enter follow mode, zoom, or change map location
//
// Passed nothing, returns nothing
//
void AM_Ticker()
{
	prev_scale_mtof = scale_mtof;
	prev_m_x = m_x;
	prev_m_y = m_y;

	if(stop_zooming && leveltime - zoom_leveltime != 1)
		AM_StopZooming();
}

// which side of the frame a clipped endpoint fell outside of
enum struct ClipOutcode : uint32_t
{
	Left   = 1,
	Right  = 2,
	Bottom = 4,
	Top    = 8
};
ENUM_FLAGS_FUNC(ClipOutcode)

// Which edges of the frame buffer a point lies beyond.
[[nodiscard]]
static ClipOutcode FrameOutcode(const int32_t x, const int32_t y)
{
	ClipOutcode outcode{};
	if(y < f_y)
		outcode |= ClipOutcode::Top;
	else if(y >= f_y + f_h)
		outcode |= ClipOutcode::Bottom;
	if(x < f_x)
		outcode |= ClipOutcode::Left;
	else if(x >= f_x + f_w)
		outcode |= ClipOutcode::Right;
	return outcode;
}

//
// AM_clipMline()
//
// Automap clipping of lines.
//
// Based on Cohen-Sutherland clipping algorithm but with a slightly
// faster reject and precalculated slopes. If the speed is needed,
// use a hash algorithm to handle the common cases.
//
// Passed the line's coordinates on map and in the frame buffer performs
// clipping on them in the lines frame coordinates.
// Returns true if any part of line was not clipped
//
static dboolean AM_clipMline
(mline_t* ml,
	fline_t* fl)
{
	ClipOutcode outcode1 = static_cast<ClipOutcode>(0);
	ClipOutcode outcode2 = static_cast<ClipOutcode>(0);
	ClipOutcode outside;

	fpoint_t tmp;
	int dx;
	int dy;
	float dx_f, dy_f;


	// do trivial rejects and outcodes
	if(ml->a.y > m_y2)
		outcode1 = ClipOutcode::Top;
	else if(ml->a.y < m_y)
		outcode1 = ClipOutcode::Bottom;

	if(ml->b.y > m_y2)
		outcode2 = ClipOutcode::Top;
	else if(ml->b.y < m_y)
		outcode2 = ClipOutcode::Bottom;

	if((outcode1 & outcode2) != ClipOutcode{})
		return false; // trivially outside

	if(ml->a.x < m_x)
		outcode1 |= ClipOutcode::Left;
	else if(ml->a.x > m_x2)
		outcode1 |= ClipOutcode::Right;

	if(ml->b.x < m_x)
		outcode2 |= ClipOutcode::Left;
	else if(ml->b.x > m_x2)
		outcode2 |= ClipOutcode::Right;

	if((outcode1 & outcode2) != ClipOutcode{})
		return false; // trivially outside

	// transform to frame-buffer coordinates.
	fl->a.x = MapToFrameX(ml->a.x);
	fl->a.y = MapToFrameY(ml->a.y);
	fl->b.x = MapToFrameX(ml->b.x);
	fl->b.y = MapToFrameY(ml->b.y);

	outcode1 = FrameOutcode(fl->a.x, fl->a.y);
	outcode2 = FrameOutcode(fl->b.x, fl->b.y);

	if((outcode1 & outcode2) != ClipOutcode{})
		return false;

	if(am_frame.precise)
	{
		fl->a.fx = PreciseMapToFrameX(ml->a.fx);
		fl->a.fy = PreciseMapToFrameY(ml->a.fy);
		fl->b.fx = PreciseMapToFrameX(ml->b.fx);
		fl->b.fy = PreciseMapToFrameY(ml->b.fy);
	}

	while(outcode1 != static_cast<ClipOutcode>(0) || outcode2 != static_cast<ClipOutcode>(0))
	{
		// may be partially inside box
		// find an outside point
		if(outcode1 != static_cast<ClipOutcode>(0))
			outside = outcode1;
		else
			outside = outcode2;

		// clip to each side
		if((outside & ClipOutcode::Top) != ClipOutcode{})
		{
			dy = fl->a.y - fl->b.y;
			dx = fl->b.x - fl->a.x;
			// 'int64' math to avoid overflows on long lines
			tmp.x = fl->a.x + (fixed_t)(((int64_t)dx * (fl->a.y - f_y)) / dy);
			tmp.y = f_y;
			if(am_frame.precise)
			{
				dy_f = fl->a.fy - fl->b.fy;
				dx_f = fl->b.fx - fl->a.fx;
				tmp.fx = fl->a.fx + (dx_f * (fl->a.fy - f_y)) / dy_f;
				tmp.fy = (float)f_y;
			}
		}
		else if((outside & ClipOutcode::Bottom) != ClipOutcode{})
		{
			dy = fl->a.y - fl->b.y;
			dx = fl->b.x - fl->a.x;
			tmp.x = fl->a.x + (fixed_t)(((int64_t)dx * (fl->a.y - (f_y + f_h))) / dy);
			tmp.y = f_y + f_h - 1;
			if(am_frame.precise)
			{
				dy_f = fl->a.fy - fl->b.fy;
				dx_f = fl->b.fx - fl->a.fx;
				tmp.fx = fl->a.fx + (dx_f * (fl->a.fy - (f_y + f_h))) / dy_f;
				tmp.fy = (float)(f_y + f_h - 1);
			}
		}
		else if((outside & ClipOutcode::Right) != ClipOutcode{})
		{
			dy = fl->b.y - fl->a.y;
			dx = fl->b.x - fl->a.x;
			tmp.y = fl->a.y + (fixed_t)(((int64_t)dy * (f_x + f_w - 1 - fl->a.x)) / dx);
			tmp.x = f_x + f_w - 1;
			if(am_frame.precise)
			{
				dy_f = fl->b.fy - fl->a.fy;
				dx_f = fl->b.fx - fl->a.fx;
				tmp.fy = fl->a.fy + (dy_f * (f_x + f_w - 1 - fl->a.fx)) / dx_f;
				tmp.fx = (float)(f_x + f_w - 1);
			}
		}
		else if((outside & ClipOutcode::Left) != ClipOutcode{})
		{
			dy = fl->b.y - fl->a.y;
			dx = fl->b.x - fl->a.x;
			tmp.y = fl->a.y + (fixed_t)(((int64_t)dy * (f_x - fl->a.x)) / dx);
			tmp.x = f_x;
			if(am_frame.precise)
			{
				dy_f = fl->b.fy - fl->a.fy;
				dx_f = fl->b.fx - fl->a.fx;
				tmp.fy = fl->a.fy + (dy_f * (f_x - fl->a.fx)) / dx_f;
				tmp.fx = (float)f_x;
			}
		}

		if(outside == outcode1)
		{
			fl->a = tmp;
			outcode1 = FrameOutcode(fl->a.x, fl->a.y);
		}
		else
		{
			fl->b = tmp;
			outcode2 = FrameOutcode(fl->b.x, fl->b.y);
		}

		if((outcode1 & outcode2) != ClipOutcode{})
			return false; // trivially outside
	}

	return true;
}

//
// AM_drawMline()
//
// Clip lines, draw visible parts of lines.
//
// Passed the map coordinates of the line, and the color to draw it
// Color -1 is special and prevents drawing. Color 247 is special and
// is translated to black, allowing Color 0 to represent feature disable
// in the defaults file.
// Returns nothing.
//
static void AM_drawMline
(mline_t* ml,
	int color)
{
	static fline_t fl;

	if(color == -1)  // jff 4/3/98 allow not drawing any sort of line
		return;      // by setting its color to -1
	if(color == 247) // jff 4/3/98 if color is 247 (xparent), use black
		color = 0;

	if(AM_clipMline(ml, &fl))
	{
		// draws it on frame buffer using fb coords
		if(!raven && map_use_multisampling)
			V_DrawLineWu(&fl, color);
		else
			V_DrawLine(&fl, color);
	}
}

//
// AM_drawGrid()
//
// Draws blockmap aligned grid lines.
//
// Passed the color to draw the grid lines
// Returns nothing
//
static void AM_drawGrid(int color)
{
	fixed_t x, y;
	fixed_t start, end;
	mline_t ml;
	fixed_t minlen, extx, exty;
	fixed_t minx, miny;
	fixed_t gridsize = map_grid_size << MAPBITS;

	// [RH] Calculate a minimum for how long the grid lines should be so that
	// they cover the screen at any rotation.
	minlen = M_DoubleToInt(sqrt((float)m_w * (float)m_w + (float)m_h * (float)m_h));
	extx = (minlen - m_w) / 2;
	exty = (minlen - m_h) / 2;

	minx = m_x;
	miny = m_y;

	// Fix vanilla automap grid bug: losing grid lines near the map boundary
	// due to unnecessary addition of MapBlockUnits to start
	// Proper math is to just subtract the remainder; AM_drawMLine will take care
	// of clipping if an extra line is offscreen.

	// Figure out start of vertical gridlines
	start = minx - extx;
	if((start - (bmaporgx >> FRACTOMAPBITS)) % gridsize)
		start -= ((start - (bmaporgx >> FRACTOMAPBITS)) % gridsize);
	end = minx + minlen - extx;

	// draw vertical gridlines
	for(x = start; x < end; x += gridsize)
	{
		ml.a.x = x;
		ml.b.x = x;
		ml.a.y = miny - exty;
		ml.b.y = ml.a.y + minlen;
		if(automap_rotate)
		{
			AM_rotatePoint(&ml.a);
			AM_rotatePoint(&ml.b);
		}
		else
		{
			AM_SetMPointFloatValue(&ml.a);
			AM_SetMPointFloatValue(&ml.b);
		}
		AM_drawMline(&ml, color);
	}

	// Figure out start of horizontal gridlines
	start = miny - exty;
	if((start - (bmaporgy >> FRACTOMAPBITS)) % gridsize)
		start -= ((start - (bmaporgy >> FRACTOMAPBITS)) % gridsize);
	end = miny + minlen - exty;

	// draw horizontal gridlines
	for(y = start; y < end; y += gridsize)
	{
		ml.a.x = minx - extx;
		ml.b.x = ml.a.x + minlen;
		ml.a.y = y;
		ml.b.y = y;
		if(automap_rotate)
		{
			AM_rotatePoint(&ml.a);
			AM_rotatePoint(&ml.b);
		}
		else
		{
			AM_SetMPointFloatValue(&ml.a);
			AM_SetMPointFloatValue(&ml.b);
		}
		AM_drawMline(&ml, color);
	}
}

static dboolean AM_DrawHiddenSecrets()
{
	return !!mapcolor_p->secr && !map_secret_after;
}

static dboolean AM_DrawRevealedSecrets()
{
	return !!mapcolor_p->revsecr;
}

//
// Determines visible lines, draws them.
// This is LineDef based, not LineSeg based.
//
// jff 1/5/98 many changes in this routine
// backward compatibility not needed, so just changes, no ifs
// addition of clauses for:
//    doors opening, keyed door id, secret sectors,
//    teleports, exit lines, key things
// ability to suppress any of added features or lines with no height changes
//
// support for gamma correction in automap abandoned
//
// jff 4/3/98 changed mapcolor_xxxx=0 as control to disable feature
// jff 4/3/98 changed mapcolor_xxxx=-1 to disable drawing line completely
//

static AutomapStyle AM_wallStyle(int i)
{
	switch(lines[i].automap_style)
	{
		case AutomapStyle::Default:
			break;

		// These styles have no corresponding colors in dsda-doom
		case AutomapStyle::ExtraFloor:
		case AutomapStyle::Portal:
		case AutomapStyle::Special:
			if(!lines[i].backsector)
				return AutomapStyle::OneSided;
			return AutomapStyle::TwoSided;

		default:
			return lines[i].automap_style;
	}

	// if line has been seen or IDDT has been used
	if(dsda_RevealAutomap() || (lines[i].flags & LineFlag::Mapped) != LineFlag{})
	{
		if((lines[i].flags & LineFlag::DontDraw) != LineFlag{} && !dsda_RevealAutomap())
			return AutomapStyle::Invisible;

		if(
			(mapcolor_p->bdor || mapcolor_p->ydor || mapcolor_p->rdor) &&
			(lines[i].flags & LineFlag::Secret) == LineFlag{} && dsda_DoorType(i) != DoorType::None
		)
			return AutomapStyle::Locked;

		if(mapcolor_p->exitsecr && (dsda_IsSecretExitLine(i) && !dsda_IsExitLine(i)))
			return AutomapStyle::ExitSecret;

		if(mapcolor_p->exit && (dsda_IsExitLine(i) || dsda_IsSecretExitLine(i)))
			return AutomapStyle::Exit;

		if(mapcolor_p->exitsecr && (dsda_IsDeathSecretExitLine(i) && !dsda_IsDeathExitLine(i)))
			return AutomapStyle::ExitSecret;

		if(mapcolor_p->exit && (dsda_IsDeathExitLine(i) || dsda_IsDeathSecretExitLine(i)))
			return AutomapStyle::Exit;

		if(!lines[i].backsector) // 1-sided
		{
			if(AM_DrawHiddenSecrets() && P_IsSecret(lines[i].frontsector))
				return AutomapStyle::Secret;
			else if(AM_DrawRevealedSecrets() && P_RevealedSecret(lines[i].frontsector))
				return AutomapStyle::RevealedSecret;
			else
				return AutomapStyle::OneSided;
		}
		else // 2-sided
		{
			if(mapcolor_p->tele && (lines[i].flags & LineFlag::Secret) == LineFlag{} && dsda_IsTeleportLine(i))
			{
				return AutomapStyle::Teleport;
			}
			else if((lines[i].flags & LineFlag::Secret) != LineFlag{})
			{
				return AutomapStyle::OneSided;
			}
			else if(
				mapcolor_p->clsd &&
				(lines[i].flags & LineFlag::Secret) == LineFlag{} &&
				((lines[i].backsector->floorheight == lines[i].backsector->ceilingheight) ||
					(lines[i].frontsector->floorheight == lines[i].frontsector->ceilingheight))
			)
			{
				return AutomapStyle::ClosedDoor;
			}
			else if(
				AM_DrawHiddenSecrets() &&
				(P_IsSecret(lines[i].frontsector) || P_IsSecret(lines[i].backsector))
			)
			{
				return AutomapStyle::Secret;
			}
			else if(
				AM_DrawRevealedSecrets() &&
				(P_RevealedSecret(lines[i].frontsector) || P_RevealedSecret(lines[i].backsector))
			)
			{
				return AutomapStyle::RevealedSecret;
			}
			else if(
				(mapcolor_p->exitsecr && !mapcolor_p->exit) &&
				(P_IsDeathExit(lines[i].frontsector) || P_IsDeathExit(lines[i].backsector))
			)
			{
				return AutomapStyle::ExitSecret;
			}
			else if(
				(mapcolor_p->exit || mapcolor_p->exitsecr) &&
				(P_IsDeathExit(lines[i].frontsector) || P_IsDeathExit(lines[i].backsector))
			)
			{
				return AutomapStyle::Exit;
			}
			else if(lines[i].backsector->floorheight !=
				lines[i].frontsector->floorheight)
			{
				return AutomapStyle::FloorDiff;
			}
			else if(lines[i].backsector->ceilingheight !=
				lines[i].frontsector->ceilingheight)
			{
				return AutomapStyle::CeilingDiff;
			}
			else if(mapcolor_p->flat && dsda_RevealAutomap())
			{
				return AutomapStyle::TwoSided;
			}
		}
	}
	else if(plr->powers[std::to_underlying(PowerType::AllMap)] || (lines[i].flags & LineFlag::Revealed) != LineFlag{})
	{
		if((lines[i].flags & LineFlag::DontDraw) == LineFlag{})
		{
			if
			(
				mapcolor_p->flat ||
				!lines[i].backsector ||
				lines[i].backsector->floorheight != lines[i].frontsector->floorheight ||
				lines[i].backsector->ceilingheight != lines[i].frontsector->ceilingheight
			)
				return AutomapStyle::Unseen;
		}
	}

	return AutomapStyle::Invisible;
}

static void AM_drawWalls()
{
	int i;
	AutomapStyle automap_style;
	static mline_t l;
	int hide_locks;

	hide_locks = map_blinking_locks && (gametic & 16);

	// draw the unclipped visible portions of all lines
	for(i = 0; i < numlines; i++)
	{
		if(lines[i].bbox[std::to_underlying(BoxEdge::Left)] >> FRACTOMAPBITS > am_frame.bbox[std::to_underlying(BoxEdge::Right)] ||
			lines[i].bbox[std::to_underlying(BoxEdge::Right)] >> FRACTOMAPBITS < am_frame.bbox[std::to_underlying(BoxEdge::Left)] ||
			lines[i].bbox[std::to_underlying(BoxEdge::Bottom)] >> FRACTOMAPBITS > am_frame.bbox[std::to_underlying(BoxEdge::Top)] ||
			lines[i].bbox[std::to_underlying(BoxEdge::Top)] >> FRACTOMAPBITS < am_frame.bbox[std::to_underlying(BoxEdge::Bottom)])
		{
			continue;
		}

		l.a.x = lines[i].v1->x >> FRACTOMAPBITS;
		l.a.y = lines[i].v1->y >> FRACTOMAPBITS;
		l.b.x = lines[i].v2->x >> FRACTOMAPBITS;
		l.b.y = lines[i].v2->y >> FRACTOMAPBITS;

		if(automap_rotate)
		{
			AM_rotatePoint(&l.a);
			AM_rotatePoint(&l.b);
		}
		else
		{
			AM_SetMPointFloatValue(&l.a);
			AM_SetMPointFloatValue(&l.b);
		}

		automap_style = AM_wallStyle(i);

		switch(automap_style)
		{
			case AutomapStyle::Invisible:
				continue;

			case AutomapStyle::Locked:
				if(hide_locks)
				{
					AM_drawMline(&l, mapcolor_p->grid);
					continue;
				}

				switch(dsda_DoorType(i))
				{
					case DoorType::Red:
						AM_drawMline(&l, mapcolor_p->rdor ? mapcolor_p->rdor : mapcolor_p->cchg);
						continue;
					case DoorType::Blue:
						AM_drawMline(&l, mapcolor_p->bdor ? mapcolor_p->bdor : mapcolor_p->cchg);
						continue;
					case DoorType::Yellow:
						AM_drawMline(&l, mapcolor_p->ydor ? mapcolor_p->ydor : mapcolor_p->cchg);
						continue;
					default:
						AM_drawMline(&l, mapcolor_p->clsd ? mapcolor_p->clsd : mapcolor_p->cchg);
						continue;
				}

			case AutomapStyle::Exit:
				AM_drawMline(&l, mapcolor_p->exit);
				continue;

			case AutomapStyle::ExitSecret:
				AM_drawMline(&l, mapcolor_p->exitsecr);
				continue;

			case AutomapStyle::OneSided:
				AM_drawMline(&l, mapcolor_p->wall);
				continue;

			case AutomapStyle::Secret:
			case AutomapStyle::UnseenSecret:
				AM_drawMline(&l, mapcolor_p->secr);
				continue;

			case AutomapStyle::RevealedSecret:
				AM_drawMline(&l, mapcolor_p->revsecr);
				continue;

			case AutomapStyle::Teleport:
				AM_drawMline(&l, mapcolor_p->tele);
				continue;

			case AutomapStyle::ClosedDoor:
				AM_drawMline(&l, mapcolor_p->clsd);
				continue;

			case AutomapStyle::FloorDiff:
				AM_drawMline(&l, mapcolor_p->fchg);
				continue;

			case AutomapStyle::CeilingDiff:
				AM_drawMline(&l, mapcolor_p->cchg);
				continue;

			case AutomapStyle::TwoSided:
				AM_drawMline(&l, mapcolor_p->flat);
				continue;

			case AutomapStyle::Unseen:
				AM_drawMline(&l, mapcolor_p->unsn);
				continue;

			default:
				continue;
		}
	}
}

static void AM_DrawConnections()
{
	int i;
	mline_t l;

	if(!dsda_RevealAutomap())
		return;

	for(i = 0; i < highlight.connection_count; ++i)
	{
		l = highlight.connections[i];

		if(automap_rotate)
		{
			AM_rotatePoint(&l.a);
			AM_rotatePoint(&l.b);
		}
		else
		{
			AM_SetMPointFloatValue(&l.a);
			AM_SetMPointFloatValue(&l.b);
		}

		AM_drawMline(&l, mapcolor_p->tagfinder);
	}
}

//
// AM_drawLineCharacter()
//
// Draws a vector graphic according to numerous parameters
//
// Passed the structure defining the vector graphic shape, the number
// of vectors in it, the scale to draw it at, the angle to draw it at,
// the color to draw it with, and the map coordinates to draw it at.
// Returns nothing
//
static void AM_drawLineCharacter
(mline_t* lineguy,
	int lineguylines,
	fixed_t scale,
	angle_t angle,
	int color,
	fixed_t x,
	fixed_t y)
{
	int i;
	mline_t l;

	if(automap_rotate) angle -= viewangle - Angle90; // cph

	for(i = 0; i < lineguylines; i++)
	{
		l.a.x = lineguy[i].a.x;
		l.a.y = lineguy[i].a.y;

		if(scale)
		{
			l.a.x = FixedMul(scale, l.a.x);
			l.a.y = FixedMul(scale, l.a.y);
		}

		if(angle)
			AM_rotate(&l.a.x, &l.a.y, angle);

		l.a.x += x;
		l.a.y += y;

		l.b.x = lineguy[i].b.x;
		l.b.y = lineguy[i].b.y;

		if(scale)
		{
			l.b.x = FixedMul(scale, l.b.x);
			l.b.y = FixedMul(scale, l.b.y);
		}

		if(angle)
			AM_rotate(&l.b.x, &l.b.y, angle);

		l.b.x += x;
		l.b.y += y;

		l.a.fx = (float)l.a.x;
		l.a.fy = (float)l.a.y;
		l.b.fx = (float)l.b.x;
		l.b.fy = (float)l.b.y;

		AM_drawMline(&l, color);
	}
}

inline static void AM_GetMobjPosition(mobj_t* mo, mpoint_t* p, angle_t* angle)
{
	if(R_ViewInterpolation())
	{
		p->x = mo->PrevX + FixedMul(tic_vars.frac, mo->x - mo->PrevX);
		p->y = mo->PrevY + FixedMul(tic_vars.frac, mo->y - mo->PrevY);
		if(mo->player)
			*angle = mo->player->prev_viewangle + FixedMul(tic_vars.frac, R_SmoothPlaying_Get(mo->player) - mo->player->prev_viewangle);
		else
			*angle = mo->angle;
	}
	else
	{
		p->x = mo->x;
		p->y = mo->y;
		*angle = mo->angle;
	}

	p->x = p->x >> FRACTOMAPBITS;
	p->y = p->y >> FRACTOMAPBITS;
}

//
// AM_drawPlayers()
//
// Draws the player arrow in single player,
// or all the player arrows in a netgame.
//
// Passed nothing, returns nothing
//
static void AM_drawPlayers()
{
	int i;
	angle_t angle;
	mpoint_t pt;
	fixed_t scale;

#if defined(HAVE_LIBSDL2_IMAGE)
	if(V_IsOpenGLMode())
	{
		if(map_things_appearance == MapThingsAppearance::Icon)
			return;
	}
#endif

	if(map_things_appearance == MapThingsAppearance::Scaled)
		scale = (BETWEEN(4<<FRACBITS, 256<<FRACBITS, plr->mo->radius) >> FRACTOMAPBITS);
	else
		scale = 16 << MAPBITS;

	if(!netgame)
	{
		pt.x = viewx >> FRACTOMAPBITS;
		pt.y = viewy >> FRACTOMAPBITS;
		if(automap_rotate)
			AM_rotatePoint(&pt);
		else
			AM_SetMPointFloatValue(&pt);

		if(dsda_RevealAutomap())
			AM_drawLineCharacter(cheat_player_arrow, std::size(cheat_player_arrow), scale, viewangle, mapcolor_p->sngl, pt.x, pt.y);
		else
			AM_drawLineCharacter(player_arrow, numplyrlines, scale, viewangle, mapcolor_p->sngl, pt.x, pt.y);
		return;
	}

	for(i = 0; i < g_maxplayers; i++)
	{
		player_t* p = &players[i];

		if((deathmatch && !demoplayback) && p != plr)
			continue;

		if(playeringame[i])
		{
			AM_GetMobjPosition(p->mo, &pt, &angle);

			if(automap_rotate)
				AM_rotatePoint(&pt);
			else
				AM_SetMPointFloatValue(&pt);

			AM_drawLineCharacter(player_arrow, numplyrlines, scale, angle,
				p->powers[std::to_underlying(PowerType::Invisibility)]
				? 246                  /* *close* to black */
				: mapcolor_p->plyr[i], //jff 1/6/98 use default color
				pt.x, pt.y);
		}
	}
}

static void AM_ProcessNiceThing(mobj_t* mobj, angle_t angle, fixed_t x, fixed_t y)
{
	const float shadow_scale_factor = 1.3f;
	angle_t ang;
	int i, radius, rotate, need_shadow;
	AutomapIcon type;
	float fx, fy, fradius, rot, shadow_radius;
	unsigned char r, g, b, a;

	typedef struct map_nice_icon_param_s
	{
		SpriteId sprite;
		AutomapIcon icon;
		int radius;
		int rotate;
		unsigned char r, g, b;
	} map_nice_icon_param_t;

	static const map_nice_icon_param_t icons[] =
	{
		{SpriteId::Stim, AutomapIcon::Health, 12, 0, 100, 100, 200},
		{SpriteId::Medi, AutomapIcon::Health, 16, 0, 100, 100, 200},
		{SpriteId::Bon1, AutomapIcon::Health, 10, 0, 0, 0, 200},

		{SpriteId::Bon2, AutomapIcon::Armor, 10, 0, 0, 200, 0},
		{SpriteId::Arm1, AutomapIcon::Armor, 16, 0, 100, 200, 100},
		{SpriteId::Arm2, AutomapIcon::Armor, 16, 0, 100, 100, 200},

		{SpriteId::Clip, AutomapIcon::Ammo, 10, 0, 180, 150, 50},
		{SpriteId::Ammo, AutomapIcon::Ammo, 16, 0, 180, 150, 50},
		{SpriteId::Rock, AutomapIcon::Ammo, 10, 0, 180, 150, 50},
		{SpriteId::Brok, AutomapIcon::Ammo, 16, 0, 180, 150, 50},

		{SpriteId::Cell, AutomapIcon::Ammo, 10, 0, 180, 150, 50},
		{SpriteId::Celp, AutomapIcon::Ammo, 16, 0, 180, 150, 50},
		{SpriteId::Shel, AutomapIcon::Ammo, 10, 0, 180, 150, 50},
		{SpriteId::Sbox, AutomapIcon::Ammo, 16, 0, 180, 150, 50},
		{SpriteId::Bpak, AutomapIcon::Ammo, 16, 0, 180, 150, 50},

		{SpriteId::Bkey, AutomapIcon::Key, 10, 0, 0, 0, 255},
		{SpriteId::Bsku, AutomapIcon::Key, 10, 0, 0, 0, 255},
		{SpriteId::Ykey, AutomapIcon::Key, 10, 0, 255, 255, 0},
		{SpriteId::Ysku, AutomapIcon::Key, 10, 0, 255, 255, 0},
		{SpriteId::Rkey, AutomapIcon::Key, 10, 0, 255, 0, 0},
		{SpriteId::Rsku, AutomapIcon::Key, 10, 0, 255, 0, 0},

		{SpriteId::Pinv, AutomapIcon::Power, 16, 0, 220, 100, 220},
		{SpriteId::Pstr, AutomapIcon::Power, 16, 0, 220, 100, 220},
		{SpriteId::Pins, AutomapIcon::Power, 16, 0, 220, 100, 220},
		{SpriteId::Suit, AutomapIcon::Power, 16, 0, 220, 100, 220},
		{SpriteId::Pmap, AutomapIcon::Power, 16, 0, 220, 100, 220},
		{SpriteId::Pvis, AutomapIcon::Power, 16, 0, 220, 100, 220},
		{SpriteId::Soul, AutomapIcon::Power, 16, 0, 220, 100, 220},
		{SpriteId::Mega, AutomapIcon::Power, 16, 0, 220, 100, 220},

		{SpriteId::Bfug, AutomapIcon::Weap, 20, 0, 220, 180, 100},
		{SpriteId::Mgun, AutomapIcon::Weap, 20, 0, 220, 180, 100},
		{SpriteId::Csaw, AutomapIcon::Weap, 20, 0, 220, 180, 100},
		{SpriteId::Laun, AutomapIcon::Weap, 20, 0, 220, 180, 100},
		{SpriteId::Plas, AutomapIcon::Weap, 20, 0, 220, 180, 100},
		{SpriteId::Shot, AutomapIcon::Weap, 20, 0, 220, 180, 100},
		{SpriteId::Sgn2, AutomapIcon::Weap, 20, 0, 220, 180, 100},

		{SpriteId::Blud, AutomapIcon::Bullet, 8, 0, 255, 0, 0},
		{SpriteId::Puff, AutomapIcon::Bullet, 8, 0, 255, 255, 115},
		{SpriteId::Misl, AutomapIcon::Bullet, 8, 0, 91, 71, 43},
		{SpriteId::Plss, AutomapIcon::Bullet, 8, 0, 115, 115, 255},
		{SpriteId::Plse, AutomapIcon::Bullet, 8, 0, 115, 115, 255},
		{SpriteId::Bfs1, AutomapIcon::Bullet, 12, 0, 119, 255, 111},
		{SpriteId::Bfe1, AutomapIcon::Bullet, 12, 0, 119, 255, 111},

		{SpriteId::DoomNumsprites}
	};

	need_shadow = true;

	type = AutomapIcon::Normal;
	r = 220;
	g = 180;
	b = 100;
	a = 255;
	radius = mobj->radius;
	rotate = true;

	if(mobj->player)
	{
		player_t* p = mobj->player;
		int color = mapcolor_p->plyr[p - players];
		const unsigned char* playpal = V_GetPlaypal();

		if((deathmatch && !demoplayback) && p != plr)
			return;

		type = AutomapIcon::Player;

		r = playpal[3 * color + 0];
		g = playpal[3 * color + 1];
		b = playpal[3 * color + 2];
		a = p->powers[std::to_underlying(PowerType::Invisibility)] ? 128 : 255;

		radius = mobj->radius;
		rotate = true;
	}
	else if((mobj->flags & MobjFlag::CountKill) != MobjFlag{})
	{
		if((mobj->flags & MobjFlag::Corpse) != MobjFlag{})
		{
			need_shadow = false;
			type = AutomapIcon::Corpse;
			r = 120;
			a = 128;
		}
		else
		{
			type = AutomapIcon::Monster;
			r = 200;
		}
		g = 0;
		b = 0;
		radius = BETWEEN(4<<FRACBITS, 256<<FRACBITS, mobj->radius);
		rotate = true;
	}
	else
	{
		i = 0;
		while(icons[i].sprite < SpriteId::DoomNumsprites)
		{
			if(mobj->sprite == icons[i].sprite)
			{
				type = icons[i].icon;
				r = icons[i].r;
				g = icons[i].g;
				b = icons[i].b;
				radius = icons[i].radius << 16;
				rotate = icons[i].rotate;

				break;
			}
			i++;
		}
	}

	fradius = PreciseMapToFrame(radius >> FRACTOMAPBITS);
	if(fradius < 1.0f)
		return;
	if(fradius < 4.0f)
		need_shadow = false;

	fx = PreciseMapToFrameX(x);
	fy = PreciseMapToFrameY(y);

	shadow_radius = fradius * shadow_scale_factor;
	if(fx + shadow_radius < 0 ||
		fx - shadow_radius > (float)SCREENWIDTH ||
		fy + shadow_radius < 0 ||
		fy - shadow_radius > (float)SCREENHEIGHT)
	{
		return;
	}

	ang = (rotate ? angle : 0) + (automap_rotate ? Angle90 - viewangle : 0);
	rot = -(float)ang / (float)(1u << 31) * std::numbers::pi_v<float>;

	gld_AddNiceThing(type, fx, fy, fradius, rot, r, g, b, a);
	if(need_shadow)
	{
		gld_AddNiceThing(AutomapIcon::Shadow, fx, fy, shadow_radius, rot, 0, 0, 0, 128);
	}
}

static void AM_DrawNiceThings()
{
	int i;
	mobj_t* t;
	mpoint_t p;
	angle_t angle;

	gld_ClearNiceThings();

	// draw players
	for(i = 0; i < g_maxplayers; i++)
	{
		if((deathmatch && !demoplayback) && &players[i] != plr)
			continue;

		if(playeringame[i])
		{
			t = players[i].mo;
			AM_GetMobjPosition(t, &p, &angle);
			if(automap_rotate)
				AM_rotatePoint(&p);
			else
				AM_SetMPointFloatValue(&p);
			AM_ProcessNiceThing(t, angle, p.x, p.y);
		}
	}

	// walls
	if(dsda_RevealAutomap() == 2)
	{
		// for all sectors
		for(i = 0; i < numsectors; i++)
		{
			if((players[displayplayer].cheats & CheatFlag::NoClip) == CheatFlag{} &&
				(sectors[i].bbox[std::to_underlying(BoxEdge::Left)] > am_frame.bbox[std::to_underlying(BoxEdge::Right)] ||
					sectors[i].bbox[std::to_underlying(BoxEdge::Right)] < am_frame.bbox[std::to_underlying(BoxEdge::Left)] ||
					sectors[i].bbox[std::to_underlying(BoxEdge::Bottom)] > am_frame.bbox[std::to_underlying(BoxEdge::Top)] ||
					sectors[i].bbox[std::to_underlying(BoxEdge::Top)] < am_frame.bbox[std::to_underlying(BoxEdge::Bottom)]))
			{
				continue;
			}

			t = sectors[i].thinglist;
			while(t) // for all things in that sector
			{
				if(!t->player)
				{
					AM_GetMobjPosition(t, &p, &angle);
					if(automap_rotate)
						AM_rotatePoint(&p);
					AM_ProcessNiceThing(t, angle, p.x, p.y);
				}
				t = t->snext;
			}
		}
	}

	// marked locations on the automap
	{
		float radius;
		int anim_flash_level = (gametic % 32);

		// Flashing animation for hilight
		// Pulsates between 0.5-1.0f (multiplied with hilight alpha)
		if(anim_flash_level >= 16)
		{
			anim_flash_level = 32 - anim_flash_level;
		}
		anim_flash_level = 127 + anim_flash_level * 8;

		// do not want to have too small marks
		radius = PreciseMapToFrame(16 << MAPBITS);
		radius = BETWEEN(8.0f, 128.0f, radius);

		for(i = 0; i < markpointnum; i++) // killough 2/22/98: remove automap mark limit
		{
			if(markpoints[i].x != -1)
			{
				mpoint_t p = {0};

				p.x = markpoints[i].x;
				p.y = markpoints[i].y;

				if(automap_rotate)
					AM_rotatePoint(&p);
				else
					AM_SetMPointFloatValue(&p);

				p.fx = PreciseMapToFrameX(p.fx);
				p.fy = PreciseMapToFrameY(p.fy);

				gld_AddNiceThing(AutomapIcon::Mark, p.fx, p.fy, radius, 0, 255, 255, 0, (unsigned char)anim_flash_level);
			}
		}
	}
}

//
// AM_drawThings()
//
// Draws the things on the automap in double IDDT cheat mode
//
// Passed colors and colorrange, no longer used
// Returns nothing
//
static void AM_drawThings()
{
	int i;
	mobj_t* t;
	mline_t* lineguy = thintriangle_guy;
	int lineguylines = std::size(thintriangle_guy);

#if defined(HAVE_LIBSDL2_IMAGE)
	if(V_IsOpenGLMode())
	{
		if(map_things_appearance == MapThingsAppearance::Icon)
		{
			AM_DrawNiceThings();
			return;
		}
	}
#endif

	if(dsda_RevealAutomap() != 2)
		return;

	// for all sectors
	for(i = 0; i < numsectors; i++)
	{
		// e6y
		// Two-pass method for better usability of automap:
		// The first one will draw all things except enemies
		// The second one is for enemies only
		// Stop after first pass if the current sector has no enemies
		int pass;
		int enemies = 0;

		if((players[displayplayer].cheats & CheatFlag::NoClip) == CheatFlag{} &&
			(sectors[i].bbox[std::to_underlying(BoxEdge::Left)] > am_frame.bbox[std::to_underlying(BoxEdge::Right)] ||
				sectors[i].bbox[std::to_underlying(BoxEdge::Right)] < am_frame.bbox[std::to_underlying(BoxEdge::Left)] ||
				sectors[i].bbox[std::to_underlying(BoxEdge::Bottom)] > am_frame.bbox[std::to_underlying(BoxEdge::Top)] ||
				sectors[i].bbox[std::to_underlying(BoxEdge::Top)] < am_frame.bbox[std::to_underlying(BoxEdge::Bottom)]))
		{
			continue;
		}

		for(pass = 0; pass < 2; pass += (enemies ? 1 : 2))
		{
			t = sectors[i].thinglist;
			while(t) // for all things in that sector
			{
				int color;
				mpoint_t p;
				angle_t angle;
				fixed_t scale;

				//e6y: stop if all enemies from current sector already has been drawn
				if(pass == 1 && enemies == 0)
					break;
				if(pass == ((t->flags & (MobjFlag::CountKill | MobjFlag::Corpse)) == MobjFlag::CountKill ? (pass == 0 ? enemies++ : enemies--), 0 : 1))
				{
					t = t->snext;
					continue;
				}

				if(map_things_appearance == MapThingsAppearance::Scaled
					|| map_things_appearance == MapThingsAppearance::Box)
					scale = (BETWEEN(4<<FRACBITS, 256<<FRACBITS, t->radius) >> FRACTOMAPBITS); // * 16 / 20;
				else
					scale = 16 << MAPBITS;

				AM_GetMobjPosition(t, &p, &angle);

				if(automap_rotate)
					AM_rotatePoint(&p);
				else
					AM_SetMPointFloatValue(&p);

				//jff 1/5/98 case over doomednum of thing being drawn
				if(mapcolor_p->rkey || mapcolor_p->ykey || mapcolor_p->bkey)
				{
					color = -1;

					if(heretic)
					{
						switch(t->info->doomednum)
						{
							//jff 1/5/98 treat keys special
							case 73: //jff  red key
								color = mapcolor_p->rkey != -1 ? mapcolor_p->rkey : mapcolor_p->sprt;
								break;
							case 80: //jff yellow key
								color = mapcolor_p->ykey != -1 ? mapcolor_p->ykey : mapcolor_p->sprt;
								break;
							case 79: //jff blue key
								color = mapcolor_p->bkey != -1 ? mapcolor_p->bkey : mapcolor_p->sprt;
								break;
						}
					}
					else
					{
						switch(t->info->doomednum)
						{
							//jff 1/5/98 treat keys special
							case 38:
							case 13: //jff  red key
								color = mapcolor_p->rkey != -1 ? mapcolor_p->rkey : mapcolor_p->sprt;
								break;
							case 39:
							case 6: //jff yellow key
								color = mapcolor_p->ykey != -1 ? mapcolor_p->ykey : mapcolor_p->sprt;
								break;
							case 40:
							case 5: //jff blue key
								color = mapcolor_p->bkey != -1 ? mapcolor_p->bkey : mapcolor_p->sprt;
								break;
						}
					}

					if(color != -1)
					{
						AM_drawLineCharacter(cross_mark, std::size(cross_mark),
							scale, t->angle, color, p.x, p.y);
						t = t->snext;
						continue;
					}
				}

				if(map_things_appearance == MapThingsAppearance::Box)
				{
					lineguy = thingbox_guy;
					lineguylines = std::size(thingbox_guy);
					angle = 0x40000000;
				}

				color = mapcolor_p->sprt;

				if((t->flags & MobjFlag::Friend) != MobjFlag{} && !t->player)
					color = mapcolor_p->frnd;
					/* cph 2006/07/30 - Show count-as-kills in red. */
				else if((t->flags & (MobjFlag::CountKill | MobjFlag::Corpse)) == MobjFlag::CountKill)
					color = mapcolor_p->enemy;
					/* bbm 2/28/03 Show countable items in yellow. */
				else if((t->flags & MobjFlag::CountItem) != MobjFlag{})
					color = mapcolor_p->item;
				else if((t->flags & MobjFlag::Special) != MobjFlag{})
					color = mapcolor_p->pickup;

				//jff 1/5/98 end added code for keys
				//jff previously entire code
				AM_drawLineCharacter(lineguy, lineguylines, scale, angle, color, p.x, p.y);
				t = t->snext;
			}
		}
	}
}

void AM_updatePlayerTrail(fixed_t x, fixed_t y)
{
	trailpoint_t pt;

	pt.x = x >> FRACTOMAPBITS;
	pt.y = y >> FRACTOMAPBITS;

	if(trail_index == -1 ||
		player_trail[trail_index].x != pt.x ||
		player_trail[trail_index].y != pt.y)
	{
		trail_index = (trail_index + 1) % trail_size_max;
		player_trail[trail_index] = pt;

		if(trail_size < trail_index + 1)
			trail_size = trail_index + 1;
	}
}

static void AM_drawPlayerTrail()
{
	int i;

	for(i = 0; i < trail_size; ++i)
	{
		mpoint_t p;

		p.x = player_trail[i].x;
		p.y = player_trail[i].y;

		if(automap_rotate)
			AM_rotatePoint(&p);
		else
			AM_SetMPointFloatValue(&p);

		p.x = MapToFrameX(p.x);
		p.y = MapToFrameY(p.y);
		if(am_frame.precise)
		{
			p.fx = PreciseMapToFrameX(p.fx);
			p.fy = PreciseMapToFrameY(p.fy);
		}

		if(p.x >= f_x && p.y >= f_y && p.x < f_x + f_w && p.y < f_y + f_h)
		{
			mpoint_t a, b, c, d;
			mpoint_t e, f, g, h;
			mline_t line;

			a.x = b.x = player_trail[i].x - FRACUNIT;
			c.x = d.x = player_trail[i].x + FRACUNIT;
			a.y = d.y = player_trail[i].y - FRACUNIT;
			b.y = c.y = player_trail[i].y + FRACUNIT;

			e.x = player_trail[i].x - FRACUNIT / 8;
			e.y = player_trail[i].y - FRACUNIT / 8;
			f.x = player_trail[i].x + FRACUNIT / 8;
			f.y = player_trail[i].y + FRACUNIT / 8;
			g.x = player_trail[i].x - FRACUNIT / 8;
			g.y = player_trail[i].y + FRACUNIT / 8;
			h.x = player_trail[i].x + FRACUNIT / 8;
			h.y = player_trail[i].y - FRACUNIT / 8;

			if(automap_rotate)
			{
				AM_rotatePoint(&a);
				AM_rotatePoint(&b);
				AM_rotatePoint(&c);
				AM_rotatePoint(&d);
				AM_rotatePoint(&e);
				AM_rotatePoint(&f);
				AM_rotatePoint(&g);
				AM_rotatePoint(&h);
			}
			else
			{
				AM_SetMPointFloatValue(&a);
				AM_SetMPointFloatValue(&b);
				AM_SetMPointFloatValue(&c);
				AM_SetMPointFloatValue(&d);
				AM_SetMPointFloatValue(&e);
				AM_SetMPointFloatValue(&f);
				AM_SetMPointFloatValue(&g);
				AM_SetMPointFloatValue(&h);
			}

			{
				int color;

				color = (i % 2) ? mapcolor_p->trail_1 : mapcolor_p->trail_2;

				// Cross marking center
				line.a = e;
				line.b = f;
				AM_drawMline(&line, color);
				line.a = g;
				line.b = h;
				AM_drawMline(&line, color);

				// Bounding box
				line.a = a;
				line.b = b;
				AM_drawMline(&line, color);
				line.a = b;
				line.b = c;
				AM_drawMline(&line, color);
				line.a = c;
				line.b = d;
				AM_drawMline(&line, color);
				line.a = d;
				line.b = a;
				AM_drawMline(&line, color);
			}
		}
	}
}

//
// AM_drawMarks()
//
// Draw the marked locations on the automap
//
// Passed nothing, returns nothing
//
// killough 2/22/98:
// Rewrote AM_drawMarks(). Removed limit on marks.
//
static void AM_drawMarks()
{
	int i, namelen;
	char namebuf[16];

	snprintf(namebuf, sizeof(namebuf), "%s", !raven ? "AMMNUM0" : "SMALLIN0");
	namelen = !raven ? 6 : 7;

	if(map_trail_mode != MapTrailMode::Off && dsda_RevealAutomap())
		AM_drawPlayerTrail();

#if defined(HAVE_LIBSDL2_IMAGE)
	if(V_IsOpenGLMode())
	{
		if(map_things_appearance == MapThingsAppearance::Icon)
			return;
	}
#endif

	for(i = 0; i < markpointnum; i++) // killough 2/22/98: remove automap mark limit
	{
		if(markpoints[i].x != -1)
		{
			int k, w;
			mpoint_t p;

			p.x = markpoints[i].x; // - m_x + prev_m_x;
			p.y = markpoints[i].y; // - m_y + prev_m_y;

			if(automap_rotate)
				AM_rotatePoint(&p);
			else
				AM_SetMPointFloatValue(&p);

			p.x = MapToFrameX(p.x) - markpoints[i].w * SCREENWIDTH / 320 / 2;
			p.y = MapToFrameY(p.y) - markpoints[i].h * SCREENHEIGHT / 200 / 2;
			if(am_frame.precise)
			{
				p.fx = PreciseMapToFrameX(p.fx) - (float)markpoints[i].w * SCREENWIDTH / 320.0f / 2.0f;
				p.fy = PreciseMapToFrameY(p.fy) - (float)markpoints[i].h * SCREENHEIGHT / 200.0f / 2.0f;
			}

			if(V_IsOpenGLMode() ? p.y < f_y + f_h && p.y + markpoints[i].h * SCREENHEIGHT / 200 >= f_y : p.y < f_y + f_h && p.y >= f_y)
			{
				w = 0;
				for(k = 0; k < (int)strlen(markpoints[i].label); k++)
				{
					namebuf[namelen] = markpoints[i].label[k];

					if(p.x < f_x + f_w &&
						p.x + markpoints[i].widths[k] * SCREENWIDTH / 320 >= f_x)
					{
						float fx, fy;
						int x, y;
						PatchTranslation flags;

						switch(static_cast<PatchStretch>(render_stretch_hud))
						{
							default:
							case PatchStretch::NotAdjusted:
								fx = (float)p.fx / patches_scalex;
								fy = (float)p.fy * 200.0f / SCREENHEIGHT;

								x = p.x / patches_scalex;
								y = p.y * 200 / SCREENHEIGHT;

								flags = PatchTranslation::AlignLeft | PatchTranslation::Stretch;
								break;
							case PatchStretch::DoomFormat:
								fx = (float)p.fx * 320.0f / WIDE_SCREENWIDTH;
								fy = (float)p.fy * 200.0f / WIDE_SCREENHEIGHT;

								x = p.x * 320 / WIDE_SCREENWIDTH;
								y = p.y * 200 / WIDE_SCREENHEIGHT;

								flags = PatchTranslation::AlignLeft | PatchTranslation::Stretch;
								break;
							case PatchStretch::FitToWidth:
								fx = (float)p.fx * 320.0f / SCREENWIDTH;
								fy = (float)p.fy * 200.0f / SCREENHEIGHT;

								x = p.x * 320 / SCREENWIDTH;
								y = p.y * 200 / SCREENHEIGHT;

								flags = PatchTranslation::AlignWide | PatchTranslation::Stretch;
								break;
						}

						if(am_frame.precise)
						{
							V_DrawNamePatchPrecise(fx, fy, FrameBuffer, namebuf, ColorRange::Default, flags);
						}
						else
						{
							V_DrawNamePatch(x, y, FrameBuffer, namebuf, ColorRange::Default, flags);
						}
					}

					w += markpoints[i].widths[k] + 1;
					p.x += w * SCREENWIDTH / 320;
					if(am_frame.precise)
					{
						p.fx += (float)w * SCREENWIDTH / 320.0f;
					}
				}
			}
		}
	}
}

//
// AM_drawCrosshair()
//
// Draw the single point crosshair representing map center
//
// Passed the color to draw the pixel with
// Returns nothing
//
// CPhipps - made static inline, and use the general pixel plotter function

static void AM_drawCrosshair(int color)
{
	fline_t line;

	line.a.x = f_x + (f_w / 2) - 1;
	line.a.y = f_y + (f_h / 2);
	line.b.x = f_x + (f_w / 2) + 1;
	line.b.y = f_y + (f_h / 2);
	AM_SetFPointFloatValue(&line.a);
	AM_SetFPointFloatValue(&line.b);
	V_DrawLine(&line, color);

	line.a.x = f_x + (f_w / 2);
	line.a.y = f_y + (f_h / 2) - 1;
	line.b.x = f_x + (f_w / 2);
	line.b.y = f_y + (f_h / 2) + 1;
	AM_SetFPointFloatValue(&line.a);
	AM_SetFPointFloatValue(&line.b);
	V_DrawLine(&line, color);
}

// A line shown on the automap for a moment.
// bes 01/20/24: foul hacks to draw these lines on automap
typedef struct
{
	fixed_t x1, y1, x2, y2;
	int32_t when; // the `leveltime` it was made
} amlinetrace_t;

// The most line traces remembered at once; a new one then displaces the earliest.
static constexpr int32_t MaxAutomapLineTraces = 64;

// The earliest first.
static std::inplace_vector<amlinetrace_t, MaxAutomapLineTraces> amlinetraces;

void AM_addLineTrace(const fixed_t x1, const fixed_t y1, const fixed_t x2, const fixed_t y2)
{
	if(amlinetraces.size() == amlinetraces.capacity())
		amlinetraces.erase(amlinetraces.begin());

	amlinetraces.push_back({x1, y1, x2, y2, leveltime});
}

void AM_clearLineTraces()
{
	amlinetraces.clear();
}

static void AM_drawLineTraces()
{
	const auto fade_of = [](const amlinetrace_t& trace) { return (leveltime - trace.when) << 1; };

	// A trace from the future was made before a rewind.
	std::erase_if(amlinetraces, [&fade_of](const amlinetrace_t& trace)
	{
		return trace.when > leveltime || fade_of(trace) >= 24 || (trace.x1 == trace.x2 && trace.y1 == trace.y2);
	});

	for(const amlinetrace_t& trace : amlinetraces)
	{
		mline_t pathline = {
			{trace.x1 >> FRACTOMAPBITS, trace.y1 >> FRACTOMAPBITS},
			{trace.x2 >> FRACTOMAPBITS, trace.y2 >> FRACTOMAPBITS}
		};

		if(automap_rotate)
		{
			AM_rotatePoint(&pathline.a);
			AM_rotatePoint(&pathline.b);
		}
		else
		{
			AM_SetMPointFloatValue(&pathline.a);
			AM_SetMPointFloatValue(&pathline.b);
		}

		// red to fading gray
		const int32_t color = leveltime <= trace.when + 1 ? 176 : 78 + fade_of(trace);
		AM_drawMline(&pathline, color);
	}
}

void M_ChangeMapTextured()
{
	map_textured = dsda_IntConfig(ConfigId::MapTextured);

	if(in_game && gamestate == GameState::Level && V_IsOpenGLMode())
	{
		gld_ProcessTexturedMap();
	}
}

void M_ChangeMapMultisamling()
{
	map_use_multisampling = dsda_IntConfig(ConfigId::MapUseMultisamling);

	if(!raven && map_use_multisampling && V_IsSoftwareMode())
	{
		V_InitFlexTranTable();
	}
}

//=============================================================================
//
// AM_drawSubsectors
//
//=============================================================================

static void AM_drawSubsectors()
{
	if(V_IsOpenGLMode())
	{
		gld_MapDrawSubsectors(plr, f_x, f_y, m_x, m_y, f_w, f_h, scale_mtof);
	}
}

static void AM_setFrameVariables()
{
	float angle;

	angle = (float)(Angle90 - viewangle) / (float)(1u << 31) * std::numbers::pi_v<float>;
	am_frame.sin_f = (float)sin(angle);
	am_frame.cos_f = (float)cos(angle);
	am_frame.sin = finesine[(Angle90 - viewangle) >> AngleToFineShift];
	am_frame.cos = finecosine[(Angle90 - viewangle) >> AngleToFineShift];

	am_frame.centerx = m_x + m_w / 2;
	am_frame.centery = m_y + m_h / 2;
	am_frame.centerx_f = (float)m_x + (float)m_w / 2.0f;
	am_frame.centery_f = (float)m_y + (float)m_h / 2.0f;

	if(automap_rotate)
	{
		float dx = (float)(m_x2 - am_frame.centerx);
		float dy = (float)(m_y2 - am_frame.centery);
		fixed_t r = M_DoubleToInt(sqrt(dx * dx + dy * dy));

		am_frame.bbox[std::to_underlying(BoxEdge::Left)] = am_frame.centerx - r;
		am_frame.bbox[std::to_underlying(BoxEdge::Right)] = am_frame.centerx + r;
		am_frame.bbox[std::to_underlying(BoxEdge::Bottom)] = am_frame.centery - r;
		am_frame.bbox[std::to_underlying(BoxEdge::Top)] = am_frame.centery + r;
	}
	else
	{
		am_frame.bbox[std::to_underlying(BoxEdge::Left)] = m_x;
		am_frame.bbox[std::to_underlying(BoxEdge::Right)] = m_x2;
		am_frame.bbox[std::to_underlying(BoxEdge::Bottom)] = m_y;
		am_frame.bbox[std::to_underlying(BoxEdge::Top)] = m_y2;
	}

	am_frame.precise = (V_IsOpenGLMode());
}

//
// AM_Drawer()
//
// Draws the entire automap
//
// Passed nothing, returns nothing
//

void AM_Drawer(dboolean minimap)
{
	// if no automap
	if(!automap_full && !minimap)
		return;

	// if minimap + overlay + no fade
	if(automap_full && automap_overlay == 2 && minimap)
		return;

	V_BeginAutomapDraw();

	if(automap_follow || minimap)
		AM_doFollowPlayer();

	// Change the zoom if necessary
	if(ftom_zoommul != FRACUNIT)
		AM_changeWindowScale();

	// Change x,y location
	if(m_paninc.x || m_paninc.y)
		AM_changeWindowLoc();

	AM_setFrameVariables();

	if(V_IsOpenGLMode())
	{
		// do not use multisampling in automap mode if map_use_multisampling 0
		gld_MultisamplingSet();
	}

	if(!automap_overlay)                                            // cph - If not overlay mode, clear background for the automap
		V_FillRect(FrameBuffer, f_x, f_y, f_w, f_h, (byte)mapcolor_p->back); //jff 1/5/98 background default color
	if(automap_overlay == 2 && !M_MenuIsShaded())
		V_DrawShaded(FrameBuffer, f_x, f_y, f_w, f_h, FullShade);

	if(map_textured)
	{
		V_BeginUIDraw();
		AM_drawSubsectors();
		V_EndUIDraw();
	}

	if(automap_grid)
		AM_drawGrid(mapcolor_p->grid); //jff 1/7/98 grid default color
	AM_drawWalls();
	AM_drawPlayers();
	if(dsda_IntConfig(ConfigId::MapTraces) && dsda_RevealAutomap() == 2)
		AM_drawLineTraces();
	AM_drawThings(); //jff 1/5/98 default double IDDT sprite
	AM_DrawConnections();
	AM_drawCrosshair(mapcolor_p->hair); //jff 1/7/98 default crosshair color

	if(V_IsOpenGLMode())
	{
		gld_DrawMapLines();
		M_ArrayClear(&map_lines);

#if defined(HAVE_LIBSDL2_IMAGE)
		if(map_things_appearance == MapThingsAppearance::Icon)
		{
			gld_DrawNiceThings(f_x, f_y, f_w, f_h);
		}
#endif
	}

	AM_drawMarks();

	V_EndAutomapDraw();
}

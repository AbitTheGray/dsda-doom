// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Tracker HUD Component

#include "dsda/tracker.hpp"

#include "base.hpp"

#include "line_distance_tracker.hpp"
#include "line_tracker.hpp"
#include "mobj_tracker.hpp"
#include "null.hpp"
#include "player_tracker.hpp"
#include "sector_tracker.hpp"

#include "tracker.hpp"

struct TrackerComponent
{
	dsda_text_t component[TRACKER_LIMIT];
};

static TrackerComponent* local;

void dsda_InitTrackerHC(int x_offset, int y_offset, PatchTranslation vpt, int* args, int arg_count, void** data)
{
	int i;

	*data = Z_Calloc(1, sizeof(TrackerComponent));
	local = static_cast<decltype(local)>(*data);

	for(i = 0; i < TRACKER_LIMIT; ++i)
		dsda_InitTextHC(&local->component[i], x_offset, y_offset + i * 8, vpt);
}

void dsda_UpdateTrackerHC(void* data)
{
	int i;

	local = static_cast<TrackerComponent*>(data);

	for(i = 0; i < TRACKER_LIMIT; ++i)
	{
		switch(dsda_tracker[i].type)
		{
			case TrackerType::Nothing:
				dsda_NullHC(local->component[i].msg, sizeof(local->component[i].msg));
				break;
			case TrackerType::Line:
				dsda_LineTrackerHC(local->component[i].msg, sizeof(local->component[i].msg), dsda_tracker[i].id);
				break;
			case TrackerType::LineDistance:
				dsda_LineDistanceTrackerHC(local->component[i].msg, sizeof(local->component[i].msg), dsda_tracker[i].id);
				break;
			case TrackerType::Sector:
				dsda_SectorTrackerHC(local->component[i].msg, sizeof(local->component[i].msg), dsda_tracker[i].id);
				break;
			case TrackerType::Mobj:
				dsda_MobjTrackerHC(local->component[i].msg, sizeof(local->component[i].msg), dsda_tracker[i].id, dsda_tracker[i].mobj);
				break;
			case TrackerType::Player:
				dsda_PlayerTrackerHC(local->component[i].msg, sizeof(local->component[i].msg));
				break;
		}

		dsda_RefreshHudText(&local->component[i]);
	}
}

void dsda_DrawTrackerHC(void* data)
{
	int i;

	local = static_cast<TrackerComponent*>(data);

	for(i = 0; i < TRACKER_LIMIT; ++i)
		dsda_DrawBasicText(&local->component[i]);
}

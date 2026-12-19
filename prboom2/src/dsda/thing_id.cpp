// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Thing ID

#include "p_tick.hpp"
#include "z_zone.hpp"

#include "thing_id.hpp"

// The number of buckets in the thing ID hash.
static constexpr int32_t ThingIdHashSize = 128;

static thing_id_list_t* thing_id_list_hash[ThingIdHashSize];

static thing_id_list_t* dsda_NewThingIDList(short thing_id)
{
	thing_id_list_t* result;

	result = static_cast<thing_id_list_t*>(Z_CallocLevel(1, sizeof(*result)));
	result->thing_id = thing_id;
	return result;
}

static thing_id_list_t* dsda_ThingIDList(short thing_id)
{
	thing_id_list_t* result;
	short index;

	index = thing_id % ThingIdHashSize;

	result = thing_id_list_hash[index];
	while(result && result->next && result->thing_id != thing_id)
		result = result->next;

	if(result)
	{
		if(result->thing_id != thing_id)
		{
			result->next = dsda_NewThingIDList(thing_id);
			result = result->next;
		}

		return result;
	}

	thing_id_list_hash[index] = dsda_NewThingIDList(thing_id);
	return thing_id_list_hash[index];
}

static thing_id_list_entry_t* dsda_NewThingIDListEntry(mobj_t* mo)
{
	thing_id_list_entry_t* result;

	result = static_cast<thing_id_list_entry_t*>(Z_CallocLevel(1, sizeof(*result)));
	P_SetTarget(&result->mo, mo);
	return result;
}

void dsda_AddMobjThingID(mobj_t* mo, short thing_id)
{
	thing_id_list_t* list;

	list = dsda_ThingIDList(thing_id);

	// Note that there is no uniqueness check - this is consistent with hexen
	if(!list->last)
	{
		list->first = dsda_NewThingIDListEntry(mo);
		list->last = list->first;
	}
	else
	{
		list->last->next = dsda_NewThingIDListEntry(mo);
		list->last = list->last->next;
	}

	mo->tid = thing_id;
}

void dsda_RemoveMobjThingID(mobj_t* mo)
{
	thing_id_list_t* list;
	thing_id_list_entry_t* entry;
	thing_id_list_entry_t* next;

	list = dsda_ThingIDList(mo->tid);

	if(list->first && list->first->mo == mo)
	{
		next = list->first->next;
		P_SetTarget(&list->first->mo, nullptr);
		// Z_Free(list->first); // TODO: might be freed during iteration, need solution
		list->first = next;
		if(!list->first)
			list->last = nullptr;
	}
	else
	{
		for(entry = list->first; entry; entry = entry->next)
			if(entry->next && entry->next->mo == mo)
			{
				next = entry->next->next;
				P_SetTarget(&entry->next->mo, nullptr);
				// Z_Free(entry->next); // TODO: might be freed during iteration, need solution
				entry->next = next;
				if(!entry->next)
					list->last = entry;
			}
	}

	mo->tid = 0;
}

// The allocated memory is automatically removed (zone memory)
static void dsda_WipeMobjThingIDList()
{
	int i;

	for(i = 0; i < ThingIdHashSize; ++i)
		thing_id_list_hash[i] = nullptr;
}

void dsda_BuildMobjThingIDList()
{
	mobj_t* mo;
	thinker_t* th;

	dsda_WipeMobjThingIDList();

	for(th = thinkercap.next; th != &thinkercap; th = th->next)
	{
		if(th->function != reinterpret_cast<think_t>(P_MobjThinker))
			continue;

		mo = (mobj_t*)th;

		if(mo->tid != 0)
			dsda_AddMobjThingID(mo, mo->tid);
	}
}

void dsda_ResetThingIDSearch(thing_id_search_t* search)
{
	search->done = false;
	search->start = nullptr;
}

static void dsda_FinishThingIDSearch(thing_id_search_t* search)
{
	search->done = true;
	search->start = nullptr;
}

mobj_t* dsda_FindMobjFromThingID(short thing_id, thing_id_search_t* search)
{
	thing_id_list_entry_t* p;

	p = search->start;

	if(p)
		p = p->next;
	else
	{
		thing_id_list_t* list = dsda_ThingIDList(thing_id);
		p = list->first;
	}

	if(p)
	{
		search->start = p;
		return p->mo;
	}

	dsda_FinishThingIDSearch(search);
	return nullptr;
}

mobj_t* dsda_FindMobjFromThingIDOrMobj(short thing_id, mobj_t* mo, thing_id_search_t* search)
{
	if(search->done)
		return nullptr;

	if(!thing_id)
	{
		dsda_FinishThingIDSearch(search);
		return mo;
	}

	return dsda_FindMobjFromThingID(thing_id, search);
}

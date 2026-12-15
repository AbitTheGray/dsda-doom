// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA State

#include <utility>

#include <stdlib.h>
#include <string.h>

#include "doomdef.hpp"
#include "dsda/state.hpp"
#include "state.hpp"

state_t* states;
int num_states;
byte* defined_codeptr_args;
StateId* seenstate_tab;

static actionf_t* deh_codeptr;

static void dsda_ResetStates(int from, int to)
{
	int i;

	for(i = from; i < to; ++i)
	{
		states[i].sprite = SpriteId::Tnt1;
		states[i].tics = -1;
		states[i].nextstate = (StateId)i;
	}
}

static void dsda_PrepAllocation()
{
	static int first_allocation = true;

	if(first_allocation)
	{
		state_t* source = states;

		first_allocation = false;
		states = static_cast<state_t*>(malloc(num_states * sizeof(*states)));
		memcpy(states, source, num_states * sizeof(*states));
	}
}

static void dsda_EnsureCapacity(int limit)
{
	while(limit >= num_states)
	{
		int old_num_states = num_states;

		dsda_PrepAllocation();

		num_states *= 2;

		states = static_cast<state_t*>(realloc(states, num_states * sizeof(*states)));
		memset(states + old_num_states, 0, (num_states - old_num_states) * sizeof(*states));

		deh_codeptr = static_cast<actionf_t*>(realloc(deh_codeptr, num_states * sizeof(*deh_codeptr)));
		memset(deh_codeptr + old_num_states, 0, (num_states - old_num_states) * sizeof(*deh_codeptr));

		defined_codeptr_args = (byte*)realloc(defined_codeptr_args, num_states * sizeof(*defined_codeptr_args));
		memset(defined_codeptr_args + old_num_states, 0,
			(num_states - old_num_states) * sizeof(*defined_codeptr_args));

		seenstate_tab = static_cast<decltype(seenstate_tab)>(realloc(seenstate_tab, num_states * sizeof(*seenstate_tab)));
		memset(seenstate_tab + old_num_states, 0,
			(num_states - old_num_states) * sizeof(*seenstate_tab));

		dsda_ResetStates(old_num_states, num_states);
	}
}

dsda_deh_state_t dsda_GetDehState(int index)
{
	dsda_deh_state_t deh_state;

	dsda_EnsureCapacity(index);

	deh_state.state = &states[index];
	deh_state.codeptr = &deh_codeptr[index];
	deh_state.defined_codeptr_args = &defined_codeptr_args[index];

	return deh_state;
}

void dsda_InitializeStates(state_t* source, int count)
{
	int i;

	num_states = count;

	states = source;

	if(raven) return;

	seenstate_tab = static_cast<decltype(seenstate_tab)>(calloc(num_states, sizeof(*seenstate_tab)));

	deh_codeptr = static_cast<actionf_t*>(malloc(num_states * sizeof(*deh_codeptr)));
	for(i = 0; i < num_states; i++)
		deh_codeptr[i] = states[i].action;

	defined_codeptr_args = static_cast<byte*>(calloc(num_states, sizeof(*defined_codeptr_args)));
}

void dsda_FreeDehStates()
{
	free(defined_codeptr_args);
	free(deh_codeptr);
}

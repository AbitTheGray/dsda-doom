// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Dehacked Hash

#pragma once

#include <cstdint>

// The number of buckets in a DEHACKED index hash.
inline constexpr int32_t DehIndexHashSize = 128;
// What `dsda_FindDehIndex` returns for an index in the hash's range that was never added.
inline constexpr int32_t DehIndexNotFound = -1;

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct deh_index_entry_s
{
	int index_in;
	int index_out;
	struct deh_index_entry_s* next;
} deh_index_entry_t;

typedef struct
{
	deh_index_entry_t table[DehIndexHashSize];
	int start_index;
	int end_index;
} deh_index_hash_t;

int dsda_FindDehIndex(int index, deh_index_hash_t* hash);
int dsda_GetDehIndex(int index, deh_index_hash_t* hash);

#ifdef __cplusplus
}
#endif

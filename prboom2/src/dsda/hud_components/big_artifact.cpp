// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Big Artifact HUD Component

#include "base.hpp"
#include "heretic/sb_bar.hpp"

#include "big_artifact.hpp"

struct BigArtifactComponent
{
	dsda_patch_component_t component;
};

static BigArtifactComponent* local;

void dsda_InitBigArtifactHC(int x_offset, int y_offset, PatchTranslation vpt, int* args, int arg_count, void** data)
{
	*data = Z_Calloc(1, sizeof(BigArtifactComponent));
	local = static_cast<decltype(local)>(*data);

	dsda_InitPatchHC(&local->component, x_offset, y_offset, vpt);
}

void dsda_UpdateBigArtifactHC(void* data)
{
	local = static_cast<BigArtifactComponent*>(data);
}

void dsda_DrawBigArtifactHC(void* data)
{

	local = static_cast<BigArtifactComponent*>(data);

	DrawArtifact(local->component.x, local->component.y, local->component.vpt);
}
